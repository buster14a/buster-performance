// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Retrospective only. The reference calendar includes the drain. It is an
// input to these comparisons and cannot be known on a live queue.
#pragma once
#include "model.h"

#define BUSTER_OTHER BUSTER_CLASSES

typedef struct Calendar Calendar;
struct Calendar
{
    const Sequence* seq;
    int head[BUSTER_CLASSES + 1];
    int next[BUSTER_CAP + BUSTER_OUTSIDE];
};

static int stream(const Work* w, const Sequence* seq, int k)
{
    const int i = seq->grants[k].job;
    return i < 0 ? BUSTER_OTHER : w->jobs[i].key.profile->lane;
}

// Keep same-class order. Each canceled turn costs zero once the retirement
// is effective. In the reserved variants the next admission cannot happen
// until the last such slot passes. Count all that time as admission delay.
static void release_class(const Work* w, Result* r, const Calendar* a, int* front, int c, Tick at)
{
    if (c < BUSTER_CLASSES && a->head[c] < a->seq->n)
    {
        const Grant g = a->seq->grants[a->head[c]];
        if (!g.previous_turns)
        {
            BUSTER_CHECK(front[c] < 0);
            r->state[g.job].next = -1;
            front[c] = admit(w, r, (Policy){ .retire = CellBoundary }, g.job, at);
        }
    }
}

static Tick event(const Work* w, const Result* r, int job)
{
    Tick at;
    if (job < 0)
    {
        at = w->outside[-1 - job].ready;
    }
    else
    {
        const State* s = &r->state[job];
        at = s->retired ? s->close : s->ready;
    }
    return at;
}

// Consider only the first ready request in each sweep class. A later
// appointment can go first if the entire conservative envelope fits
// before the earliest outstanding grant. Require explicit slack to cross
// an older ordinary request. No extra bypass when a nightly job is ready.
// No outcome, retirement time or realized duration is a scheduling key.
static int fill(const Work* w, const Result* r, const Calendar* a, int first, Policy policy, Tick now)
{
    const Order mode = policy.order;
    const Sequence* seq = a->seq;
    const Grant earliest = seq->grants[first];
    const Tick due = larger(now, event(w, r, earliest.job));
    const int external = a->head[BUSTER_OTHER];
    const Tick other = external == seq->n ? BUSTER_NEVER : event(w, r, seq->grants[external].job);
    Tick at = due;
    for (int c = 0; c < BUSTER_CLASSES; c++)
    {
        const int k = a->head[c];
        if (k < seq->n)
        {
            const State* s = &r->state[seq->grants[k].job];
            if (!s->retired)
            {
                at = smaller(at, larger(now, s->ready));
            }
        }
    }
    int best = first;
    const bool barrier = earliest.job < 0 ? mode != Guarded : r->state[earliest.job].retired;
    const bool retain = (barrier || mode == Fill) && at == due;
    if (!retain && (at < other || mode == Guarded) && at + 120 * BUSTER_S <= earliest.start)
    {
        bool flexible = policy.outside_guard > 0 && other <= at && earliest.start - at >= policy.outside_guard;
        if (flexible)
        {
            // External grants remain in arrival order. A nightly request
            // may already be waiting behind the first ordinary contender.
            const int next = -1 - seq->grants[external].job;
            BUSTER_CHECK(next >= 0 && next < w->others && mode == Guarded);
            for (int q = next; q < w->others && w->outside[q].ready <= at; q++)
            {
                if (w->outside[q].nightly)
                {
                    flexible = false;
                    break;
                }
            }
        }
        Tick cost = BUSTER_NEVER;
        for (int c = 0; c < BUSTER_CLASSES; c++)
        {
            const int k = a->head[c];
            if (k < seq->n)
            {
                const int i = seq->grants[k].job;
                const State* s = &r->state[i];
                if (!s->retired && s->ready <= at && (s->ready < other || flexible))
                {
                    const Tick wait = at - s->ready;
                    const bool aged = mode == Guarded && policy.age >= 0 && wait >= policy.age;
                    Tick estimate = mode == Fill ? 0 : ready_job(w, r, i, policy.weight).cost;
                    if (policy.prefer_pair)
                    {
                        // Only the fact of prior completion is available.
                        // Both drivers can benefit, regardless of verdict.
                        const int mate = w->jobs[i].pair ? w->jobs[i].pair - 1 : i + 1;
                        BUSTER_CHECK(mate < w->count && w->jobs[larger(i, mate)].pair == smaller(i, mate) + 1);
                        if (wanted(&w->jobs[mate], &r->state[mate], at))
                        {
                            estimate = 0;
                        }
                    }
                    if (aged)
                    {
                        estimate = -1 - wait;
                    }
                    if (estimate < cost || (estimate == cost && k < best))
                    {
                        cost = estimate;
                        best = k;
                    }
                }
            }
        }
    }
    return best;
}

static void compact(const Work* w, const Sequence* reference, const Result* before, Policy policy, Result* r, Sequence* seq)
{
    const Order mode = policy.order;
    BUSTER_CHECK(mode != Dynamic && reference->n == before->attempts + w->others);
    BUSTER_CHECK(policy.retire == CellBoundary && (mode < ShortFill || policy.weight > 0));
    Calendar a;
    a.seq = reference;
    for (int c = 0; c <= BUSTER_CLASSES; c++)
    {
        a.head[c] = reference->n;
    }
    for (int k = reference->n - 1; k >= 0; k--)
    {
        const int c = stream(w, reference, k);
        a.next[k] = a.head[c];
        a.head[c] = k;
    }
    int front[BUSTER_CLASSES];
    if (mode == Ordered)
    {
        begin(w, policy, r, front);
    }
    else
    {
        memset(r, 0, sizeof(*r));
        for (int c = 0; c < BUSTER_CLASSES; c++)
        {
            front[c] = -1;
            release_class(w, r, &a, front, c, 0);
        }
    }
    if (seq)
    {
        seq->n = 0;
    }
    int outside = 0;
    Tick now = 0;
    for (int n = 0; n < reference->n; n++)
    {
        int first = a.head[BUSTER_OTHER];
        int expired = reference->n;
        for (int c = 0; c < BUSTER_CLASSES; c++)
        {
            first = (int)smaller(first, a.head[c]);
            if (policy.release_early && a.head[c] < expired)
            {
                const int i = reference->grants[a.head[c]].job;
                const State* s = &r->state[i];
                if (s->retired && s->close <= now)
                {
                    // This appointment is empty already. Consume it before
                    // granting anything, retaining its exact class order.
                    expired = a.head[c];
                }
            }
        }
        BUSTER_CHECK(first < reference->n);
        int k = first;
        if (expired < reference->n)
        {
            k = expired;
        }
        else if (mode >= Fill)
        {
            k = fill(w, r, &a, first, policy, now);
        }
        const int c = stream(w, reference, k);
        const Grant old = reference->grants[k];
        const int i = old.job;
        BUSTER_CHECK(a.head[c] == k);
        a.head[c] = a.next[k];
        if (i >= 0 && r->state[i].retired)
        {
            // A mark during a pause or before admission can still be in the
            // future. Do not spend the released slot before it is effective.
            now = larger(now, r->state[i].close);
            BUSTER_CHECK((k == first || k == expired) && now <= old.start && w->jobs[i].mark <= old.request);
        }
        else
        {
            Grant g;
            if (i < 0)
            {
                BUSTER_CHECK(-1 - i == outside);
                g = serve_outside(w, outside++, now, r);
            }
            else
            {
                g = serve_sweep(w, policy, front, i, now, r);
            }
            BUSTER_CHECK(g.job == old.job && g.previous_turns == old.previous_turns);
            BUSTER_CHECK(g.request <= old.request && g.start <= old.start && g.end <= old.end);
            BUSTER_CHECK(g.start >= now && g.start >= g.request);
            if (k != first)
            {
                BUSTER_CHECK(i >= 0 && g.end - g.start <= 120 * BUSTER_S && g.end <= reference->grants[first].start);
                r->advances += g.start < w->horizon;
            }
            record(seq, g);
            now = g.end;
        }
        if (mode != Ordered)
        {
            release_class(w, r, &a, front, c, now);
        }
    }
    BUSTER_CHECK(outside == w->others);
    for (int c = 0; c < BUSTER_CLASSES; c++)
    {
        BUSTER_CHECK(front[c] < 0 && a.head[c] == reference->n);
    }
    r->last = now;
    score(w, r);
    for (int i = 0; i < w->count; i++)
    {
        const State* a0 = &before->state[i];
        const State* b = &r->state[i];
        BUSTER_CHECK(b->close <= a0->close && b->admit <= a0->admit);
        if (wanted(&w->jobs[i], a0, BUSTER_NEVER))
        {
            BUSTER_CHECK(b->receipt > 0 && b->receipt <= a0->receipt);
        }
    }
    BUSTER_CHECK(r->last <= before->last && r->nightly_wait <= before->nightly_wait);
    BUSTER_CHECK(r->qualified >= before->qualified && r->complete >= before->complete);
    BUSTER_CHECK(r->positive_full >= before->positive_full && r->pairs >= before->pairs);
}
