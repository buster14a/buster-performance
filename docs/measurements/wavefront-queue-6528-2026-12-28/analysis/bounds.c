// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run the frozen comparison first, then bound each separate window.
#include "workloads.h"
#include "ordered.h"
#include "ceiling.h"

#define BUSTER_CHECK_SEEDS 1024

static Work w;
static Result base;
static Result replay;
static Sequence reference;

typedef struct Totals Totals;
struct Totals
{
    int keep;
    int aged;
    int bound;
    int exact;
    int trials;
    int delta[BUSTER_CHECK_SEEDS];
};

static void add(Totals* s, int index, int upper)
{
    s->keep += base.qualified;
    s->aged += replay.qualified;
    s->bound += upper;
    s->exact += replay.qualified == upper;
    s->trials++;
    s->delta[index] += replay.qualified - base.qualified;
}

static int order(const void* a, const void* b)
{
    return *(const int*)a - *(const int*)b;
}

static void show(Totals* s, const char* name, int pct, int first, int seeds)
{
    const double hours = 1.7 * s->trials;
    const double width = hours / seeds;
    const double mean = (s->aged - s->keep) / hours;
    double variance = 0;
    for (int k = 0; k < seeds; k++)
    {
        const double difference = s->delta[k] / width - mean;
        variance += difference * difference;
    }
    const double se = sqrt(variance / (seeds - 1) / seeds);
    qsort(s->delta, seeds, sizeof(int), order);
    printf("%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n",
           name, pct, first, first + seeds - 1, s->trials, s->keep, s->aged, s->bound, s->exact,
           s->keep / hours, s->aged / hours, s->bound / hours, mean, se,
           s->delta[(5 * seeds - 1) / 100] / width, s->delta[(50 * seeds - 1) / 100] / width,
           s->delta[(95 * seeds - 1) / 100] / width);
}

static void series(int pct, int first, int seeds)
{
    const Policy frozen = {
        .retire = CellBoundary,
        .order = Guarded,
        .weight = 4,
        .age = 600 * BUSTER_S,
    };
    Totals all = { 0 };
    for (int m = 0; m < BUSTER_SCENARIOS; m++)
    {
        Totals s = { 0 };
        for (int k = 0; k < seeds; k++)
        {
            generate(&w, m, pct, first + k, BUSTER_PERIOD, 580 * BUSTER_MS);
            schedule(&w, (Policy){ .retire = Keep }, &base, &reference);
            compact(&w, &reference, &base, frozen, &replay, NULL);
            const int upper = ceiling(&w, &base, &reference);
            BUSTER_CHECK(replay.qualified <= upper && upper <= w.count);
            add(&s, k, upper);
            add(&all, k, upper);
        }
        show(&s, scenarios[m].name, pct, first, seeds);
    }
    show(&all, "all", pct, first, seeds);
}

int main(int argc, char** argv)
{
    BUSTER_CHECK(argc == 2);
    load_profiles();
    load_background(argv[1]);
    puts("scenario\tmark_pct\tseed_first\tseed_last\ttrials\tkeep\taged\tbound\tequal_bound\tkeep_h\taged_h\tbound_h\tdelta_h\tseed_se\tseed_p05\tseed_p50\tseed_p95");
    const int rates[] = { 0, 10, 25, 50 };
    for (int i = 0; i < 4; i++)
    {
        series(rates[i], 1, BUSTER_SEEDS);
        series(rates[i], BUSTER_SEEDS + 1, BUSTER_CHECK_SEEDS);
    }
    BUSTER_CHECK(!fflush(stdout));
    return 0;
}
