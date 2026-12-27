// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Fixed-arrival sensitivity only. Observed turn order, boundaries and gaps are
// held fixed. No change to scheduling and no counterfactual qualification.
// Re-run for each wait endpoint; these are two scenarios, not a confidence band.
#define main metrics_main
#include "metrics.c"
#undef main

static double reduction[BUSTER_LIMIT], delay[BUSTER_LIMIT], starts[BUSTER_LIMIT], ends[BUSTER_LIMIT];

static void costs(void)
{
    FILE* f = fopen("accounts.tsv", "r");
    char line[1024], id[17];
    check(f && fgets(line, sizeof(line), f));
    int n = 0;
    while (fgets(line, sizeof(line), f))
    {
        int row;
        double residual, cut;
        check(sscanf(line, "%d %16s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %*s %lf %*s %lf", &row, id, &residual, &cut) == 4);
        check(n < row && row <= count && !strcmp(id, h[row - 1].id));
        check(cut >= 0 && cut <= fmax(0, residual) && cut < h[row - 1].service);
        reduction[row - 1] = cut;
        n = row;
    }
    check(!ferror(f) && !fclose(f));
}

static void play(bool faster, bool high)
{
    double shift = 0;
    for (int i = 0; i < count; i++)
    {
        const Hold* r = h + i;
        const double cut = faster ? reduction[i] : 0;
        // The next service cannot start before its own fixed arrival. Keep
        // every original gap. Stop propagation at an unmeasured acquisition.
        const double wait = high ? r->hi : r->lo;
        const double gain = known(r, false) ? fmin(wait, shift) : 0;
        delay[i] = known(r, false) ? wait - gain : -1;
        starts[i] = r->start - gain;
        ends[i] = r->end - gain - cut;
        shift = gain + cut;
        check(gain >= 0 && starts[i] <= r->start && ends[i] <= r->end && (!i || starts[i] + 1e-8 >= ends[i - 1]));
        check(!known(r, false) || (delay[i] >= 0 && delay[i] <= wait));
        check(faster || (starts[i] == r->start && ends[i] == r->end && (delay[i] < 0 || delay[i] == wait)));
    }
}

static void report(char group, bool faster, bool high)
{
    int n = 0, m = 0, over = 0, served = 0;
    double owner = 0, sum = 0, saved = 0, gain = 0;
    for (int i = 0; i < count; i++)
    {
        const Hold* r = h + i;
        if (selected(r, group))
        {
            served++;
            const double adjusted = ends[i] - starts[i];
            owner += adjusted;
            saved += faster ? reduction[i] : 0;
            gain += r->end - ends[i];
            if (r->whole)
            {
                lengths[m++] = adjusted;
                over += adjusted > 120;
            }
            if (delay[i] >= 0)
            {
                sum += lower[n++] = delay[i];
            }
        }
    }
    if (served)
    {
        qsort(lower, n, sizeof(double), cmp);
        qsort(lengths, m, sizeof(double), cmp);
        printf("%s\t%s\t%c\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%.6f\n",
               faster ? "loader" : "identity", high ? "upper" : "lower", group, served, n, m,
               owner, saved, sum, q(lower, n, 50), q(lower, n, 95), q(lower, n, 100), q(lengths, m, 95), q(lengths, m, 100), over, gain);
    }
}

int main(void)
{
    load();
    costs();
    puts("scenario\twait_input\tclass\twindows\tknown\twhole\toccupancy_s\tsaved_s\twait_s\twait50_s\twait95_s\toldest_s\thold95_s\tmax_hold_s\tgt120\tsum_finish_advances_s");
    for (int scenario = 0; scenario < 4; scenario++)
    {
        const bool faster = scenario >= 2, high = scenario % 2;
        play(faster, high);
        for (const char* s = "*SGOABCDE-ILTU"; *s; s++)
        {
            report(*s, faster, high);
        }
    }
    return fflush(stdout) ? 2 : 0;
}
