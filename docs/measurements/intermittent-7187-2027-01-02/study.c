// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One-off, offline sensitivity study for buster#7187.
#define main archived_decide
#include "read.inc"
#undef main
#include <math.h>
#include "masks.h"

enum
{
    CASES = 5,
    BLOCKS = 200,
    CASE_MISS = VOTES,
    ANY_MISSED,
    TARGETS,
    GAIN = METHODS,
};

typedef struct Case Case;
struct Case
{
    Panel panel;
    Counts null;
    Counts shifts[STEPS][PATTERNS];
    bool strict_loss;
    bool above;
};

typedef struct Screen Screen;
struct Screen
{
    Case cases[CASES];
    bool invalid;
};

static Group batch[BUSTER_GROUPS];
static Screen archive[BLOCKS];
static const char* const sample[] = { "valid", "all" };
static const char* const method[] = { "median", "mean", "scan", "scan_gain" };
static const char* const pattern[] = { "clustered", "scattered", "even" };
static const char* const target[] = { "t4p", "t4s", "t5p", "t5s", "t6p", "case", "any_pair" };

#include "reader.h"

// For any fixed method, controls impose ordered scalar cutoffs on the
// candidate statistic (median, sum, or max of two adjusted sums). The
// non-flagging mask sets are nested, so their intersection and union have
// the minimum and maximum sizes. Never multiply marginal probabilities.
static int missed(const Counts* t, int m, int which)
{
    int count = 0;
    if (which < VOTES)
    {
        count = t->miss[m][which];
    }
    else
    {
        count = t->miss[m][0];
        for (int a = 1; a < VOTES; a += 1)
        {
            int v = t->miss[m][a];
            if ((which == CASE_MISS && v < count) || (which == ANY_MISSED && v > count))
            {
                count = v;
            }
        }
    }
    return count;
}

static double limit(double p, double endpoint, int n)
{
    double inside = p;
    double outside = endpoint;
    for (int j = 0; j < 65; j += 1)
    {
        double q = (inside + outside) / 2;
        if (q == inside || q == outside)
        {
            break;
        }
        double d = p > 0 ? p * log(p / q) : 0;
        if (p < 1)
        {
            d += (1 - p) * log((1 - p) / (1 - q));
        }
        if (n * d <= log(40.0))
        {
            inside = q;
        }
        else
        {
            outside = q;
        }
    }
    return outside;
}

static void interval(FILE* f, int n, int masks, long long events, bool binary)
{
    check(n > 0 && masks > 0 && events >= 0 && events <= (long long)n * masks, "denominator");
    double p = (double)events / ((double)n * masks);
    double low;
    double high;
    if (binary)
    {
        check(events % masks == 0, "binary event");
        double z = 1.959963984540054;
        double center = (n * p + z * z / 2) / (n + z * z);
        double radius = z * sqrt(n * p * (1 - p) + z * z / 4) / (n + z * z);
        low = p > 0 ? center - radius : 0;
        high = p < 1 ? center + radius : 1;
    }
    else
    {
        low = limit(p, 0, n);
        high = limit(p, 1, n);
    }
    fprintf(f, "\t%d\t%d\t%lld\t%.8f\t%.8f\t%.8f\t%s\n",
            n, masks, events, p, low, high, binary ? "Wilson" : "Chernoff");
}

static void label(FILE* f, int group, int i)
{
    if (i == CASES)
    {
        fprintf(f, "%s\tall\tall", sample[group]);
    }
    else
    {
        fprintf(f, "%s\t%d\t%d", sample[group], batch[i].level, batch[i].pad);
    }
}

static const char rate_header[] = "screens\tmasks_per_screen\tevents\trate\tlow95\thigh95\tinterval";

static FILE* rates(const char* path, const char* cols)
{
    FILE* f = fopen(path, "wx");
    check(f && fprintf(f, "sample\tlevel\tpad\t%s\t%s\n", cols, rate_header) > 0, path);
    return f;
}

static void baseline(void)
{
    FILE* alarms = rates("tables/false.tsv", "method\ttarget");
    FILE* guards = rates("tables/guard.tsv", "event");
    for (int g = 0; g < 2; g += 1)
    {
        for (int i = 0; i <= CASES; i += 1)
        {
            int n = 0;
            int counts[METHODS + 1][VOTES + 1] = { 0 };
            int strict = 0;
            int ceiling = 0;
            for (int id = 0; id < BLOCKS; id += 1)
            {
                Screen* s = &archive[id];
                if (!g && s->invalid)
                {
                    continue;
                }
                n += 1;
                bool flags[METHODS][VOTES + 1] = { 0 };
                bool lost = false;
                bool above = false;
                for (int j = 0; j < CASES; j += 1)
                {
                    if (i != CASES && i != j)
                    {
                        continue;
                    }
                    const Case* c = &s->cases[j];
                    lost |= c->strict_loss;
                    above |= c->above;
                    for (int m = 0; m < METHODS; m += 1)
                    {
                        for (int a = 0; a <= VOTES; a += 1)
                        {
                            flags[m][a] |= !missed(&c->null, m, a);
                        }
                    }
                }
                strict += lost;
                ceiling += above;
                for (int a = 0; a <= VOTES; a += 1)
                {
                    for (int m = 0; m < METHODS; m += 1)
                    {
                        counts[m][a] += flags[m][a];
                    }
                    check(!flags[MEAN][a] || flags[SCAN][a], "scan contains mean");
                    counts[GAIN][a] += flags[SCAN][a] && !flags[MEAN][a];
                }
            }
            if (i == CASES || batch[i].level == 2)
            {
                label(guards, g, i);
                fprintf(guards, "\tstrict_loss");
                interval(guards, n, 1, strict, true);
                label(guards, g, i);
                fprintf(guards, "\tabove_138");
                interval(guards, n, 1, ceiling, true);
            }
            for (int m = 0; m <= GAIN; m += 1)
            {
                for (int a = 0; a <= VOTES; a += 1)
                {
                    label(alarms, g, i);
                    const char* name = i == CASES && a == VOTES ? "screen" : target[a];
                    fprintf(alarms, "\t%s\t%s", method[m], name);
                    interval(alarms, n, 1, counts[m][a], true);
                }
            }
        }
    }
    finish(alarms);
    finish(guards);
}

static void report_shifts(FILE* f, int g, int i, int j, int h, bool conditional)
{
    for (int m = 0; m <= GAIN; m += 1)
    {
        if (conditional && m == GAIN)
        {
            continue;
        }
        for (int a = 0; a < TARGETS; a += 1)
        {
            int n = 0;
            int masks = archive[0].cases[i].shifts[j][h].masks;
            long long events = 0;
            for (int id = 0; id < BLOCKS; id += 1)
            {
                const Case* c = &archive[id].cases[i];
                int dest = a == ANY_MISSED ? CASE_MISS : a;
                if ((!g && archive[id].invalid) || (conditional && !missed(&c->null, m, dest)))
                {
                    continue;
                }
                n += 1;
                const Counts* t = &c->shifts[j][h];
                check(t->masks == masks, "common denominator");
                int saved = missed(t, MEAN, a) - missed(t, SCAN, a);
                check(saved >= 0, "nested comparisons");
                events += m == GAIN ? saved : missed(t, m, a);
            }
            label(f, g, i);
            fprintf(f, "\t%d\t%s\t%s\t%s", (j + 1) * WIDTH, pattern[h], method[m], target[a]);
            interval(f, n, masks, events, masks == 1 || m == MEAN);
        }
    }
}

static void summarize_rates(void)
{
    const char* cols = "k\tpattern\tmethod\ttarget";
    FILE* misses = rates("tables/miss.tsv", cols);
    FILE* conditional = rates("tables/given-pass.tsv", cols);
    for (int g = 0; g < 2; g += 1)
    {
        for (int i = 0; i < CASES; i += 1)
        {
            for (int j = 0; j < STEPS; j += 1)
            {
                for (int h = 0; h < PATTERNS; h += 1)
                {
                    report_shifts(misses, g, i, j, h, false);
                    report_shifts(conditional, g, i, j, h, true);
                }
            }
        }
    }
    finish(misses);
    finish(conditional);
}

static void ledger(void)
{
    FILE* f = output("tables/null.tsv", "block\tinvalid\tlevel\tpad\tmethod\tt4p\tt4s\tt5p\tt5s\tt6p\tcase");
    FILE* by_k[STEPS];
    for (int j = 0; j < STEPS; j += 1)
    {
        char file[64];
        int n = snprintf(file, sizeof(file), "tables/k%02d.tsv", (j + 1) * WIDTH);
        format_path(file, sizeof(file), n);
        by_k[j] = output(file, "block\tinvalid\tlevel\tpad\tpattern\tmethod\tmasks\tt4p\tt4s\tt5p\tt5s\tt6p\tcase\tany_pair");
    }
    for (int id = 0; id < BLOCKS; id += 1)
    {
        for (int i = 0; i < CASES; i += 1)
        {
            Case* c = &archive[id].cases[i];
            placements(&c->panel, c->shifts);
            for (int m = 0; m < METHODS; m += 1)
            {
                fprintf(f, "A%03d\t%d\t%d\t%d\t%s", id, archive[id].invalid, batch[i].level, batch[i].pad, method[m]);
                for (int a = 0; a <= VOTES; a += 1)
                {
                    fprintf(f, "\t%d", !missed(&c->null, m, a));
                }
                fputc('\n', f);
                for (int j = 0; j < STEPS; j += 1)
                {
                    for (int h = 0; h < PATTERNS; h += 1)
                    {
                        const Counts* t = &c->shifts[j][h];
                        fprintf(by_k[j], "A%03d\t%d\t%d\t%d\t%s\t%s\t%d", id, archive[id].invalid,
                                batch[i].level, batch[i].pad, pattern[h], method[m], t->masks);
                        for (int a = 0; a < TARGETS; a += 1)
                        {
                            int value = missed(t, m, a);
                            check(value >= 0 && value <= t->masks, "outcome bounds");
                            check(!value || missed(&c->null, m, a), "flags must persist");
                            if (m == MEAN)
                            {
                                int fixed = missed(&c->shifts[j][CLUSTER], MEAN, a);
                                check(fixed == (value > 0) * (N - (j + 1) * WIDTH + 1)
                                      && (value == 0 || value == t->masks), "mean depends on placement");
                            }
                            fprintf(by_k[j], "\t%d", value);
                        }
                        fputc('\n', by_k[j]);
                    }
                }
            }
        }
    }
    finish(f);
    for (int j = 0; j < STEPS; j += 1)
    {
        finish(by_k[j]);
    }
}

int main(void)
{
    test_boundary();
    check_cutoffs();
    combinations();
    read_screens();
    baseline();
    ledger();
    summarize_rates();
    puts("Verified 200 screens, 28000 copies, 196000 launches. Scored 25 votes per screen.");
    return 0;
}
