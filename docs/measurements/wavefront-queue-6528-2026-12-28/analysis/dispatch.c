// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Dispatch audit for the protected outside rule. This deliberately leaves
// the offline appointment list available. It cannot grant real evidence.
#include "workloads.h"
#include "ordered.h"

static Work offered;
static Work altered;
static Result before;
static Result after;
static Sequence timetable;
static Sequence actual;
static Sequence other;

static void simulate(const Work* w, Sequence* grants)
{
    const Policy slack = {
        .retire = CellBoundary,
        .age = 600 * BUSTER_S,
        .order = Guarded,
        .weight = 4,
        .outside_guard = 120 * BUSTER_S,
    };
    schedule(w, (Policy){ .retire = Keep }, &before, &timetable);
    compact(w, &timetable, &before, slack, &after, grants);
}

static int prefix(Tick until)
{
    int k = 0;
    while (k < actual.n && actual.grants[k].start <= until)
    {
        BUSTER_CHECK(k < other.n);
        const Grant a = actual.grants[k];
        const Grant b = other.grants[k];
        BUSTER_CHECK(a.job == b.job && a.previous_turns == b.previous_turns);
        BUSTER_CHECK(a.request == b.request && a.start == b.start);
        BUSTER_CHECK(smaller(a.end, until + 1) == smaller(b.end, until + 1));
        k++;
    }
    BUSTER_CHECK(k == other.n || other.grants[k].start > until);
    return k;
}

static void flip(void)
{
    // Perturb synthetic labels only. Service and every turn stay fixed.
    for (int i = 0; i < nprofile; i++)
    {
        profiles[i].outcome = !profiles[i].outcome;
    }
}

int main(int argc, char** argv)
{
    BUSTER_CHECK(argc == 2);
    load_profiles();
    load_background(argv[1]);
    int queues = 0;
    int grants = 0;
    int cuts = 0;
    int starts = 0;
    for (int m = 0; m < BUSTER_SCENARIOS; m++)
    {
        for (int seed = 3201; seed <= 4224; seed++)
        {
            generate(&offered, m, 25, seed, BUSTER_PERIOD, 580 * BUSTER_MS);
            simulate(&offered, &actual);
            flip();
            simulate(&offered, &other);
            flip();
            grants += prefix(BUSTER_NEVER - 1);
            queues++;
            for (int i = 0; i < offered.count; i++)
            {
                const Tick mark = offered.jobs[i].mark;
                if (mark == BUSTER_NEVER)
                {
                    continue;
                }
                // Compare up to the tick preceding each owner decision.
                // Simultaneous markers form one decision time.
                bool seen = false;
                for (int j = 0; j < i; j++)
                {
                    seen |= offered.jobs[j].mark == mark;
                }
                if (!seen)
                {
                    altered = offered;
                    for (int j = 0; j < altered.count; j++)
                    {
                        if (altered.jobs[j].mark >= mark)
                        {
                            altered.jobs[j].mark = BUSTER_NEVER;
                        }
                    }
                    simulate(&altered, &other);
                    cuts++;
                    starts += prefix(mark - 1);
                }
            }
        }
    }
    printf("%d queues, %d grants identical with flipped synthetic outcome labels\n", queues, grants);
    printf("%d decision times, %d earlier grants identical with all decisions from that point removed\n", cuts, starts);
    BUSTER_CHECK(!fflush(stdout));
    return 0;
}
