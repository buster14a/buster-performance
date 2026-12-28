// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Every job in every primary 25% window where FCFS cell retirement loses
// a qualified result. Job numbers are local to a single scenario and seed.
#include "workloads.h"
#include "ordered.h"

static Work w;
static Result keep;
static Result cell;
static Result ordered;
static Sequence first;
static Sequence second;
static Sequence third;

static const char* status(const Job* j, const State* s)
{
    const char* word = "open";
    if (wanted(j, s, w.horizon))
    {
        word = j->key.profile->outcome ? "over" : "pass";
    }
    else if (s->close <= w.horizon && s->retired)
    {
        word = "retired";
    }
    else if (s->receipt && s->receipt <= w.horizon)
    {
        word = "obsolete";
    }
    return word;
}

static void describe(int i, const Result* r, const Sequence* seq)
{
    const State* s = &r->state[i];
    Tick first_start = -1;
    Tick busy = 0;
    int turns = 0;
    for (int k = 0; k < seq->n; k++)
    {
        const Grant g = seq->grants[k];
        if (g.job == i)
        {
            if (first_start < 0)
            {
                first_start = g.start;
            }
            if (g.start < w.horizon)
            {
                turns++;
                busy += smaller(w.horizon, g.end) - g.start;
            }
        }
    }
    printf("\t%s\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%.6f", status(&w.jobs[i], s),
           first_start < 0 ? -1 : seconds(s->admit), first_start < 0 ? -1 : seconds(first_start),
           s->receipt ? seconds(s->receipt) : -1, seconds(s->close), turns, seconds(busy));
}

int main(int argc, char** argv)
{
    BUSTER_CHECK(argc == 2);
    load_profiles();
    load_background(argv[1]);
    printf("scenario\tseed\tkeep_pass\tcell_pass\tordered_pass\tjob\tmanifest\tlane\tarrival_s\tmark_s");
    const char* const arm[] = { "keep", "cell", "ordered" };
    for (int k = 0; k < 3; k++)
    {
        const char* a = arm[k];
        printf("\t%s\t%s_admit_s\t%s_first_s\t%s_receipt_s\t%s_close_s\t%s_turns\t%s_busy_s", a, a, a, a, a, a, a);
    }
    puts("");
    int losses = 0;
    for (int m = 0; m < BUSTER_SCENARIOS; m++)
    {
        for (int seed = 1; seed <= BUSTER_SEEDS; seed++)
        {
            generate(&w, m, 25, seed, BUSTER_PERIOD, 580 * BUSTER_MS);
            schedule(&w, (Policy){ .retire = Keep }, &keep, &first);
            schedule(&w, (Policy){ .retire = CellBoundary }, &cell, &second);
            if (keep.qualified <= cell.qualified)
            {
                continue;
            }
            losses++;
            compact(&w, &first, &keep, (Policy){ .retire = CellBoundary, .order = Ordered }, &ordered, &third);
            for (int i = 0; i < w.count; i++)
            {
                const Job* j = &w.jobs[i];
                printf("%s\t%d\t%d\t%d\t%d\t%d\t%s\t%d\t%.6f\t%.6f",
                       scenarios[m].name, seed, keep.qualified, cell.qualified, ordered.qualified, i + 1,
                       j->key.profile->id, j->key.profile->lane, seconds(j->arrival), j->mark == BUSTER_NEVER ? -1 : seconds(j->mark));
                describe(i, &keep, &first);
                describe(i, &cell, &second);
                describe(i, &ordered, &third);
                puts("");
            }
        }
    }
    BUSTER_CHECK(losses == 6 && !fflush(stdout));
    return 0;
}
