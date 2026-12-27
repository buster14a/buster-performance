// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Attribute elapsed seconds to wall-time bins, splitting rather than rounding
// across hour boundaries. Sums of overlapping waits are reported separately.
#define main metrics_main
#include "metrics.c"
#undef main

typedef struct
{
    double stamp;
    int control, result;
} Result;

static Result results[1024];
static int finished;

static void read_results(void)
{
    FILE* f = fopen("evidence.tsv", "r");
    char line[2048];
    check(f && fgets(line, sizeof(line), f));
    while (fgets(line, sizeof(line), f))
    {
        int ok;
        check(finished < 1024);
        Result* p = results + finished;
        check(sscanf(line, "%*s %*s %d %d %d %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %lf",
                     &p->control, &p->result, &ok, &p->stamp) == 4);
        if (ok)
        {
            check(p->stamp > 0 && (p->result == 0 || p->result == 1));
            finished++;
        }
    }
    check(!ferror(f) && !fclose(f));
}

// Union of observed intervals from first granted snapshot (or earlier
// observation of its owner write) to the last snapshot still granted.
// No extrapolation across different holders or uncovered time.
static void segment(double start, double end)
{
    double occupied = 0, certain = 0, last = start, settle = 0, sweep_wait = 0, other_wait = 0;
    double sum[256] = { 0 };
    int turns = 0, sweep_turns = 0, completions = 0, passed = 0, controls = 0, long_turns = 0;
    for (int i = 0; i < count; i++)
    {
        const Hold* r = h + i;
        const double service = overlap(start, end, r->start, r->end);
        occupied += service;
        const bool sweep = selected(r, 'S');
        const unsigned k = sweep ? (selected(r, 'O') ? 'O' : 'G') : (unsigned char)r->kind;
        sum[k] += service;
        if (r->granted >= 0 && r->last_granted >= r->granted)
        {
            certain += overlap(fmax(start, last), end, r->granted, r->last_granted);
            last = fmax(last, r->last_granted);
        }
        if (r->settle >= 0)
        {
            settle += overlap(start, end, r->plus, r->minus);
        }
        if (r->whole && start <= r->start && r->start < end)
        {
            turns++;
            sweep_turns += sweep;
            long_turns += r->service > 120;
        }
        if (known(r, true))
        {
            const double seconds = overlap(start, end, r->first, r->last);
            sweep_wait += sweep ? seconds : 0;
            other_wait += sweep ? 0 : seconds;
        }
    }
    for (int i = 0; i < finished; i++)
    {
        const Result z = results[i];
        if (start <= z.stamp && z.stamp < end)
        {
            completions++;
            passed += z.result == 0;
            controls += z.control;
        }
    }
    check(occupied <= end - start + 1e-6 && certain <= end - start + 1e-6);
    check(fabs(occupied - sum['G'] - sum['O'] - sum['L'] - sum['T'] - sum['I'] - sum['U']) < 1e-5);
    printf("%.3f\t%.3f\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%d\t%d\n",
           start, end, turns, sweep_turns, long_turns, certain, occupied, sum['G'], sum['O'], sum['L'], sum['T'], sum['I'], sum['U'],
           settle, sweep_wait, other_wait, completions, passed, controls);
}

// Guard against optimism from complete cases. Let an acquisition missing
// either endpoint be anywhere between zero and +infinity. This is separate
// from the request backlog that has not entered an owner window.
static void sensitivity(FILE* f, char group)
{
    int n = 0, missing = 0;
    for (int i = 0; i < count; i++)
    {
        const Hold* r = h + i;
        if (selected(r, group))
        {
            const bool ok = known(r, false);
            lower[n] = ok ? r->lo : 0;
            upper[n] = ok ? r->hi : INFINITY;
            n++;
            missing += !ok;
        }
    }
    if (n)
    {
        qsort(lower, n, sizeof(double), cmp);
        qsort(upper, n, sizeof(double), cmp);
        fprintf(f, "%c\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n", group, n, missing,
                q(lower, n, 50), q(upper, n, 50), q(lower, n, 95), q(upper, n, 95), q(lower, n, 100), q(upper, n, 100));
    }
}

int main(int argc, char** argv)
{
    check(argc == 2);
    const double seconds = strtod(argv[1], NULL);
    check(seconds > 0 && seconds < 1e6);
    load();
    read_results();
    puts("start_s\tend_s\twhole_starts\tsweep_starts\tgt120\tconfirmed_granted_s\towner_s\tother_sweeps_s\tcontrols_s\tlinker_s\tbuild_times_s\tci_s\tother_s\tsettle_subset_s\tsweep_waiter_s\tother_waiter_s\tcompleted\twithin_limit\tcontrol_completions");
    for (double start = 0; start < seconds; start += 3600)
    {
        segment(start, fmin(seconds, start + 3600));
    }
    segment(0, seconds);
    FILE* f = fopen("sensitivity.tsv", "w");
    check(f != NULL);
    fputs("class\twindows\tmissing\tp50_lo\tp50_hi\tp95_lo\tp95_hi\toldest_lo\toldest_hi\n", f);
    for (const char* c = "*SGOABCDE-ILTU"; *c; c++)
    {
        sensitivity(f, *c);
    }
    return ferror(f) || fclose(f) || fflush(stdout);
}
