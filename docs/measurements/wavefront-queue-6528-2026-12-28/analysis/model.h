// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// One machine, one controller per driver/size. Time advances only at events.
// The scheduler sees Ready values, never future service, marks or outcomes.
#pragma once
#include "profiles.h"

typedef enum Retirement
{
    Keep,
    Admission,
    Entry,
    CellBoundary,
} Retirement;

typedef enum Order
{
    Dynamic,
    Ordered,
    Reserved,
    Fill,
    ShortFill,
    Guarded,
} Order;

typedef struct Policy Policy;
struct Policy
{
    const char* name;
    Retirement retire;
    int passes;
    Tick age;
    Order order;
    int weight;
    bool prefer_pair;
    bool release_early;
    Tick outside_guard; // Zero forbids crossing an older outside request.
};

typedef struct Key Key;
struct Key
{
    unsigned machine;
    unsigned boot;
    unsigned owner;
    unsigned generation;
    unsigned run;
    const Profile* profile;
};

typedef struct Job Job;
struct Job
{
    Key key;
    Tick arrival;
    Tick mark;
    Tick settle;
    int pair;
};

typedef struct Outside Outside;
struct Outside
{
    Tick ready;
    Tick service;
    bool nightly;
};

typedef struct Work Work;
struct Work
{
    Tick horizon;
    Job jobs[BUSTER_JOBS];
    Outside outside[BUSTER_OUTSIDE];
    int count;
    int others;
};

typedef struct State State;
struct State
{
    Tick admit;
    Tick ready;
    Tick receipt;
    Tick close;
    int next;
    int turns;
    int cells;
    int failures;
    int passed;
    bool stopped;
    bool retired;
};

typedef struct Ready Ready;
struct Ready
{
    Tick at;
    Tick cost;
    int job;
    int passed;
};

typedef struct Sample Sample;
struct Sample
{
    Tick v[BUSTER_CAP];
    int n;
    Tick pending;
    int queued;
};

typedef struct Result Result;
struct Result
{
    State state[BUSTER_JOBS];
    Sample wait;
    Sample admission;
    Sample other;
    Tick busy;
    Tick stale;
    Tick outside;
    Tick nightly_wait;
    Tick last;
    Tick peak;
    int nightly_served;
    int over120;
    int outside120;
    int oversize;
    int complete;
    int qualified;
    int positive_full;
    int full;
    int pairs;
    int current_pairs;
    int done_turns;
    int served;
    int attempts;
    int obsolete;
    int retired;
    int open;
    int in_flight;
    int passes;
    int max_passes;
    int advances;
    int drained;
    int drained_good;
    int drained_retired;
    int drained_failures;
    int by_lane[BUSTER_CLASSES];
};

static Job* add_job(Work* w, const Profile* p, Tick arrival, Tick settle)
{
    BUSTER_CHECK(w->count < BUSTER_JOBS && arrival >= 0 && arrival < w->horizon && settle >= 0);
    BUSTER_CHECK(!w->count || arrival >= w->jobs[w->count - 1].arrival);
    Job* j = &w->jobs[w->count++];
    *j = (Job){
        .key = {
            .machine = 1,
            .boot = 1,
            .owner = (unsigned)w->count,
            .generation = (unsigned)w->count,
            .run = (unsigned)w->count,
            .profile = p,
        },
        .arrival = arrival,
        .mark = BUSTER_NEVER,
        .settle = settle,
    };
    return j;
}

// Only the fixture submitter can supply a mark. A copied clock row alone
// cannot assert ownership. Do not equate profile reuse with job identity.
static bool mark_job(Job* j, Key k, Tick time)
{
    const Key a = j->key;
    const bool match = a.machine == k.machine && a.boot == k.boot && a.owner == k.owner && a.generation == k.generation && a.run == k.run && a.profile == k.profile;
    const bool valid = match && time >= j->arrival && time < BUSTER_NEVER && j->mark == BUSTER_NEVER;
    if (valid)
    {
        j->mark = time;
    }
    return valid;
}

static void add_outside(Work* w, Tick ready, Tick service, bool nightly)
{
    BUSTER_CHECK(w->others < BUSTER_OUTSIDE && ready >= 0 && ready < w->horizon && service > 0);
    int i = w->others++;
    while (i && w->outside[i - 1].ready > ready)
    {
        w->outside[i] = w->outside[i - 1];
        i--;
    }
    w->outside[i] = (Outside){
        .ready = ready,
        .service = service,
        .nightly = nightly,
    };
}

static void observe(Sample* s, Tick ready, Tick start, Tick horizon)
{
    BUSTER_CHECK(ready <= start);
    if (start < horizon)
    {
        BUSTER_CHECK(s->n < BUSTER_CAP);
        s->v[s->n++] = start - ready;
    }
    else if (ready < horizon)
    {
        s->queued++;
        s->pending = larger(s->pending, horizon - ready);
    }
}

// Releases before class admission never reserve that class. Walk the FIFO
// once. Computing a future earliest request cannot make it eligible earlier.
static int admit(const Work* w, Result* r, Policy policy, int i, Tick available)
{
    while (i >= 0)
    {
        const Job* j = &w->jobs[i];
        State* s = &r->state[i];
        s->admit = larger(available, j->arrival);
        s->ready = s->admit;
        if (policy.retire != Keep && j->mark <= s->admit)
        {
            s->retired = true;
            s->close = j->mark;
            if (j->mark > w->horizon)
            {
                observe(&r->admission, j->arrival, j->mark, w->horizon);
            }
            i = s->next;
        }
        else
        {
            observe(&r->admission, j->arrival, s->admit, w->horizon);
            break;
        }
    }
    return i;
}

// Estimate only from visible work, the first-pass cells left or one known
// pending repeat once the first grid is done. One cc unit is four seconds.
// Never look up the number, cost, result or index of a not-yet-run turn.
static Ready ready_job(const Work* w, const Result* r, int i, int weight)
{
    const Profile* p = w->jobs[i].key.profile;
    const State* s = &r->state[i];
    const int left = p->first_pass - s->cells;
    const Tick unit = (p->lane & 1 ? weight : 1) * 4 * BUSTER_S;
    return (Ready){
        .at = s->ready,
        .cost = (left > 0 ? left : 2) * unit,
        .job = i,
        .passed = s->passed,
    };
}

// Outside work wins ties and is never bypassed. Do not cross *any*
// request at its age or bypass cap. Only admitted, ready sweeps can pass.
static int choose(const Ready* line, int n, Tick now, Tick outside, Policy policy)
{
    int best = 0;
    for (int i = 1; i < n && line[i].at <= now && line[i].at < outside; i++)
    {
        if (line[i - 1].passed >= policy.passes || now - line[i - 1].at >= policy.age)
        {
            break;
        }
        if (line[i].cost < line[best].cost)
        {
            best = i;
        }
    }
    return best;
}

// Execute one grant. If already queued, pay settling even after retirement.
// Verification and started cells run to their boundaries. Receipt publication
// precedes the controller's return and can fall on a different side of a cut.
static Tick execute(const Job* j, State* s, Policy policy, Tick start, Result* r, Tick horizon)
{
    const Profile* p = j->key.profile;
    BUSTER_CHECK(s->turns < p->nturn && s->receipt == 0 && !s->retired && !s->stopped);
    const Turn h = p->turns[s->turns++];
    BUSTER_CHECK(h.first == s->cells && h.limit <= p->ncell && (h.failed || h.first < h.limit));
    const Tick entry = start + j->settle;
    Tick end = entry;
    const Tick boundary = policy.retire == CellBoundary ? j->mark : BUSTER_NEVER;
    s->retired = policy.retire >= Entry && j->mark <= entry;
    if (!s->retired)
    {
        end += h.verify;
        for (int i = h.first; i < h.limit && boundary > end; i++)
        {
            const Cell c = p->cells[i];
            BUSTER_CHECK(entry + c.begin >= end && c.end > c.begin && c.end <= h.held);
            end = entry + c.begin;
            if (boundary <= end)
            {
                break;
            }
            end = entry + c.end;
            s->cells++;
            r->oversize += end <= horizon && c.end - c.begin > 100 * BUSTER_S;
        }
        // A withdrawal cannot erase a completed cell. Retain the final
        // publication even at an exact tie. Only wanted() can grant credit.
        if (s->cells == p->ncell && !h.failed)
        {
            BUSTER_CHECK(s->turns == p->nturn);
            s->receipt = end;
        }
        const bool finished = s->cells == h.limit;
        if (finished)
        {
            // Once the last recorded unit starts, cleanup and any terminal
            // failure are inseparable. Retirement cannot hide a third failure.
            BUSTER_CHECK(end <= entry + h.held);
            end = entry + h.held;
            s->failures = h.failed ? s->failures + 1 : 0;
            s->stopped = s->failures == 3;
        }
        else
        {
            BUSTER_CHECK(boundary <= end);
            // Even a truncated successful turn owes its measured release
            // tail. No invented cost for a failed cell that never started.
            if (!h.failed)
            {
                end += h.held - p->cells[h.limit - 1].end;
                BUSTER_CHECK(end <= entry + h.held);
            }
        }
        s->retired = !s->receipt && !s->stopped && boundary <= end;
    }
    BUSTER_CHECK(end > start || (s->retired && !j->settle));
    if (!s->retired && !s->stopped && !s->receipt)
    {
        s->ready = end + (h.failed ? 30 : 1) * BUSTER_S;
        if (policy.retire >= Entry && j->mark <= s->ready)
        {
            // Do not shorten a configured pause. Recheck before resubmission.
            s->retired = true;
            s->close = j->mark <= end ? end : s->ready;
        }
    }
    if (!s->close && (s->retired || s->receipt || s->stopped))
    {
        s->close = end;
    }
    const Tick cut = smaller(end, horizon);
    if (start < horizon)
    {
        r->busy += cut - start;
        if (!s->receipt || j->mark <= s->receipt)
        {
            r->stale += larger(0, cut - larger(start, j->mark));
        }
        r->served++;
        r->in_flight += end > horizon;
        if (end <= horizon)
        {
            r->peak = larger(r->peak, end - start);
            r->over120 += end - start > 120 * BUSTER_S;
        }
    }
    return end;
}

static bool wanted(const Job* j, const State* s, Tick horizon)
{
    return s->receipt && s->receipt <= horizon && s->receipt < j->mark;
}

static void score(const Work* w, Result* r)
{
    for (int i = 0; i < w->count; i++)
    {
        const Job* j = &w->jobs[i];
        const State* s = &r->state[i];
        const Profile* p = j->key.profile;
        BUSTER_CHECK((!!s->receipt + s->retired + s->stopped) == 1);
        BUSTER_CHECK(!s->receipt || (s->cells == p->ncell && s->turns == p->nturn));
        r->last = larger(r->last, s->close);
        r->drained_retired += s->retired;
        r->drained_failures += s->stopped;
        r->drained += wanted(j, s, BUSTER_NEVER);
        r->drained_good += wanted(j, s, BUSTER_NEVER) && !p->outcome;
        if (wanted(j, s, w->horizon))
        {
            const bool pass = p->outcome == 0;
            r->done_turns += s->turns;
            r->complete++;
            r->qualified += pass;
            r->positive_full += pass && p->lane < 2;
            r->full += p->lane < 2;
            r->by_lane[p->lane] += pass;
            if (j->pair && p->lane == BUSTER_OPT_FULL && pass)
            {
                const int cc = j->pair - 1;
                BUSTER_CHECK(cc < i && w->jobs[cc].key.profile->lane == BUSTER_CC_FULL);
                const Job* other = &w->jobs[cc];
                BUSTER_CHECK(other->key.owner == j->key.owner && other->key.generation == j->key.generation);
                const bool pair = !other->key.profile->outcome && wanted(other, &r->state[cc], w->horizon);
                r->pairs += pair;
                r->current_pairs += pair && j->mark > w->horizon && other->mark > w->horizon;
            }
        }
        else if (s->receipt && s->receipt <= w->horizon)
        {
            r->obsolete++;
        }
        else if (s->retired && s->close <= w->horizon)
        {
            r->retired++;
        }
        else
        {
            r->open++;
        }
    }
    BUSTER_CHECK(r->complete + r->obsolete + r->retired + r->open == w->count);
    BUSTER_CHECK(r->busy + r->outside <= w->horizon && r->stale <= r->busy && r->in_flight <= 1);
}

typedef struct Grant Grant;
struct Grant
{
    int job; // Zero based, or -1 minus the outside index.
    int previous_turns;
    Tick request;
    Tick start;
    Tick end;
};

typedef struct Sequence Sequence;
struct Sequence
{
    Grant grants[BUSTER_CAP + BUSTER_OUTSIDE];
    int n;
};

static void begin(const Work* w, Policy policy, Result* r, int* front)
{
    memset(r, 0, sizeof(*r));
    for (int i = 0; i < BUSTER_CLASSES; i++)
    {
        front[i] = -1;
    }
    for (int i = w->count - 1; i >= 0; i--)
    {
        const int lane = w->jobs[i].key.profile->lane;
        r->state[i].next = front[lane];
        front[lane] = i;
    }
    for (int c = 0; c < BUSTER_CLASSES; c++)
    {
        front[c] = admit(w, r, policy, front[c], 0);
    }
}

static Grant serve_outside(const Work* w, int i, Tick now, Result* r)
{
    const Outside o = w->outside[i];
    const Tick start = larger(now, o.ready);
    observe(&r->other, o.ready, start, w->horizon);
    if (start < w->horizon)
    {
        r->outside += smaller(o.service, w->horizon - start);
        r->outside120 += start + o.service <= w->horizon && o.service > 120 * BUSTER_S;
    }
    if (o.nightly)
    {
        r->nightly_wait = larger(r->nightly_wait, start - o.ready);
        r->nightly_served += start + o.service <= w->horizon;
    }
    return (Grant){
        .job = -1 - i,
        .request = o.ready,
        .start = start,
        .end = start + o.service,
    };
}

static Grant serve_sweep(const Work* w, Policy policy, int* front, int i, Tick now, Result* r)
{
    const Job* j = &w->jobs[i];
    State* s = &r->state[i];
    const int lane = j->key.profile->lane;
    BUSTER_CHECK(front[lane] == i);
    Grant g = {
        .job = i,
        .previous_turns = s->turns,
        .request = s->ready,
        .start = larger(s->ready, now),
    };
    observe(&r->wait, s->ready, g.start, w->horizon);
    s->passed = 0;
    g.end = execute(j, s, policy, g.start, r, w->horizon);
    r->attempts++;
    BUSTER_CHECK(r->attempts <= BUSTER_CAP);
    if (s->stopped || s->retired || s->receipt)
    {
        front[lane] = admit(w, r, policy, s->next, s->close);
    }
    return g;
}

static void record(Sequence* seq, Grant g)
{
    if (seq)
    {
        BUSTER_CHECK(seq->n < BUSTER_CAP + BUSTER_OUTSIDE);
        seq->grants[seq->n++] = g;
    }
}

static void schedule(const Work* w, Policy policy, Result* r, Sequence* seq)
{
    BUSTER_CHECK(policy.order == Dynamic);
    int front[BUSTER_CLASSES];
    begin(w, policy, r, front);
    if (seq)
    {
        seq->n = 0;
    }
    Tick now = 0;
    int outside = 0;
    for (;;)
    {
        Ready line[BUSTER_CLASSES];
        int n = 0;
        for (int c = 0; c < BUSTER_CLASSES; c++)
        {
            if (front[c] >= 0)
            {
                const Ready a = ready_job(w, r, front[c], 3);
                int k = n++;
                while (k && (a.at < line[k - 1].at || (a.at == line[k - 1].at && a.job < line[k - 1].job)))
                {
                    line[k] = line[k - 1];
                    k--;
                }
                line[k] = a;
            }
        }
        if (!n && outside == w->others)
        {
            break;
        }
        const Tick other = outside < w->others ? w->outside[outside].ready : BUSTER_NEVER;
        Grant g;
        if (!n || other <= line[0].at)
        {
            g = serve_outside(w, outside++, now, r);
        }
        else
        {
            now = larger(now, line[0].at);
            const int best = choose(line, n, now, other, policy);
            for (int k = 0; k < best; k++)
            {
                State* s = &r->state[line[k].job];
                s->passed++;
                BUSTER_CHECK(s->passed <= policy.passes && now - s->ready < policy.age);
                r->max_passes = (int)larger(s->passed, r->max_passes);
                r->passes += now < w->horizon;
            }
            g = serve_sweep(w, policy, front, line[best].job, now, r);
        }
        record(seq, g);
        now = g.end;
    }
    r->last = now;
    score(w, r);
}

static inline void run(const Work* w, Policy policy, Result* r)
{
    schedule(w, policy, r, NULL);
}
