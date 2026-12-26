// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// System-wide UMC CAS events. The quiet intervals measure background rate.
// Subtract rates at equal duration and leave negative values visible.
#define main budget_main
#include "budget.c"
#undef main

enum { Directions = 3, ReadData = 0, WriteData = 1, BothData = 2 };
typedef struct Count Count;
struct Count
{
    double b[Directions];
    double ns;
    double wall;
};

static const char* const direction[] = { "read", "write", "sum" };
static Count decode(char** v)
{
    Count c = { 0 };
    c.wall = (double)number(v[5]);
    const double us = (double)number(v[6]);
    for (int i = 0; i < 2; ++i)
    {
        const double ns = (double)number(v[7 + 3*i]);
        c.ns += ns * .5;
        insist(ns > .95 * us && ns < 2. * us, "UMC interval");
        for (int j = 0; j < 2; ++j)
        {
            const double b = (double)number(v[8 + 3*i + j]) * 64.;
            c.b[j] += b;
            c.b[BothData] += b;
        }
    }
    return c;
}

static void report_one(FILE* out, int m, int p, Count (*a)[3], int n)
{
    const Row* row = &rows[m][p];
    const Row* one = &rows[units[p] == 1 ? Native : Cold][p];
    for (int i = 0; i < Directions; ++i)
    {
        double gross[Reps], background[Reps], net[Reps], ratio[Reps], elapsed[Reps];
        double flow[Reps], gross_rate[Reps], correction[Reps], spread[Reps];
        for (int r = 0; r < n; ++r)
        {
            const Count* t = a[r];
            const double pre = t[0].b[i] / t[0].ns;
            const double post = t[2].b[i] / t[2].ns;
            const double time = t[1].ns;
            gross[r] = t[1].b[i];
            background[r] = time * .5 * (pre + post);
            net[r] = gross[r] - background[r];
            elapsed[r] = time / 1e6;
            ratio[r] = time / t[1].wall;
            flow[r] = net[r] / time;
            gross_rate[r] = gross[r] / time;
            correction[r] = gross[r] > 0 ? background[r] / gross[r] : 0.;
            spread[r] = fabs(pre - post) * time;
        }
        const double x = quantile(net, n, .5);
        const double y = quantile(gross, n, .5);
        const double lo = quantile(net, n, .1);
        const double high = quantile(net, n, .9);
        const double drift = quantile(correction, n, .5);
        const double error = quantile(spread, n, .5);
        const bool uncertain = lo <= 0. || drift > .5 || (high - lo) > x || error > .5 * x;
        fprintf(out, "%s\t%s\t%s\t%d\t%.6f\t%.6f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.6f\t%.3f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%s\n",
                mode[m], suite[p], direction[i], n, quantile(elapsed, n, .5), quantile(ratio, n, .5), y, quantile(background, n, .5),
                lo, x, high, drift, error, quantile(gross_rate, n, .5), quantile(flow, n, .5),
                y / row->source, y / row->w[Pp], x / row->source, x / row->w[Lex], x / row->w[Pp],
                x / one->source, x / one->w[Pp], uncertain ? "unstable" : "estimate");
    }
}

static void aggregate(FILE* out, FILE* sanity, int m)
{
    FILE* f = file_at("r", "data/umc.%s", mode[m]);
    int n = 0;
    int p = -1;
    int round = 0;
    int slot = 0;
    int sections = 0;
    Count sample[Reps][3];
    char line[8192];
    char* v[30];
    while ((n = fields(f, line, v, 30)))
    {
        if (!strcmp(v[0], "traffic"))
        {
            insist(n == 13, "UMC sample");
            const int r = (int)number(v[3]);
            const int k = (int)number(v[4]);
            Count row = decode(v);
            if (!strcmp(v[1], "calibration"))
            {
                const double factor = row.b[k] / 134217728.;
                fprintf(sanity, "%d\t%s\t%.5f\t%.0f\t%.0f\t%.4f\t%.4f\n", r, direction[k], row.ns / 1e6,
                        row.b[0], row.b[1], factor, row.b[k] / row.ns);
                continue;
            }
            const int here = project(v[2]);
            if (here != p)
            {
                if (p >= 0)
                {
                    insist(slot == 0 && round >= 5, "incomplete UMC project");
                    report_one(out, m, p, sample, round);
                }
                insist(here > p, "UMC order");
                ++sections;
                p = here;
                round = 0;
            }
            insist(r == round && k == slot && !strcmp(v[1], mode[m]) && round < Reps, "UMC order");
            sample[r][k] = row;
            ++slot;
            if (slot == 3)
            {
                slot = 0;
                ++round;
            }
        }
        else if (!strcmp(v[0], "files"))
        {
            const int index = project(v[2]);
            insist(number(v[6]) == rows[m][index].w[Bytes] && (index == 7 || !strcmp(v[7], rows[m][index].sha)), "UMC output");
        }
    }
    fclose(f);
    insist(slot == 0 && round >= 5 && sections == (m == Native ? 8 : 3), "incomplete UMC run");
    report_one(out, m, p, sample, round);
}

int main(void)
{
    FILE* out = file_at("w", "tables/dram.tsv");
    FILE* cal = file_at("w", "tables/sanity.tsv");
    fprintf(out, "mode\tproject\tdirection\tn\tms\tratio_wall\tgross_B\tbackground_B\tnet_p10_B\tnet_B\tnet_p90_B\tbackground_share\tbracket_gap_B\tgross_GBs\tnet_GBs\tgross_B_B\tgross_B_pp\tnet_B_B\tnet_B_lex\tnet_B_pp\tnet_B_fixed\tnet_B_fixed_pp\tstatus\n");
    fprintf(cal, "round\tdirection\tms\tread_B\twrite_B\tobserved_over_128_MiB\tGBs\n");
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
    }
    for (int m = 0; m < Modes; ++m)
    {
        aggregate(out, cal, m);
    }
    insist(!fclose(out) && !fclose(cal), "UMC tables");
    return 0;
}
