// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Input: holds.tsv. Sum serialized service ONCE. Waiting is demand, charged
// separately to the observed holder(s) it overlaps. Never add waits to service.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define BUSTER_LIMIT 65536

typedef struct
{
    char id[17], kind, state[16];
    int row, whole, part, raw;
    double start, end, plus, minus, service, settle;
    double absent, first, last, granted, last_granted, lo, hi, min_hold, max_hold;
} Hold;

static Hold h[BUSTER_LIMIT];
static double lower[BUSTER_LIMIT], upper[BUSTER_LIMIT], lengths[BUSTER_LIMIT], settles[BUSTER_LIMIT];
static int count;

static void check(bool valid)
{
    if (!valid)
    {
        fprintf(stderr, "metrics: invalid interval near row %d\n", count + 1);
        exit(2);
    }
}

static int cmp(const void* a, const void* b)
{
    const double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}

static double q(double* sample, int n, int percent)
{
    return n ? sample[(percent * n + 99) / 100 - 1] : -1;
}

static double overlap(double a, double b, double x, double y)
{
    return fmax(0, fmin(b, y) - fmax(a, x));
}

static bool selected(const Hold* r, char k)
{
    const bool sweep = strcmp(r->id, "-") != 0;
    const bool own = !strcmp(r->id, "64037b9b36656297") || !strcmp(r->id, "8d50b450355d9906");
    return k == '*' || r->kind == k || (k == 'S' && sweep) || (k == 'O' && own) || (k == 'G' && sweep && !own);
}

static void load(void)
{
    char line[1024];
    check(fgets(line, sizeof(line), stdin) != NULL);
    while (fgets(line, sizeof(line), stdin))
    {
        check(count < BUSTER_LIMIT);
        Hold* r = &h[count];
        check(sscanf(line, "%d %*s %16s %c %lf %lf %lf %lf %lf %lf %d %d %d %*s %15s %*s %*s %lf %lf %*s %lf %lf %*s %lf %lf %lf %lf %lf",
                     &r->row, r->id, &r->kind, &r->start, &r->end, &r->service, &r->plus, &r->minus, &r->settle, &r->part,
                     &r->raw, &r->whole, &r->state[0], &r->absent, &r->first, &r->granted, &r->last_granted, &r->lo, &r->hi,
                     &r->min_hold, &r->max_hold, &r->last) == 22);
        check(r->row == count + 1 && (!count || h[count - 1].end <= r->start) && r->start <= r->end && fabs(r->end - r->start - r->service) < 1e-6);
        count++;
    }
    check(!ferror(stdin));
}

static void describe(char k)
{
    double service = 0, setup = 0;
    int rows = 0, n = 0, ns = 0, long_edge = 0, long_low = 0, long_high = 0, bounded = 0, short_rows = 0, raw = 0;
    for (int i = 0; i < count; i++)
    {
        const Hold* r = &h[i];
        if (selected(r, k))
        {
            rows++;
            raw += r->raw;
            service += r->service;
            if (r->settle >= 0)
            {
                settles[ns++] = r->settle;
                setup += r->settle;
            }
            if (r->whole)
            {
                lengths[n++] = r->service;
                long_edge += r->service > 120;
                short_rows += r->service <= 1;
                if (r->max_hold >= 0)
                {
                    bounded++;
                    long_low += r->min_hold > 120;
                    long_high += r->max_hold > 120;
                }
            }
        }
    }
    qsort(lengths, n, sizeof(double), cmp);
    qsort(settles, ns, sizeof(double), cmp);
    if (rows)
    {
        printf("%c\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%d\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%d\n",
               k, rows, n, service, q(lengths, n, 50), q(lengths, n, 95), q(lengths, n, 100), short_rows, long_edge, bounded, long_low, long_high,
               ns, setup, q(settles, ns, 50), q(settles, ns, 95), q(settles, ns, 100), raw);
    }
}

static bool known(const Hold* r, bool blocked_only)
{
    return !strcmp(r->state, "blocked") || (!blocked_only && !strcmp(r->state, "direct"));
}

static void latency(FILE* out, char k, bool blocked_only, double start)
{
    int n = 0, total = 0, blocked = 0;
    double lo = 0, hi = 0;
    for (int i = 0; i < count; i++)
    {
        const Hold* r = &h[i];
        if (selected(r, k) && r->start >= start)
        {
            total++;
            if (known(r, blocked_only))
            {
                check(r->lo >= 0 && r->hi >= r->lo);
                blocked += !strcmp(r->state, "blocked");
                lo += lower[n] = r->lo;
                hi += upper[n] = r->hi;
                n++;
            }
        }
    }
    if (total)
    {
        qsort(lower, n, sizeof(double), cmp);
        qsort(upper, n, sizeof(double), cmp);
        fprintf(out, "%c\t%s\t%.3f\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n", k,
                blocked_only ? "blocked" : "served", start, total, n, blocked, lo, hi, q(lower, n, 50), q(upper, n, 50),
                q(lower, n, 95), q(upper, n, 95), q(lower, n, 100), q(upper, n, 100));
    }
}

// Conservative exposure: only from the first observed blocked snapshot's upper time
// to the last blocked snapshot's lower time. No inference about unobserved FIFO order.
static void charge(FILE* out, char k)
{
    double seconds = 0, occupied = 0, setup = 0;
    double buckets[256] = { 0 };
    for (int i = 0; i < count; i++)
    {
        const Hold* r = &h[i];
        if (selected(r, k) && known(r, true) && r->lo > 0)
        {
            seconds += r->lo;
            for (int j = i - 1; j >= 0 && h[j].end >= r->first; j--)
            {
                const Hold* w = &h[j];
                const double amount = overlap(r->first, r->last, w->start, w->end);
                buckets[(unsigned char)(selected(w, 'S') ? 'S' : w->kind)] += amount;
                occupied += amount;
                if (w->settle >= 0)
                {
                    setup += overlap(r->first, r->last, w->plus, w->minus);
                }
            }
        }
    }
    if (seconds)
    {
        fprintf(out, "%c\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n", k, seconds,
                buckets['S'], buckets['L'], buckets['T'], buckets['I'], buckets['U'], seconds - occupied, setup);
    }
}

int main(void)
{
    load();
    FILE* waits = fopen("waits.tsv", "w");
    FILE* exposure = fopen("exposure.tsv", "w");
    check(waits && exposure);
    puts("class\twindows\twhole\toccupancy_s\tp50_s\tp95_s\tmax_s\tle1\tgt120\tbounded\tgt120_lo\tgt120_hi\tsettles\tsettle_s\tsettle50\tsettle95\tsettle_max\traw");
    fputs("class\tset\tfrom_s\twindows\tused\tblocked\tsum_lo\tsum_hi\tp50_lo\tp50_hi\tp95_lo\tp95_hi\tmax_lo\tmax_hi\n", waits);
    fputs("waiting\tblocked_s\tsweep\tlinker\tbuild_times\tci\tother\tgap\tsettling_subset\n", exposure);
    for (const char* s = "*SGOABCDE-ILTU"; *s; s++)
    {
        describe(*s);
        latency(waits, *s, false, 0);
        latency(waits, *s, true, 0);
        latency(waits, *s, false, 1800);
        charge(exposure, *s);
    }
    return fclose(waits) || fclose(exposure) || fflush(stdout);
}
