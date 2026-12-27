// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Read only the TSV protocol. A marker can come after the rest of the log.
// Never infer completion, qualification or a grant here. Missing slices return 3.
#include <stdbool.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef unsigned long long Tick;
#define BUSTER_LIMIT 100000000000ULL
#define BUSTER_TURNS 512
#define BUSTER_RUNS 64

typedef struct
{
    Tick a, b;
    unsigned index, status;
} Span;

typedef struct
{
    Span request, entry, verify, held, returned, pause, resume;
    Span cells[128];
    bool reported[128];
    int count, flagged;
} Turn;

typedef struct
{
    char id[17], key[17];
    Span start, queue, admit, end, stale;
    unsigned first, count;
} Run;

static Run runs[BUSTER_RUNS];
static Turn turns[BUSTER_TURNS];
static unsigned nrun, nturn, row;
static bool cut;

static void check(bool valid)
{
    if (!valid)
    {
        fprintf(stderr, "turns: invalid or mismatched clock near row %u\n", row);
        exit(2);
    }
}

static double seconds(Tick t)
{
    return t * 1e-9;
}

static double length(Span s)
{
    return seconds(s.b - s.a);
}

static void fill(Span* out, Span s, bool point)
{
    check(!out->a && s.a && s.a <= s.b && (!point || s.a == s.b));
    *out = s;
}

static void controller(Run* run, const char* event, Span s)
{
    check(!s.index && (!s.status || (!strcmp(event, "end") && s.status == 1)));
    if (!strcmp(event, "start"))
    {
        check(strtoull(run->key, NULL, 16) == s.a);
        fill(&run->start, s, true);
    }
    else if (!strcmp(event, "queue"))
    {
        fill(&run->queue, s, true);
    }
    else if (!strcmp(event, "admit"))
    {
        fill(&run->admit, s, false);
    }
    else if (!strcmp(event, "superseded"))
    {
        fill(&run->stale, s, true);
    }
    else
    {
        check(!strcmp(event, "end"));
        fill(&run->end, s, true);
    }
}

static void holder(Turn* t, const char* event, Span s)
{
    check(!s.index || !strcmp(event, "cell") || !strcmp(event, "oversize") || !strcmp(event, "held"));
    check(!s.status || (strcmp(event, "request") && strcmp(event, "entry") && strcmp(event, "resume")));
    if (!strcmp(event, "request"))
    {
        fill(&t->request, s, true);
    }
    else if (!strcmp(event, "entry"))
    {
        fill(&t->entry, s, true);
    }
    else if (!strcmp(event, "verify"))
    {
        fill(&t->verify, s, false);
    }
    else if (!strcmp(event, "cell"))
    {
        check(t->count < 128 && s.index < 128);
        fill(&t->cells[t->count++], s, false);
    }
    else if (!strcmp(event, "oversize"))
    {
        check(t->count && !t->reported[t->count - 1]);
        const Span cell = t->cells[t->count - 1];
        check(s.a == cell.a && s.b == cell.b && s.index == cell.index && s.status == cell.status && s.b - s.a > BUSTER_LIMIT);
        t->reported[t->count - 1] = true;
        t->flagged++;
    }
    else if (!strcmp(event, "held"))
    {
        fill(&t->held, s, false);
    }
    else if (!strcmp(event, "return"))
    {
        fill(&t->returned, s, true);
    }
    else if (!strcmp(event, "pause"))
    {
        fill(&t->pause, s, true);
    }
    else
    {
        check(!strcmp(event, "resume"));
        fill(&t->resume, s, true);
    }
}

static Tick decimal(const char* field, Tick max)
{
    Tick n = 0;
    check(*field && (field[0] != '0' || !field[1]));
    for (const char* p = field; *p; p++)
    {
        check(*p >= '0' && *p <= '9');
        const unsigned digit = (unsigned)(*p - '0');
        check(n <= (max - digit) / 10u);
        n = n * 10u + digit;
    }
    return n;
}

static void read_row(char* line)
{
    row++;
    char* f[8];
    for (int j = 0; j < 8; j++)
    {
        f[j] = line;
        char* sep = strchr(line, j == 7 ? '\n' : '\t');
        check(sep && sep != line && (j < 7 || !sep[1]));
        *sep = 0;
        line = sep + 1;
    }
    const char* hex = "0123456789abcdef";
    char *id = f[1], *key = f[2], *event = f[3];
    check(!strcmp(f[0], "sweep-clock-v1") && strlen(id) == 16 && strspn(id, hex) == 16);
    check(strlen(key) == 25 && key[16] == '.' && strspn(key, hex) == 16 && strspn(key + 17, hex) == 8);
    key[16] = 0;
    const unsigned i = (unsigned)strtoul(key + 17, NULL, 16);
    const Span s = { decimal(f[4], ULLONG_MAX), decimal(f[5], ULLONG_MAX), (unsigned)decimal(f[6], 128), (unsigned)decimal(f[7], 255) };
    unsigned k = 0;
    while (k < nrun && (strcmp(id, runs[k].id) || strcmp(key, runs[k].key)))
    {
        k++;
    }
    if (k == nrun)
    {
        check(k < BUSTER_RUNS && !i && !strcmp(event, "start"));
        strcpy(runs[k].id, id);
        strcpy(runs[k].key, key);
        runs[k].first = nturn;
        nrun++;
    }
    Run* run = &runs[k];
    if (i == 0)
    {
        controller(run, event, s);
    }
    else
    {
        if (i > run->count)
        {
            check(nturn < BUSTER_TURNS && i == run->count + 1 && k + 1 == nrun && !strcmp(event, "request"));
            run->count++;
            nturn++;
        }
        holder(&turns[run->first + i - 1], event, s);
    }
}

static Tick after(Span span, Tick stamp)
{
    return !stamp || stamp >= span.b ? 0 : span.b - (span.a > stamp ? span.a : stamp);
}

static void emit(const Run* r)
{
    Tick last = r->start.a, outer = 0, paused = 0;
    if (!r->end.a || (r->queue.a && !r->admit.a))
    {
        cut = true;
    }
    check(!r->stale.a || (r->stale.a >= last && (!r->end.a || r->stale.a <= r->end.a)));
    if (r->admit.a)
    {
        check(r->queue.a >= last && r->admit.a >= r->queue.a);
        last = r->admit.b;
    }
    for (unsigned i = 0; i < r->count; i++)
    {
        Turn* t = &turns[r->first + i];
        check(r->admit.a && t->request.a >= last);
        if (!t->returned.a || !t->held.a || !t->entry.a || !t->verify.a || (!!t->pause.a != !!t->resume.a) ||
            (i + 1 < r->count && !t->pause.a))
        {
            cut = true;
            continue;
        }
        check(t->request.a <= t->entry.a && t->entry.a == t->verify.a && t->held.a == t->entry.a);
        check(t->held.index == (unsigned)t->count && t->held.b <= t->returned.a);
        check(t->held.status == t->returned.status);
        check(!t->verify.status || (t->count == 0 && t->held.status));
        Tick cell_ns = 0, prev = t->verify.b, indivisible = 0, later = 0;
        int big = 0;
        for (int j = 0; j < t->count; j++)
        {
            const Span cell = t->cells[j];
            check(cell.a >= prev && cell.b <= t->held.b && (!j || cell.index > t->cells[j - 1].index));
            check(!cell.status || (j == t->count - 1 && cell.status == t->held.status));
            cell_ns += cell.b - cell.a;
            prev = cell.b;
            big += cell.b - cell.a > BUSTER_LIMIT;
            if (r->stale.a && cell.a >= r->stale.a)
            {
                later += cell.b - cell.a;
            }
            else
            {
                indivisible += after(cell, r->stale.a);
            }
        }
        check(big == t->flagged && prev <= t->held.b);
        last = t->returned.a;
        outer += last - t->request.a;
        if (t->pause.a)
        {
            check(t->pause.a >= last && t->resume.a >= t->pause.a && t->pause.status == t->returned.status);
            paused += t->resume.a - t->pause.a;
            last = t->resume.a;
        }
        printf("%s\t%s\t%u\t%llu\t%llu\t%llu\t%llu\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%d\t%d\t%u\t%u\t%.9f\t%.9f\t%.9f\n",
               r->id, r->key, i + 1, t->request.a, t->entry.a, t->held.b, t->returned.a, seconds(t->entry.a - t->request.a),
               seconds(t->returned.a - t->held.b), seconds(t->resume.a - t->pause.a), length(t->held), length(t->verify),
               seconds(cell_ns), seconds(t->held.b - t->verify.b - cell_ns), t->count, t->flagged, t->verify.status, t->returned.status,
               seconds(after(t->held, r->stale.a)), seconds(indivisible), seconds(later));
    }
    if (r->end.a)
    {
        check(last <= r->end.a);
        const Tick total = r->end.a - r->start.a;
        const Tick accounted = r->admit.b - r->admit.a + outer + paused;
        check(accounted <= total);
        fprintf(stderr, "%s\t%s\t%u\t%u\t%.9f\t%.9f\t%.9f\t%.9f\t%.9f\t%llu\n", r->id, r->key, r->count, r->end.status, seconds(total),
                length(r->admit), seconds(outer), seconds(paused), seconds(total - accounted), r->stale.a);
    }
}

int main(void)
{
    char line[512];
    while (fgets(line, sizeof(line), stdin))
    {
        read_row(line);
    }
    check(!ferror(stdin) && nrun != 0);
    puts("manifest\trun\tturn\trequest_ns\tentry_ns\theld_end_ns\treturn_ns\tto_entry\tpost\tpause\theld\tverify\tcells\treading\tcount\toversize\tverify_status\tstatus\tpost_marker_held\tin_flight\tlater_cells");
    fprintf(stderr, "manifest\trun\tturns\texit\ttotal_s\tadmit_s\tcalls_s\tpause_s\tother_s\tmarker_ns\n");
    for (unsigned i = 0; i < nrun; i++)
    {
        emit(&runs[i]);
    }
    check(fflush(stdout) == 0 && fflush(stderr) == 0);
    return cut ? 3 : 0;
}
