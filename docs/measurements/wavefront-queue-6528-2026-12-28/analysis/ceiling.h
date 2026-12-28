// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Post hoc upper bound only. This file is never included by the scheduler.
// Applies to comparisons preserving *every* retained reference grant.
#pragma once
#include "model.h"

typedef struct Prices Prices;
struct Prices
{
    Tick cost[BUSTER_JOBS + 1];
    int n;
};

// Time that must already be occupied by t even in a better schedule.
// All grants start no later. A request submitted before a mark still
// settles. Moving its grant earlier can only increase the prefix owed.
static Tick remaining(const Work* w, const Sequence* original, Tick fixed, Tick t, Tick* paid)
{
    // FCFS is work conserving. Until the first effective mark, any
    // deviation would have to delay the earliest mandatory grant.
    // Subtract idle time in this immutable prefix once.
    const Tick prefix = smaller(fixed, t);
    Tick spare = t - prefix;
    for (int k = 0; k < original->n && original->grants[k].start < t; k++)
    {
        const Grant g = original->grants[k];
        Tick required = smaller(t, g.end) - g.start;
        if (g.start < prefix)
        {
            spare += smaller(prefix, g.end) - g.start;
        }
        if (g.job >= 0)
        {
            const Job* j = &w->jobs[g.job];
            if (j->mark <= g.request)
            {
                required = 0;
            }
            else if (j->mark < g.end)
            {
                required = smaller(required, larger(j->settle, j->mark - g.start));
            }
            if (paid)
            {
                paid[g.job] += required;
            }
        }
        spare -= required;
    }
    BUSTER_CHECK(spare >= 0);
    return spare;
}

// For k additional passes, bound the least additional work needed through
// any prefix of this class. Charge mandatory work once, even if a marked
// job is skipped. Ignore competition for any other time between classes.
static void class_prices(const Work* w, const Result* base, const Sequence* original,
                         const Tick* paid, Tick spare, Tick fixed, int lane, Prices* best)
{
    Prices prefix;
    prefix.n = 0;
    prefix.cost[0] = 0;
    best->n = 0;
    best->cost[0] = 0;
    Tick release = 0;
    for (int i = 0; i < w->count; i++)
    {
        const Job* j = &w->jobs[i];
        const Profile* p = j->key.profile;
        if (p->lane != lane)
        {
            continue;
        }
        Tick full = 0;
        for (int t = 0; t < p->nturn; t++)
        {
            BUSTER_CHECK(!p->turns[t].failed);
            full += p->turns[t].held + j->settle;
        }
        // A final published receipt at the cutoff counts even if the
        // wrapper has not exited. Omit the final tail for every prefix.
        const Tick tail = p->turns[p->nturn - 1].held - p->cells[p->ncell - 1].end;
        const Tick earliest = larger(release, j->arrival) + full + (p->nturn - 1) * BUSTER_S;
        const bool credited = wanted(j, &base->state[i], w->horizon);
        const bool optional = !credited && j->mark <= w->horizon;
        const Tick due = smaller(w->horizon, j->mark - 1);
        const bool gain = !credited && !p->outcome && earliest - tail <= due;
        const Tick limit = gain && due < w->horizon ? remaining(w, original, fixed, due, NULL) : spare;
        const Tick price = larger(0, full - tail - paid[i]);
        BUSTER_CHECK(tail >= 0 && paid[i] <= full && (!credited || !price));
        release = optional ? larger(release, smaller(earliest, j->mark)) : earliest;
        if (gain)
        {
            prefix.n++;
            prefix.cost[prefix.n] = BUSTER_NEVER;
            best->n++;
            best->cost[best->n] = BUSTER_NEVER;
        }
        for (int k = prefix.n; k >= 0; k--)
        {
            const Tick skip = optional ? prefix.cost[k] : BUSTER_NEVER;
            const Tick prior = k >= gain ? prefix.cost[k - gain] : BUSTER_NEVER;
            const Tick take = prior == BUSTER_NEVER ? BUSTER_NEVER : prior + price;
            prefix.cost[k] = smaller(skip, take <= limit ? take : BUSTER_NEVER);
            best->cost[k] = smaller(best->cost[k], prefix.cost[k]);
        }
    }
}

static int ceiling(const Work* w, const Result* base, const Sequence* original)
{
    Tick paid[BUSTER_JOBS] = { 0 };
    Tick fixed = w->horizon;
    for (int i = 0; i < w->count; i++)
    {
        if (w->jobs[i].mark <= base->state[i].receipt)
        {
            fixed = smaller(fixed, w->jobs[i].mark);
        }
    }
    const Tick spare = remaining(w, original, fixed, w->horizon, paid);
    Prices total;
    total.n = 0;
    total.cost[0] = 0;
    for (int c = 0; c < BUSTER_CLASSES; c++)
    {
        Prices best;
        class_prices(w, base, original, paid, spare, fixed, c, &best);
        // Min-plus convolution of the four independent optimistic prices.
        for (int k = total.n + best.n; k > 0; k--)
        {
            Tick minimum = BUSTER_NEVER;
            for (int i = (int)larger(0, k - total.n); i <= smaller(k, best.n); i++)
            {
                if (total.cost[k - i] != BUSTER_NEVER && best.cost[i] != BUSTER_NEVER)
                {
                    minimum = smaller(minimum, total.cost[k - i] + best.cost[i]);
                }
            }
            total.cost[k] = minimum;
        }
        total.n += best.n;
    }
    int extra = total.n;
    while (total.cost[extra] > spare)
    {
        extra--;
    }
    return base->qualified + extra;
}
