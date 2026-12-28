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
static Sequence revised;
static FILE* tails;

typedef struct Witness Witness;
struct Witness
{
    int scenario;
    int seed;
    int lane;
    Grant old;
    Grant now;
    Tick mark;
    Tick arrival;
    Tick admit[2];
    Tick receipt[2];
    Tick value;
};

static void remember(Witness* top, int m, int seed, Grant old, Grant now, Tick value)
{
    if (!top->seed || value > top->value)
    {
        const int i = now.job;
        const Job* j = &w.jobs[i];
        *top = (Witness){
            .scenario = m,
            .seed = seed,
            .lane = j->key.profile->lane,
            .old = old,
            .now = now,
            .mark = j->mark,
            .arrival = j->arrival,
            .admit = { base.state[i].admit, replay.state[i].admit },
            .receipt = { base.state[i].receipt, replay.state[i].receipt },
            .value = value,
        };
    }
}

static void identify(Witness* top, int m, int seed, int* common, int* longer)
{
    int cursor[BUSTER_JOBS] = { 0 };
    for (int k = 0; k < revised.n; k++)
    {
        const Grant g = revised.grants[k];
        const int i = g.job;
        if (i < 0 || g.request >= w.horizon)
        {
            continue;
        }
        int pos = cursor[i];
        while (pos < reference.n && reference.grants[pos].job != i)
        {
            pos++;
        }
        BUSTER_CHECK(pos < reference.n);
        const Grant old = reference.grants[pos];
        cursor[i] = pos + 1;
        BUSTER_CHECK(old.previous_turns == g.previous_turns && g.start <= old.start);
        if (g.start >= w.horizon)
        {
            remember(&top[1], m, seed, old, g, w.horizon - g.request);
        }
        else
        {
            const Tick wait = g.start - g.request;
            remember(&top[0], m, seed, old, g, wait);
            if (old.start < w.horizon)
            {
                const Tick delta = wait - (old.start - old.request);
                (*common)++;
                *longer += delta > 0;
                remember(&top[2], m, seed, old, g, delta);
            }
        }
    }
}

static void report_witness(const Witness* t, const char* metric, int pct, int first, int common, int longer, const char* policy)
{
    BUSTER_CHECK(t->seed > 0);
    fprintf(tails, "%d\t%d\t%s\t%.6f\t%s\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%d\t%d", first, pct, metric, seconds(t->value),
            scenarios[t->scenario].name, t->seed, t->now.job + 1, t->lane, t->now.previous_turns + 1,
            seconds(t->arrival), t->mark == BUSTER_NEVER ? -1 : seconds(t->mark), common, longer);
    for (int b = 0; b < 2; b++)
    {
        const Grant g = b ? t->now : t->old;
        fprintf(tails, "\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f", seconds(t->admit[b]), seconds(g.request), seconds(g.start),
                seconds(g.end), t->receipt[b] ? seconds(t->receipt[b]) : -1);
    }
    fprintf(tails, "\t%s\n", policy);
}

typedef struct Totals Totals;
struct Totals
{
    int keep;
    int passed;
    int bound;
    int exact;
    int trials;
    int delta[BUSTER_CHECK_SEEDS];
};

static void add(Totals* s, int index, int upper)
{
    s->keep += base.qualified;
    s->passed += replay.qualified;
    s->bound += upper;
    s->exact += replay.qualified == upper;
    s->trials++;
    s->delta[index] += replay.qualified - base.qualified;
}

static int order(const void* a, const void* b)
{
    return *(const int*)a - *(const int*)b;
}

static void show(Totals* s, const char* name, int pct, int first, int seeds, const char* policy)
{
    const double hours = 1.7 * s->trials;
    const double width = hours / seeds;
    const double mean = (s->passed - s->keep) / hours;
    double variance = 0;
    for (int k = 0; k < seeds; k++)
    {
        const double difference = s->delta[k] / width - mean;
        variance += difference * difference;
    }
    const double se = sqrt(variance / (seeds - 1) / seeds);
    qsort(s->delta, (size_t)seeds, sizeof(int), order);
    printf("%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%s\n",
           name, pct, first, first + seeds - 1, s->trials, s->keep, s->passed, s->bound, s->exact,
           s->keep / hours, s->passed / hours, s->bound / hours, mean, se,
           s->delta[(5 * seeds - 1) / 100] / width, s->delta[(50 * seeds - 1) / 100] / width,
           s->delta[(95 * seeds - 1) / 100] / width, policy);
}

static void series(int pct, int first, int seeds, bool slack)
{
    const Policy frozen = {
        .name = slack ? "slack" : "aged",
        .outside_guard = slack ? 120 * BUSTER_S : 0,
        .retire = CellBoundary,
        .order = Guarded,
        .weight = 4,
        .age = 600 * BUSTER_S,
    };
    Totals all = { 0 };
    Witness top[3] = { 0 };
    int common = 0;
    int longer = 0;
    for (int m = 0; m < BUSTER_SCENARIOS; m++)
    {
        Totals s = { 0 };
        for (int k = 0; k < seeds; k++)
        {
            generate(&w, m, pct, first + k, BUSTER_PERIOD, 580 * BUSTER_MS);
            schedule(&w, (Policy){ .retire = Keep }, &base, &reference);
            compact(&w, &reference, &base, frozen, &replay, &revised);
            identify(top, m, first + k, &common, &longer);
            const int upper = ceiling(&w, &base, &reference);
            BUSTER_CHECK(replay.qualified <= upper && upper <= w.count);
            add(&s, k, upper);
            add(&all, k, upper);
        }
        show(&s, scenarios[m].name, pct, first, seeds, frozen.name);
    }
    show(&all, "all", pct, first, seeds, frozen.name);
    report_witness(&top[0], "served", pct, first, common, longer, frozen.name);
    report_witness(&top[1], "pending", pct, first, common, longer, frozen.name);
    report_witness(&top[2], "increase", pct, first, common, longer, frozen.name);
}

int main(int argc, char** argv)
{
    BUSTER_CHECK(argc == 3);
    load_profiles();
    load_background(argv[1]);
    tails = fopen(argv[2], "wx");
    BUSTER_CHECK(tails);
    fputs("seed_first\tmark_pct\tmetric\tvalue_s\tscenario\tseed\tjob\tlane\tturn\tarrival_s\tmark_s\tcommon\tlonger"
          "\tkeep_admit\tkeep_request\tkeep_grant\tkeep_release\tkeep_receipt"
          "\tcandidate_admit\tcandidate_request\tcandidate_grant\tcandidate_release\tcandidate_receipt\tpolicy\n", tails);
    puts("scenario\tmark_pct\tseed_first\tseed_last\ttrials\tkeep\tcandidate\tbound\tequal_bound\tkeep_h\tcandidate_h\tbound_h\tdelta_h\tseed_se\tseed_p05\tseed_p50\tseed_p95\tpolicy");
    const int rates[] = { 0, 10, 25, 50 };
    for (int i = 0; i < 4; i++)
    {
        series(rates[i], 1, BUSTER_SEEDS, false);
        series(rates[i], BUSTER_SEEDS + 1, BUSTER_CHECK_SEEDS, false);
        series(rates[i], 3201, BUSTER_CHECK_SEEDS, true);
    }
    BUSTER_CHECK(!ferror(tails) && !fclose(tails) && !fflush(stdout));
    return 0;
}
