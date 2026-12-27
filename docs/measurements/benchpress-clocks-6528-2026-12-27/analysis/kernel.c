// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Rebuild service and waiting intervals from observe.c. All joins use MONOTONIC_RAW.
// The two snapshots straddling a change give interval endpoints, not exact event times.
// An open is only an identity cross-check; neither an open nor an owner write is a grant.
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int64_t Tick;
#define BUSTER_S INT64_C(1000000000)
#define BUSTER_N 65536

static void need(bool good, const char* cause)
{
    if (!good)
    {
        fprintf(stderr, "kernel: %s\n", cause);
        exit(2);
    }
}

typedef struct
{
    Tick lo, hi;
} Interval;

typedef struct
{
    char lock;
    bool waited, left, resumed;
    char id[17];
    int seen, number;
    Interval first, blocked, grant, last, release;
    Tick grant_lo;
} Request;

typedef struct
{
    Request r[BUSTER_N];
    Tick origin, end;
    int high, snapshots, peak, duplicates;
} Stream;

typedef struct
{
    Tick start, end, plus, minus;
    bool ci, broken;
    int parts, receipts;
    char id[17];
    Request* req;
    char source;
    char activity;
    int observed;
} Hold;

typedef struct
{
    char lock;
    Tick at;
} Open;

typedef struct
{
    Tick t, fast;
    char id[17], name[64], kind;
} Cell;

static Stream primary, extra;
static Hold holds[BUSTER_N];
static Open opens[BUSTER_N];
static Cell cells[BUSTER_N];
static int nopens, nholds, ncells;
static Tick begin, stop, edges_end;
static int irregular, extra_edges, later_open;
static Interval anchors[2048];
static int nanchors;
static int unmatched, paired, unresolved, reassigned;
static Tick max_delay;
static Tick clears[2][BUSTER_N];
static int nclears[2], corroborated_clears, duplicates;

static double sec(Tick ns)
{
    return ns * 1e-9;
}

static double elapsed(Tick t)
{
    return t ? sec(t - begin) : -1;
}

static FILE* source(const char* path)
{
    FILE* f = fopen(path, "r");
    need(f != NULL, path);
    return f;
}

static int serial(const char* str)
{
    char* end;
    const long n = strtol(str, &end, 10);
    need(*end == 0 && n > 0 && n < BUSTER_N, "bad in-stream id");
    return (int)n;
}

static void snapshot(Stream* s, Tick t, char** rest)
{
    const char* end = strtok_r(NULL, " \n", rest);
    need(end != NULL, "missing snapshot end");
    const Interval now = { t, s->origin + strtoll(end, NULL, 10) };
    need(now.hi >= now.lo && (!s->snapshots || now.lo >= s->r[0].last.hi), "non-monotone snapshot");
    const Interval prior = s->r[0].last;
    s->snapshots++;
    int waiting = 0;
    for (char* item; (item = strtok_r(NULL, " \n", rest));)
    {
        need(strlen(item) >= 3 && strchr("MABCDE", *item) && strchr("+-", item[1]), "bad lock");
        const int id = serial(item + 2);
        Request* r = &s->r[id];
        const bool block = item[1] == '-';
        // /proc/locks can repeat an unchanged row during a handoff. Count exact duplicates once.
        if (r->seen == s->snapshots)
        {
            need(r->lock == *item && block == !r->grant.hi, "different states for one id in a snapshot");
            s->duplicates++;
            continue;
        }
        waiting += block && *item == 'M';
        if (!r->seen)
        {
            r->number = id;
            r->lock = *item;
            r->first = (Interval){ prior.lo ? prior.lo : s->origin, now.hi };
            r->left = !prior.lo;
            s->high = id > s->high ? id : s->high;
        }
        else if (r->seen + 1 < s->snapshots)
        {
            r->resumed = true;
        }
        need(r->lock == *item, "reused id");
        if (block)
        {
            need(!r->grant.hi, "blocked after grant");
            r->waited = true;
            r->blocked = now;
        }
        else if (!r->grant.hi)
        {
            r->grant = now;
            r->grant_lo = prior.lo ? prior.lo : s->origin;
        }
        r->last = now;
        r->seen = s->snapshots;
        r->release = (Interval){ 0 };
    }
    // A one-snapshot gap is possible when flock wakes the entire queue.
    for (int id = 1; id <= s->high; id++)
    {
        Request* r = &s->r[id];
        if (r->seen && r->seen + 1 == s->snapshots)
        {
            r->release = (Interval){ r->last.lo, now.hi };
        }
    }
    s->r[0].last = now;
    if (t < stop)
    {
        s->peak = s->peak > waiting ? s->peak : waiting;
    }
}

static void read_stream(Stream* s, const char* path)
{
    FILE* f = source(path);
    char line[8192];
    while (fgets(line, sizeof(line), f))
    {
        need(strchr(line, '\n') != NULL, "cut line");
        char* rest = NULL;
        const char* tick = strtok_r(line, " ", &rest);
        const char* verb = strtok_r(NULL, " \n", &rest);
        need(tick && verb, "bad record");
        Tick t = s->origin + strtoll(tick, NULL, 10);
        if (!strcmp(verb, "origin"))
        {
            need(!s->origin, "second origin");
            s->origin = strtoll(rest, NULL, 10);
            if (s == &primary)
            {
                begin = s->origin;
                stop += begin;
            }
        }
        else if (!strcmp(verb, "time"))
        {
            s->end = t;
            if (s == &primary)
            {
                need(nanchors < 2048, "too many time anchors");
                anchors[nanchors++] = (Interval){ strtoll(rest, NULL, 10), t };
            }
        }
        else if (!strcmp(verb, "id"))
        {
            char* number = strtok_r(NULL, " \n", &rest);
            char* id = strtok_r(NULL, " \n", &rest);
            need(number && id && strlen(id) == 16 && strspn(id, "0123456789abcdef") == 16, "bad manifest");
            strcpy(s->r[serial(number)].id, id);
        }
        else if (!strcmp(verb, "locks") && t <= stop)
        {
            snapshot(s, t, &rest);
        }
        else if (!strcmp(verb, "clear"))
        {
            const int j = s == &primary ? 0 : 1;
            need(nclears[j] < BUSTER_N, "too many clears");
            clears[j][nclears[j]++] = t;
        }
        else if (s == &primary && (!strcmp(verb, "part") || !strcmp(verb, "rename")))
        {
            need(ncells < BUSTER_N, "too many cells");
            Cell* c = &cells[ncells++];
            c->kind = *verb;
            c->t = t;
            need(sscanf(rest, "%16s %63s", c->id, c->name) == 2, "bad cell");
            char* ext = strrchr(c->name, '.');
            need(ext && !strcmp(ext, c->kind == 'p' ? ".part" : ".raw"), "bad cell suffix");
            *ext = '\0';
        }
    }
    need(!ferror(f) && !fclose(f) && s->origin && s->end && s->snapshots > 0, "stream");
}

static void finish(Tick t, bool broken)
{
    Hold* h = &holds[nholds];
    h->end = t;
    h->broken |= broken || h->start >= t;
    irregular += h->broken;
    need(++nholds < BUSTER_N, "too many holds");
}

// Owner size can change twice before the inotify reader wakes. If it sees
// set/close M/set in one batch, look for the actual clear in another stream.
// Never invent a short holder for a duplicate timestamp.
static Tick earlier_clear(Tick origin, Tick seen)
{
    Tick first = 0;
    for (int j = 0; j < 2; j++)
    {
        for (int i = 0; i < nclears[j]; i++)
        {
            const Tick t = clears[j][i];
            if (t > origin && t <= seen && seen - t <= BUSTER_S / 4 && (!first || t < first))
            {
                first = t;
            }
        }
    }
    return first;
}

static void read_edges(const char* path)
{
    FILE* f = source(path);
    char line[512];
    Tick origin = 0, last = 0;
    bool ci = false;
    bool ignore_close = false;
    while (fgets(line, sizeof(line), f))
    {
        Tick t;
        char verb[32], arg[48] = "";
        need(sscanf(line, "%" SCNd64 " %31s %47s", &t, verb, arg) >= 2, "edge");
        if (!strcmp(verb, "origin"))
        {
            origin = strtoll(arg, NULL, 10);
            continue;
        }
        t += origin;
        need(t >= last && origin, "edge order");
        last = t;
        if (!strcmp(verb, "time"))
        {
            edges_end = t;
        }
        if (t >= stop)
        {
            continue;
        }
        Hold* h = &holds[nholds];
        if (!strcmp(verb, "ci.pid+"))
        {
            ci = true;
        }
        else if (!strcmp(verb, "ci.pid-"))
        {
            ci = false;
        }
        else if (!strcmp(verb, "open"))
        {
            need(nopens < BUSTER_N && *arg, "opens");
            opens[nopens++] = (Open){ *arg, t };
        }
        else if (!strcmp(verb, "set"))
        {
            if (h->start == t)
            {
                duplicates++;
                continue;
            }
            if (h->start)
            {
                const Tick release = earlier_clear(h->start, t);
                corroborated_clears += release != 0;
                finish(release ? release : t, !release);
            }
            holds[nholds].start = t;
            holds[nholds].ci = ci;
        }
        else if (!strcmp(verb, "clear"))
        {
            if (h->start || !nholds)
            {
                finish(t, false);
            }
            else
            {
                extra_edges++;
            }
        }
        else if (!strcmp(verb, "settle+"))
        {
            // Count one invocation, including the near-simultaneous open
            // for the shebang. A later read of this file (e.g. sha256sum
            // at +4241 s) cannot extend a completed settling interval.
            ignore_close = !h->start || (h->minus && t - h->minus > 50000000);
            later_open += ignore_close;
            if (!ignore_close && !h->plus)
            {
                h->plus = t;
            }
        }
        else if (!strcmp(verb, "settle-") && h->plus && !ignore_close)
        {
            h->minus = t;
        }
    }
    if (holds[nholds].start)
    {
        finish(stop, false);
    }
    need(!ferror(f) && !fclose(f) && origin <= begin && edges_end >= stop, "edge coverage");
}

static Tick high(Tick a, Tick b)
{
    return a > b ? a : b;
}

static Tick low(Tick a, Tick b)
{
    return a < b ? a : b;
}

// Use a positive overlap of the sampled grant and the owner interval; never assume FIFO.
// Prefer the continuity stream except when a request predates it or the streams disagree.
static Request* match(Stream* s, const Hold* h)
{
    Request* best = NULL;
    Tick score = 0;
    for (int id = 1; id <= s->high; id++)
    {
        Request* r = &s->r[id];
        if (r->grant.hi && r->lock == 'M')
        {
            const Tick overlap = low(h->end, r->last.hi) - high(h->start, r->grant.lo);
            if (overlap > score)
            {
                score = overlap;
                best = r;
            }
        }
    }
    return best;
}

static void identify(Hold* h, const char* name)
{
    need(!*h->id || !strcmp(h->id, name), "different manifests in one hold");
    strcpy(h->id, name);
}

// For a given manifest and event type the gap between adjacent measurements is
// large. Accept only unique matches within 250 ms, never a guess at a boundary.
// Both timestamps follow the FS event. The listener without /proc reads is
// generally faster, especially during a handoff. Preserve both timestamps.
static void pair_cell(Tick t, char kind, const char* id)
{
    Cell* match = NULL;
    for (int j = 0; j < ncells; j++)
    {
        Cell* c = &cells[j];
        if (c->kind == kind && llabs(c->t - t) <= BUSTER_S / 4 && !strcmp(id, c->id))
        {
            need(!match && !c->fast, "ambiguous cell time");
            match = c;
        }
    }
    if (match)
    {
        match->fast = t;
        max_delay = high(max_delay, llabs(match->t - t));
        paired++;
    }
    else if (t < stop)
    {
        unresolved++;
    }
}

static Tick event_time(const Cell* c)
{
    return c->fast ? low(c->t, c->fast) : c->t;
}

static void join(void)
{
    for (int j = 1; j < ncells; j++)
    {
        need(event_time(cells + j) >= event_time(cells + j - 1), "cell order");
    }
    int cursor = 0;
    for (int i = 0; i < nholds; i++)
    {
        Hold* h = &holds[i];
        Request* a = match(&primary, h);
        Request* b = match(&extra, h);
        if (b && !b->left && (!a || a->left || a->first.hi >= extra.origin))
        {
            h->req = b;
            h->source = 'X';
        }
        else
        {
            h->req = a ? a : b;
            h->source = a ? 'P' : b ? 'X' : '-';
        }
        if (h->req && *h->req->id)
        {
            identify(h, h->req->id);
        }
        if (h->req)
        {
            need(!i || holds[i - 1].req != h->req, "same grant assigned twice");
        }
        while (cursor < ncells && event_time(cells + cursor) < h->end)
        {
            Cell* c = &cells[cursor++];
            if (event_time(c) >= h->start)
            {
                reassigned += c->t >= h->end;
                need(!h->plus || event_time(c) >= h->minus, "cell during settling");
                identify(h, c->id);
                h->parts += c->kind == 'p';
                h->receipts += c->kind == 'r';
            }
        }
    }
}

// For pre-activity linker receipts only. Convert the filesystem times to this
// boot's clock by linear interpolation. Neither timestamp is used as a lock edge.
static Tick raw_time(double epoch)
{
    const Tick target = (Tick)(epoch * 1e9);
    int i = 1;
    while (i < nanchors && anchors[i].lo < target)
    {
        i++;
    }
    Tick t = 0;
    if (i < nanchors && anchors[i - 1].lo <= target)
    {
        const Interval a = anchors[i - 1], b = anchors[i];
        const double fraction = (double)(target - a.lo) / (double)(b.lo - a.lo);
        t = a.hi + (Tick)(fraction * (b.hi - a.hi));
    }
    return t;
}

static void label(Tick from, Tick to, char kind, const char* id)
{
    if (from && from < stop)
    {
        int i = 0;
        while (i < nholds && holds[i].end < from)
        {
            i++;
        }
        if (i < nholds && from >= holds[i].start && to <= holds[i].end)
        {
            Hold* h = &holds[i];
            need(!h->activity || h->activity == kind, "conflicting workloads");
            h->activity = kind;
            h->observed++;
            if (kind == 'S')
            {
                identify(h, id);
            }
        }
        else
        {
            unmatched++;
        }
    }
}

static void activity(const char* early, const char* later)
{
    FILE* f = source(early);
    char line[256];
    while (fgets(line, sizeof(line), f))
    {
        char kind, id[17];
        double mtime, ctime;
        need(sscanf(line, "%c %16s %lf %lf", &kind, id, &mtime, &ctime) == 4 && strchr("LT", kind), "early");
        label(raw_time(mtime), raw_time(ctime), kind, id);
    }
    need(!ferror(f) && !fclose(f), "early file");
    f = source(later);
    while (fgets(line, sizeof(line), f))
    {
        char kind, id[17], verb[32];
        Tick t;
        if (sscanf(line, "%" SCNd64 " %c %16s %31s", &t, &kind, id, verb) == 4 && strchr("LTS", kind))
        {
            if (kind == 'S' && (!strcmp(verb, "rename") || !strcmp(verb, "part")))
            {
                pair_cell(t, *verb, id);
            }
            if (!strcmp(verb, "rename"))
            {
                label(t, t, kind, id);
            }
        }
    }
    need(!ferror(f) && !fclose(f), "activity file");
}

static int open_count(const Request* r)
{
    int n = 0;
    for (int j = 0; j < nopens; j++)
    {
        if (opens[j].lock == r->lock && opens[j].at >= r->first.lo && opens[j].at <= r->first.hi + 50000000)
        {
            n++;
        }
    }
    return n;
}

static const char* kind(const Request* r)
{
    const char* state = "unmatched";
    if (r)
    {
        if (r->left)
        {
            state = "left";
        }
        else if (!r->grant.hi || r->grant.lo >= stop)
        {
            state = r->release.hi && r->release.hi < stop ? "lost" : "pending";
        }
        else if (!open_count(r))
        {
            state = "orphan";
        }
        else
        {
            state = r->waited ? "blocked" : "direct";
        }
    }
    return state;
}

static void request(FILE* f, const Request* r, Tick written)
{
    if (!r)
    {
        fputs("0\tunmatched\t0\t0\t-1\t-1\t-1\t-1\t-1\t-1\t-1\t-1\t-1\t-1\t-1\t-1", f);
    }
    else
    {
        const Tick earliest = r->first.lo;
        Tick latest = r->grant.hi;
        if (written && written >= r->grant_lo && written < latest)
        {
            // The grant necessarily precedes observation of the wrapper's owner write.
            latest = written;
        }
        const Tick wait_low = r->waited ? high(0, r->blocked.lo - r->first.hi) : 0;
        const Tick wait_high = r->left || !r->grant.hi || latest < earliest ? -BUSTER_S : latest - earliest;
        const Tick hold_low = r->grant.hi ? high(0, r->last.lo - latest) : -BUSTER_S;
        const Tick hold_high = r->grant.hi && !(!r->waited && r->left) && r->release.hi ? r->release.hi - r->grant_lo : -BUSTER_S;
        fprintf(f, "%d\t%s\t%d\t%d\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f",
                r->number, kind(r), open_count(r), r->resumed, elapsed(earliest), elapsed(r->first.hi),
                elapsed(r->grant_lo), elapsed(latest), elapsed(r->last.lo), elapsed(r->release.hi),
                sec(wait_low), sec(wait_high), sec(hold_low), sec(hold_high), elapsed(r->blocked.lo), elapsed(r->grant.hi));
    }
}

static const char* const fields = "id\tstate\topens\tbridge\tattempt_lo\tattempt_hi\tgrant_lo\tgrant_hi\tlast_lo\trelease_hi\twait_lo\twait_hi\thold_lo\thold_hi\tlast_wait_lo\tgrant_snapshot_hi";

static char sweep_class(const char* id, Tick when)
{
    char lock = '-';
    for (int j = 1; *id && j <= primary.high; j++)
    {
        const Request* r = &primary.r[j];
        if (r->lock != 'M' && !strcmp(r->id, id) && r->grant.hi && r->grant_lo <= when && (!r->release.hi || r->release.hi >= when))
        {
            lock = r->lock;
        }
    }
    return lock;
}

static void print_holds(void)
{
    FILE* f = fopen("holds.tsv", "w");
    need(f != NULL, "holds");
    fprintf(f, "turn\tstream\tmanifest\tclass\tstart\tend\towner_s\tsettle_start\tsettle_end\tsettle_s\tpart\traw\twhole\t%s\tother_observer_raw\n", fields);
    for (int i = 0; i < nholds; i++)
    {
        const Hold* h = &holds[i];
        const char group = h->ci ? 'I' : *h->id ? sweep_class(h->id, h->start) : h->activity ? h->activity : 'U';
        const Tick settled = h->plus && h->minus && h->plus >= h->start && h->minus <= h->end ? h->minus - h->plus : -BUSTER_S;
        fprintf(f, "%d\t%c\t%s\t%c\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%d\t%d\t%d\t", i + 1, h->source,
                *h->id ? h->id : "-", group, elapsed(high(h->start, begin)), elapsed(h->end), sec(h->end - high(h->start, begin)),
                elapsed(h->plus), elapsed(h->minus), sec(settled), h->parts, h->receipts, h->start >= begin && !h->broken && h->end < stop);
        request(f, h->req, h->start);
        fprintf(f, "\t%d\n", h->observed);
    }
    need(!ferror(f) && !fclose(f), "write holds");
}

static void print_requests(void)
{
    FILE* f = fopen("requests.tsv", "w");
    need(f != NULL, "requests");
    fprintf(f, "stream\tlock\tmanifest\t%s\n", fields);
    for (int j = 0; j < 2; j++)
    {
        const Stream* s = j ? &extra : &primary;
        for (int i = 1; i <= s->high; i++)
        {
            const Request* r = &s->r[i];
            if (r->seen && r->first.hi < stop)
            {
                fprintf(f, "%c\t%c\t%s\t", j ? 'X' : 'P', r->lock, *r->id ? r->id : "-");
                request(f, r, 0);
                fputc('\n', f);
            }
        }
    }
    need(!ferror(f) && !fclose(f), "write requests");
}

static void print_cells(void)
{
    FILE* f = fopen("events.tsv", "w");
    need(f != NULL, "events");
    fputs("time\ttype\tmanifest\tcell\tturn\tprimary\tactivity\n", f);
    int which = 0;
    for (int k = 0; k < ncells && event_time(cells + k) < stop; k++)
    {
        Cell* c = &cells[k];
        const Tick t = event_time(c);
        while (which < nholds && t >= holds[which].end)
        {
            which++;
        }
        const int row = which < nholds && t >= holds[which].start ? which + 1 : 0;
        fprintf(f, "%.9f\t%c\t%s\t%s\t%d\t%.9f\t%.9f\n", elapsed(t), c->kind, c->id, c->name, row, elapsed(c->t), elapsed(c->fast));
    }
    need(!ferror(f) && !fclose(f), "write events");
}

int main(int argc, char** argv)
{
    need(argc == 7, "usage: kernel trace extra edges seconds early-other.tsv activity.log");
    stop = strtoll(argv[4], NULL, 10) * BUSTER_S;
    read_stream(&primary, argv[1]);
    read_stream(&extra, argv[2]);
    need(stop > begin && primary.end >= stop && extra.end >= stop, "short trace");
    read_edges(argv[3]);
    activity(argv[5], argv[6]);
    join();
    print_holds();
    print_requests();
    print_cells();
    printf("origin_ns=%" PRId64 " seconds=%.0f X_start=%.6f holds=%d irregular=%d extra_clear=%d peak_M_waiters=%d/%d duplicates=%d/%d\n",
           begin, sec(stop - begin), elapsed(extra.origin), nholds, irregular, extra_edges, primary.peak, extra.peak, primary.duplicates, extra.duplicates);
    printf("unmatched ancillary receipts=%d\n", unmatched);
    printf("corroborated clears=%d duplicate sets=%d extra script opens=%d\n", corroborated_clears, duplicates, later_open);
    printf("corroborated events=%d max separation_s=%.9f recovered before release=%d unpaired auxiliary events=%d\n",
           paired, sec(max_delay), reassigned, unresolved);
    return 0;
}
