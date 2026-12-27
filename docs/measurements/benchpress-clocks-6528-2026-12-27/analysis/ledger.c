// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Unit of completed sweep evidence: one exact manifest with a fully readable
// result and its last required receipt published inside this clock window.
// Over-limit results count as completed evidence. Never credit another head.
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUSTER_MAX_RUNS 1024
#define BUSTER_MAX_WINDOWS 65536
#define BUSTER_CC_CONTROL "64037b9b36656297"
#define BUSTER_OPT_CONTROL "8d50b450355d9906"

typedef struct
{
    char name[64];
    double measured;
    unsigned copies, rounds, seen;
} Receipt;

typedef struct
{
    char id[17], base[41], head[41], group;
    int status;
    unsigned corpora, count, retests, short_first, rounds;
    Receipt cells[128];
    bool control, have, left, conflict;
    unsigned queued, pending, total, finished, stopped, admitted, visible;
    unsigned windows, whole, started, renames, seen, first, last, repeated, outside, matched;
    unsigned known, blocked;
    double owner, settle, measured, inner, lo, hi, admit, published;
} Manifest;

typedef struct
{
    Manifest* run;
    unsigned number, raw, parts, whole, n, wrong;
    double owner, settle, sum, held, saving, timing, check, reading;
    char start[64], last[64];
} Window;

static Window holds[BUSTER_MAX_WINDOWS];
static Manifest runs[BUSTER_MAX_RUNS];
static unsigned count, length;
static double seconds;

static void check(bool valid)
{
    if (!valid)
    {
        fputs("ledger: inconsistent data\n", stderr);
        exit(2);
    }
}

#include "profile.h"

static FILE* input(const char* root, const char* name)
{
    char path[2048];
    const int n = snprintf(path, sizeof(path), "%s/%s", root, name);
    check(n > 0 && n < (int)sizeof(path));
    FILE* f = fopen(path, "r");
    if (!f)
    {
        fprintf(stderr, "ledger: missing %s\n", path);
        exit(2);
    }
    return f;
}

static Manifest* record(const char* id, char group)
{
    unsigned k = 0;
    while (k < count && strcmp(id, runs[k].id))
    {
        k++;
    }
    check(k < BUSTER_MAX_RUNS);
    Manifest* r = &runs[k];
    if (k == count)
    {
        check(strlen(id) == 16 && strspn(id, "0123456789abcdef") == 16);
        strcpy(r->id, id);
        r->status = -1;
        r->control = !strcmp(id, BUSTER_CC_CONTROL) || !strcmp(id, BUSTER_OPT_CONTROL);
        r->first = 128;
        r->group = '-';
        count++;
    }
    if (group != '-')
    {
        check((group >= 'A' && group <= 'E') && (r->group == '-' || r->group == group));
        r->group = group;
    }
    return r;
}

static void read_submissions(void)
{
    FILE* f = input(".", "requests.tsv");
    char line[1024], id[17], state[20], source, type;
    check(fgets(line, sizeof(line), f) != NULL);
    while (fgets(line, sizeof(line), f))
    {
        check(sscanf(line, "%c %c %16s %*u %19s", &source, &type, id, state) == 4);
        if (source == 'P' && type != 'M' && strcmp(id, "-"))
        {
            Manifest* r = record(id, type);
            r->queued++;
            r->left |= !strcmp(state, "left");
            r->pending += !strcmp(state, "pending");
        }
    }
    check(!ferror(f) && !fclose(f));
}

static void read_holds(void)
{
    FILE* f = input(".", "holds.tsv");
    char line[1024], id[17], state[20], type;
    check(fgets(line, sizeof(line), f) != NULL);
    while (fgets(line, sizeof(line), f))
    {
        check(++length < BUSTER_MAX_WINDOWS);
        Window* h = holds + length;
        double lo, hi;
        check(sscanf(line, "%u %*s %16s %c %*s %*s %lf %*s %*s %lf %u %u %u %*s %19s %*s %*s %*s %*s %*s %*s %*s %*s %lf %lf",
                     &h->number, id, &type, &h->owner, &h->settle, &h->parts, &h->raw, &h->whole, state, &lo, &hi) == 11);
        check(h->number == length);
        if (strcmp(id, "-"))
        {
            Manifest* r = h->run = record(id, type);
            r->windows++;
            r->whole += h->whole;
            r->started += h->parts;
            r->renames += h->raw;
            r->owner += h->owner;
            r->settle += fmax(0, h->settle);
            if (!strcmp(state, "blocked") || !strcmp(state, "direct"))
            {
                r->known++;
                r->blocked += !strcmp(state, "blocked");
                r->lo += lo;
                r->hi += hi;
            }
        }
    }
    check(!ferror(f) && !fclose(f));
}

static void receipts(Manifest* r, const char* path)
{
    FILE* f = input(path, "base.tsv");
    char line[1024], driver[16], id[17];
    while (fgets(line, sizeof(line), f))
    {
        check(!r->have);
        if (!strncmp(line, "cell\t", 5))
        {
            check(r->count < 128);
            Receipt* c = r->cells + r->count++;
            double a, b, d;
            check(sscanf(line, "cell %16s %*u %63s %u %u %lf %lf %lf", id, c->name, &c->rounds, &c->copies, &a, &b, &d) == 7);
            check(!strcmp(id, r->id));
            c->measured = (a + b + d) * 1e-9;
            check(c->measured > 0 && (c->copies == 2 || (c->copies == 4 && c->rounds == 25)));
        }
        else
        {
            unsigned total;
            check(sscanf(line, "manifest %16s %40s %40s %15s %u %d %u %u %u %u", id, r->base, r->head, driver,
                         &r->corpora, &r->status, &total, &r->short_first, &r->retests, &r->rounds) == 10);
            const char g = !strcmp(driver, "buster-opt") ? 'C' : !strcmp(driver, "buster-cc") ? 'A' : 'E';
            check(g != 'E' || !strcmp(driver, "buster-cxx"));
            check(record(id, g + (r->corpora < 8 && g != 'E')) == r && total == r->count);
            check(r->status == 3 || ((r->status == 0 || r->status == 1) && total && total == 8 * r->corpora + r->retests));
            r->have = true;
        }
    }
    check(r->have && !ferror(f) && !fclose(f));
}

static void published(Manifest* r, Window* h, const char* name, double t)
{
    check(h->run == r);
    if (!h->n)
    {
        strcpy(h->start, name);
    }
    strcpy(h->last, name);
    h->n++;
    unsigned i = 0;
    while (i < r->count && strcmp(r->cells[i].name, name))
    {
        i++;
    }
    if (i == r->count)
    {
        r->outside++;
        h->wrong++;
    }
    else
    {
        Receipt* c = r->cells + i;
        if (c->seen++)
        {
            r->repeated++;
        }
        else
        {
            r->conflict |= r->seen && i != r->last + 1;
            r->seen++;
            if (r->first == 128)
            {
                r->first = i;
            }
            r->last = i;
            r->measured += c->measured;
            h->sum += c->measured;
            if (r->group != 'E')
            {
                h->saving += saving(name).mean * 1e-9;
            }
            if (i + 1 == r->count)
            {
                r->published = t;
            }
        }
    }
}

static void read_events(void)
{
    FILE* f = input(".", "events.tsv");
    char line[512], name[64], id[17], kind;
    double t;
    unsigned hold;
    check(fgets(line, sizeof(line), f) != NULL);
    while (fgets(line, sizeof(line), f))
    {
        check(sscanf(line, "%lf %c %16s %63s %u", &t, &kind, id, name, &hold) == 5 && hold <= length && t >= 0 && t < seconds);
        if (kind == 'r')
        {
            check(hold > 0);
            published(record(id, '-'), holds + hold, name, t);
        }
    }
    check(!ferror(f) && !fclose(f));
}

// Require a unique exact set of cell names for each match. Before a restart a
// hold may be partial, so never apportion its duration to an unrelated turn.
static void log_turns(Manifest* r, const char* path)
{
    FILE* f = input(path, "log.tsv");
    char line[512], names[128][64];
    unsigned n = 0;
    while (fgets(line, sizeof(line), f))
    {
        unsigned a, held, timing, cells, verify, reading;
        if (sscanf(line, "admit %u", &a) == 1)
        {
            r->admit += a * 0.01;
            r->admitted++;
            n = 0;
        }
        else if (!strncmp(line, "cell\t", 5))
        {
            check(n < 128 && sscanf(line, "cell %63s", names[n]) == 1);
            n++;
        }
        else if (sscanf(line, "hold %u %u %u %u %u", &held, &timing, &cells, &verify, &reading) == 5)
        {
            r->total++;
            if (n && n == cells)
            {
                for (unsigned j = 1; j <= length; j++)
                {
                    Window* h = holds + j;
                    if (h->run != r || !h->whole || h->wrong || cells != h->n || strcmp(h->start, names[0]) ||
                        strcmp(h->last, names[n - 1]) || r->repeated || r->conflict)
                    {
                        continue;
                    }
                    unsigned first = 0;
                    while (first < r->count && strcmp(r->cells[first].name, names[0]))
                    {
                        first++;
                    }
                    check(first + n <= r->count);
                    for (unsigned k = 0; k < n; k++)
                    {
                        check(!strcmp(r->cells[first + k].name, names[k]));
                    }
                    check(!h->held && h->owner + 0.01 >= held * 0.01);
                    h->held = held * 0.01;
                    h->timing = timing * 0.01;
                    h->check = verify * 0.01;
                    h->reading = reading * 0.01;
                    check(h->timing + 0.005 >= h->sum);
                    r->matched++;
                    r->inner += h->held;
                }
            }
            n = 0;
        }
        else if (!strcmp(line, "done\n"))
        {
            r->finished++;
        }
        else if (!strcmp(line, "stop\n"))
        {
            r->stopped++;
        }
        else
        {
            check(!strcmp(line, "wait\n"));
        }
    }
    check(!ferror(f) && !fclose(f));
}

static bool complete(const Manifest* r)
{
    return (r->status == 0 || r->status == 1) && r->published > 0 && r->published < seconds &&
           r->last + 1 == r->count && !r->repeated && !r->outside && !r->conflict;
}

static bool full_window(const Manifest* r)
{
    return complete(r) && !r->left && r->queued && r->seen == r->count && r->matched == r->windows && r->windows == r->total;
}

static void accounts(void)
{
    FILE* out = fopen("accounts.tsv", "w");
    check(out != NULL);
    fputs("turn\tmanifest\tclass\tcontrol\twhole\towner_s\tsettle_s\traw\taccepted\tprocess_s\tinner_s\tverify_s\treading_s\tcell_residual_s\twrapper_inside_s\tmodel_s\n", out);
    for (unsigned j = 1; j <= length; j++)
    {
        const Window* h = holds + j;
        const Manifest* r = h->run;
        if (r)
        {
            check(h->n == h->raw);
            const double residual = h->held ? h->timing - h->sum : -1;
            // Do not project savings on unmapped turns or spend any raw sample time.
            const double delta = residual >= h->saving ? h->saving : 0;
            fprintf(out, "%u\t%s\t%c\t%d\t%u\t%.9f\t%.9f\t%u\t%u\t%.9f\t%.2f\t%.2f\t%.2f\t%.9f\t%.9f\t%.9f\n",
                    j, r->id, r->group, r->control, h->whole, h->owner, h->settle, h->raw, h->raw - h->wrong, h->sum, h->held,
                    h->check, h->reading, residual, h->held ? h->owner - h->held : -1, delta);
        }
    }
    check(!ferror(out) && !fclose(out));
}

static bool selected(const Manifest* r, char k)
{
    const bool full = r->group == 'A' || r->group == 'C';
    return k == '*' || r->group == k || (k == 'O' && r->control) || (k == 'G' && !r->control) ||
           (k == 'F' && full && !r->control) || (k == 'P' && !full && !r->control);
}

static void rate(FILE* out, char k)
{
    unsigned n = 0, finished = 0, from_here = 0, pass = 0, turns = 0, turns_known = 0, valid = 0;
    unsigned observed = 0, logged = 0, all = 0, raw = 0, in_window = 0, available = 0, marked = 0;
    double service = 0, settled = 0, held = 0, process = 0;
    for (unsigned i = 0; i < count; i++)
    {
        const Manifest* r = runs + i;
        if (selected(r, k))
        {
            n++;
            service += r->owner;
            settled += r->settle;
            held += r->inner;
            process += r->measured;
            all += r->windows;
            logged += r->matched;
            valid += r->seen;
            raw += r->renames;
            available += r->have;
            if (complete(r))
            {
                finished++;
                pass += r->status == 0;
                observed += r->windows;
                if (r->total && r->finished)
                {
                    turns_known++;
                    turns += r->total;
                }
                if (full_window(r))
                {
                    from_here++;
                    in_window += r->windows;
                }
                marked += r->control;
            }
        }
    }
    if (n)
    {
        fprintf(out, "%c\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%.6f\t%.6f\t%.6f\t%.6f\t%.9f\t%.9f\t%.9f\t%.9f\t%.6f\t%.6f\n",
                k, n, available, all, logged, raw, valid, finished, pass, finished - pass, marked, from_here, observed, turns_known, turns, in_window,
                service, settled, held, process, finished * 3600.0 / seconds, pass * 3600.0 / seconds, from_here * 3600.0 / seconds,
                service ? finished * 3600.0 / service : -1, turns_known ? (double)turns / turns_known : -1, from_here ? (double)in_window / from_here : -1);
    }
}

static void describe(const Manifest* r)
{
    printf("%s\t%c\t%d\t%d\t%d\t%d\t%u\t%u\t%u\t%u\t%.2f\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%.9f\t%.9f\t%.9f\t%u\t%u\t%.9f\t%.9f\t%.9f\t%.9f\t%u\t%u\t%u\t%u\t%d\n",
           r->id, r->group, r->control, r->status, complete(r), full_window(r), r->queued, r->left, r->pending, r->admitted,
           r->admit, r->total, r->finished, r->stopped, r->windows, r->whole, r->matched, r->started, r->renames, r->count,
           r->seen, r->short_first, r->retests, r->published, r->owner, r->settle, r->known, r->blocked, r->lo, r->hi, r->inner,
           r->measured, r->rounds, r->corpora, r->repeated, r->outside, r->conflict);
}

int main(int argc, char** argv)
{
    check(argc >= 2 && (seconds = strtod(argv[1], NULL)) > 0 && seconds < 1e6);
    read_profile("profile.tsv");
    read_submissions();
    read_holds();
    for (int i = 2; i < argc; i++)
    {
        const char* dir = strrchr(argv[i], '/');
        receipts(record(dir ? dir + 1 : argv[i], '-'), argv[i]);
    }
    read_events();
    for (int i = 2; i < argc; i++)
    {
        const char* dir = strrchr(argv[i], '/');
        log_turns(record(dir ? dir + 1 : argv[i], '-'), argv[i]);
    }
    puts("manifest\tclass\tcontrol\treader\tcompleted\twithin_window\tqueue_segments\tcarry_in\tpending\tadmissions\tadmit_s\tlog_turns\tdone\tstops\twindows\twhole\tmatched\tparts\traw\tall_accepted\tin_window\tshort\tretests\tlast_receipt_s\towner_s\tsettle_s\tknown_wait\tblocked\tsum_lo\tsum_hi\tmatched_inner_s\tobserved_process_s\trounds\tcorpora\trepeated\tunknown\tconflict");
    for (unsigned i = 0; i < count; i++)
    {
        describe(&runs[i]);
    }
    accounts();
    FILE* out = fopen("rates.tsv", "w");
    check(out != NULL);
    fputs("class\tmanifests\tretrieved\twindows\tmatched\traw\taccepted\tcompleted\twithin_limit\tover\tcontrols\twithin_window\tvisible_turns\twith_total_turns\ttotal_turns\twithin_window_turns\towner_s\tsettle_s\tmatched_inner_s\tobserved_process_s\tcompleted_per_hour\twithin_limit_per_hour\twithin_window_per_hour\tcompleted_per_class_busy_hour\tturns_per_completed\tturns_per_within_window\n", out);
    for (const char* c = "*GOFPABCDE-"; *c; c++)
    {
        rate(out, *c);
    }
    return ferror(out) || fclose(out) || fflush(stdout);
}
