// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Independent finite check for test.c. Enumerate every interleaving of four
// one-turn jobs (one two-job admission class) and one outside reservation.
// A chosen job starts as soon as its class, arrival and machine permit.
// Do not use the queue engine's admission, execution or score functions here.
#pragma once

typedef struct Tiny Tiny;
struct Tiny
{
    Tick latest[5];
    int best;
    int legal;
};

static void consider(Tiny* check, unsigned done, Tick now, Tick first_close, int passes)
{
    if (done == 31)
    {
        check->legal++;
        if (passes > check->best)
        {
            check->best = passes;
        }
    }
    for (int i = 0; i < 5; i++)
    {
        if ((done & (1u << i)) || (i == 3 && !(done & 1)))
        {
            continue;
        }
        const unsigned more = done | (1u << i);
        const Tick latest = check->latest[i];
        if (i == 4)
        {
            const Tick grant = larger(now, w.outside[0].ready);
            if (grant <= latest)
            {
                consider(check, more, grant + 17 * BUSTER_S, first_close, passes);
            }
            continue;
        }
        const Job* j = &w.jobs[i];
        const Tick admit_at = larger(j->arrival, i == 3 ? first_close : 0);
        const Tick grant = larger(now, admit_at);
        const Tick entry = grant + BUSTER_S;
        const Tick final = entry + 59 * BUSTER_S;
        const Tick mark = j->mark;
        Tick finish;
        if (mark <= admit_at)
        {
            finish = larger(now, mark);
        }
        else if (mark <= entry)
        {
            finish = entry;
        }
        else if (mark <= entry + 2 * BUSTER_S)
        {
            finish = entry + 3 * BUSTER_S;
        }
        else if (mark <= entry + 20 * BUSTER_S)
        {
            finish = entry + 21 * BUSTER_S;
        }
        else
        {
            finish = final + BUSTER_S;
        }
        if (grant <= latest)
        {
            const bool pass = i != 1 && final <= w.horizon && final < mark;
            consider(check, more, finish, i == 0 ? finish : first_close, passes + pass);
        }
    }
}

static void enumerate_queues(bool nightly)
{
    static Sequence original;
    static Result before;
    const Policy aged = {
        .retire = CellBoundary,
        .age = 600 * BUSTER_S,
        .order = Guarded,
        .weight = 4,
    };
    Profile tasks[4] = { 0 };
    for (int i = 0; i < 4; i++)
    {
        Profile* p = &tasks[i];
        p->first_pass = i == 1 ? 1 : 2;
        p->lane = i % 3;
        p->outcome = i == 1;
        trial_cell(p, 0, 2000, 20000);
        trial_cell(p, 1, 20000, 59000);
        trial_hold(p, 0, 2000, 60000, false);
    }
    const int offsets[] = { -1, 0, 1, 3, 21, 60, 83, 135 };
    int cases = 0;
    int legal = 0;
    int attained = 0;
    int early = 0;
    int flexible = 0;
    int tight = 0;
    Policy release = aged;
    release.release_early = true;
    Policy slack = aged;
    slack.outside_guard = 120 * BUSTER_S;
    for (int h = 0; h < 2; h++)
    {
        const int cutoff = nightly ? (h ? 205 : 145) : (h ? 145 : 75);
        reset(cutoff * BUSTER_S);
        for (int i = 0; i < 4; i++)
        {
            add_job(&w, &tasks[i], i * BUSTER_S, BUSTER_S);
        }
        add_outside(&w, (nightly ? 10 : 3) * BUSTER_S, 17 * BUSTER_S, nightly);
        for (unsigned marks = 0; marks < 4096; marks++)
        {
            for (int i = 0; i < 4; i++)
            {
                const int offset = offsets[(marks >> (3 * i)) & 7u];
                Job* j = &w.jobs[i];
                j->mark = offset < 0 ? BUSTER_NEVER : j->arrival + offset * BUSTER_S;
            }
            schedule(&w, keep, &before, &original);
            compact(&w, &original, &before, aged, &r, NULL);
            const int bound = ceiling(&w, &before, &original);
            Tiny t = { .best = -1 };
            BUSTER_CHECK(original.n == 5);
            for (int k = 0; k < 5; k++)
            {
                const Grant g = original.grants[k];
                t.latest[g.job < 0 ? 4 : g.job] = g.start;
            }
            consider(&t, 0, 0, 0, 0);
            BUSTER_CHECK(t.legal > 0 && r.qualified <= t.best && t.best <= bound);
            cases++;
            legal += t.legal;
            attained += r.qualified == t.best;
            compact(&w, &original, &before, release, &r, NULL);
            BUSTER_CHECK(r.qualified <= t.best);
            early += r.qualified == t.best;
            compact(&w, &original, &before, slack, &r, NULL);
            BUSTER_CHECK(r.qualified <= t.best);
            flexible += r.qualified == t.best;
            tight += t.best == bound;
        }
    }
    printf("%d tiny queues with %s request, %d legal orders, best count reached by aged %d, release %d, slack %d, %d tight upper bounds passed\n",
           cases, nightly ? "nightly" : "ordinary", legal, attained, early, flexible, tight);
}

static void exhaustive(void)
{
    enumerate_queues(true);
    enumerate_queues(false);
}
