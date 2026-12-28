// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Boundary witnesses for this experiment. No calls to the timing wrapper.
#include "ordered.h"
#include "ceiling.h"

static Work w;
static Result r;
static const Policy keep = { .retire = Keep };
static const Policy safe = { .retire = CellBoundary };

static void reset(Tick horizon)
{
    memset(&w, 0, sizeof(w));
    w.horizon = horizon;
}

static void trial_cell(Profile* p, int index, int begin_ms, int end_ms)
{
    p->cells[p->ncell++] = (Cell){
        .index = index,
        .begin = begin_ms * BUSTER_MS,
        .end = end_ms * BUSTER_MS,
    };
}

static void trial_hold(Profile* p, int first, int verify_ms, int held_ms, bool failed)
{
    p->turns[p->nturn++] = (Turn){
        .first = first,
        .limit = p->ncell,
        .verify = verify_ms * BUSTER_MS,
        .held = held_ms * BUSTER_MS,
        .failed = failed,
    };
}

static Profile trial(void)
{
    Profile p = { .first_pass = 2 };
    trial_cell(&p, 0, 200, 3200);
    trial_cell(&p, 1, 3200, 7200);
    trial_hold(&p, 0, 200, 7200, false);
    trial_cell(&p, 3, 200, 5200);
    trial_hold(&p, 2, 200, 5200, false);
    return p;
}

#include "small.h"

static void boundaries(void)
{
    const Profile p = trial();
    Table t;
    FILE* file = open_table(&t, "inputs/retirement.tsv");
    BUSTER_CHECK(next_row(&t, file) && t.n == 6);
    while (next_row(&t, file))
    {
        BUSTER_CHECK(t.n == 6);
        reset(30 * BUSTER_S);
        add_outside(&w, 0, 10 * BUSTER_S, true);
        Job* j = add_job(&w, &p, BUSTER_S, 500 * BUSTER_MS);
        if (!same(t.f[0], "-1"))
        {
            BUSTER_CHECK(mark_job(j, j->key, count(t.f[0], 30000) * BUSTER_MS));
        }
        run(&w, safe, &r);
        BUSTER_CHECK(r.busy == count(t.f[1], 30000) * BUSTER_MS && r.outside == 10 * BUSTER_S);
        BUSTER_CHECK(r.stale == count(t.f[2], 30000) * BUSTER_MS);
        BUSTER_CHECK(r.served == count(t.f[3], 2) && r.state[0].cells == count(t.f[4], 3));
        BUSTER_CHECK(r.qualified == count(t.f[5], 1) && r.nightly_served == 1 && !r.nightly_wait);
        BUSTER_CHECK(r.state[0].receipt == (r.state[0].cells == 3 ? 24400 * BUSTER_MS : 0));
        BUSTER_CHECK(r.obsolete == (r.state[0].cells == 3 && !r.qualified));
        run(&w, keep, &r);
        BUSTER_CHECK(r.busy == 13400 * BUSTER_MS && r.served == 2 && r.state[0].cells == 3);
        BUSTER_CHECK(r.qualified == count(t.f[5], 1));
    }
    BUSTER_CHECK(t.row == 22);
    puts("21 retirement boundaries, simultaneous nightly, full repeat and unchanged-arm credit passed");
}

static void identities(void)
{
    const Profile* p = by_id("49de802e9c4b0725");
    const Profile* newer = by_id("451dab847e897c6f");
    reset(3600 * BUSTER_S);
    Job* a = add_job(&w, p, 0, 500 * BUSTER_MS);
    Job* b = add_job(&w, newer, BUSTER_S, 500 * BUSTER_MS);
    // A public head or base moving is deliberately not a marker.
    run(&w, safe, &r);
    BUSTER_CHECK(r.qualified == 2 && r.complete == 2 && r.pairs == 0 && !r.stale);
    BUSTER_CHECK(r.state[1].admit == r.state[0].close);
    Key bad = a->key;
    bad.boot++;
    BUSTER_CHECK(!mark_job(a, bad, BUSTER_S));
    bad = a->key;
    bad.machine++;
    BUSTER_CHECK(!mark_job(a, bad, BUSTER_S));
    bad = a->key;
    bad.owner++;
    BUSTER_CHECK(!mark_job(a, bad, BUSTER_S));
    bad = a->key;
    bad.generation++;
    BUSTER_CHECK(!mark_job(a, bad, BUSTER_S));
    bad = a->key;
    bad.run++;
    BUSTER_CHECK(!mark_job(a, bad, BUSTER_S));
    bad = a->key;
    bad.profile = newer;
    BUSTER_CHECK(!mark_job(a, bad, BUSTER_S));
    BUSTER_CHECK(!mark_job(b, b->key, 0) && mark_job(b, b->key, 2 * BUSTER_S));
    BUSTER_CHECK(!mark_job(b, b->key, 2 * BUSTER_S) && !mark_job(a, b->key, 2 * BUSTER_S));
    run(&w, safe, &r);
    BUSTER_CHECK(r.qualified == 1 && r.retired == 1 && !r.state[1].turns && !r.stale);
    BUSTER_CHECK(r.state[0].cells == p->ncell);
    puts("Independent generations, retained earlier head, wrong and duplicate marker checks passed");
}

static void cutoffs(void)
{
    Profile p = trial();
    // A 400 ms tail is still occupied even if the final receipt just made the cut.
    p.turns[1].held += 400 * BUSTER_MS;
    reset(30 * BUSTER_S);
    add_outside(&w, 0, 10 * BUSTER_S, true);
    add_job(&w, &p, BUSTER_S, 500 * BUSTER_MS);
    add_job(&w, &p, 2 * BUSTER_S, 500 * BUSTER_MS);
    w.horizon = 8 * BUSTER_S;
    run(&w, safe, &r);
    BUSTER_CHECK(!r.qualified && r.open == 2 && r.outside == w.horizon && !r.busy);
    BUSTER_CHECK(r.wait.queued == 1 && r.wait.pending == 7 * BUSTER_S && !r.wait.n);
    BUSTER_CHECK(r.admission.queued == 1 && r.admission.pending == 6 * BUSTER_S);
    w.horizon = 24400 * BUSTER_MS - 1;
    run(&w, safe, &r);
    BUSTER_CHECK(!r.qualified && r.in_flight && r.drained_good == 2);
    w.horizon++;
    run(&w, safe, &r);
    BUSTER_CHECK(r.qualified == 1 && r.in_flight && r.busy == 13400 * BUSTER_MS);
    BUSTER_CHECK(r.open == 1 && r.state[1].admit == 24800 * BUSTER_MS);
    w.horizon = 24800 * BUSTER_MS;
    BUSTER_CHECK(mark_job(&w.jobs[0], w.jobs[0].key, 24500 * BUSTER_MS));
    run(&w, safe, &r);
    BUSTER_CHECK(r.qualified == 1 && !r.in_flight && !r.stale && r.busy == 13800 * BUSTER_MS);
    puts("Censored waits, final publication, fixed-window charging and drain passed");
}

static void extremes(void)
{
    Profile p = { .first_pass = 2 };
    trial_cell(&p, 0, 200, 121200);
    trial_hold(&p, 0, 200, 121200, false);
    trial_cell(&p, 1, 200, 300);
    trial_hold(&p, 1, 200, 300, false);
    trial_cell(&p, 3, 200, 122200);
    trial_hold(&p, 2, 200, 122200, false);
    reset(600 * BUSTER_S);
    Job* j = add_job(&w, &p, 0, 500 * BUSTER_MS);
    run(&w, safe, &r);
    BUSTER_CHECK(r.oversize == 2 && r.over120 == 2 && r.peak == 122700 * BUSTER_MS);
    BUSTER_CHECK(r.qualified == 1 && r.served == 3);
    BUSTER_CHECK(mark_job(j, j->key, 2 * BUSTER_S));
    run(&w, safe, &r);
    BUSTER_CHECK(!r.qualified && r.state[0].cells == 1 && r.served == 1);
    BUSTER_CHECK(r.oversize == 1 && r.over120 == 1 && r.stale == 119700 * BUSTER_MS);
    p.cells[0].end = 119500 * BUSTER_MS;
    p.turns[0].held = 119500 * BUSTER_MS;
    run(&w, safe, &r);
    BUSTER_CHECK(r.over120 == 0 && r.oversize == 1 && r.peak == 120 * BUSTER_S);
    puts("Oversized cold first and final cells remain indivisible, release margin and exact 120 s passed");
}

static void cleanup(void)
{
    Profile p = { .first_pass = 1 };
    trial_cell(&p, 0, 10, 20);
    trial_hold(&p, 0, 5, 30, false);
    reset(25 * BUSTER_MS);
    Job* j = add_job(&w, &p, 0, 0);
    BUSTER_CHECK(mark_job(j, j->key, 20 * BUSTER_MS));
    run(&w, safe, &r);
    BUSTER_CHECK(r.busy == 25 * BUSTER_MS && r.stale == 5 * BUSTER_MS && r.in_flight == 1);
    BUSTER_CHECK(!r.complete && r.state[0].cells == 1 && r.state[0].close == 30 * BUSTER_MS);
    BUSTER_CHECK(r.obsolete == 1 && r.state[0].receipt == 20 * BUSTER_MS);
    j->mark = 15 * BUSTER_MS;
    w.horizon = 40 * BUSTER_MS;
    run(&w, safe, &r);
    BUSTER_CHECK(r.obsolete == 1 && !r.complete && r.busy == 30 * BUSTER_MS && r.stale == 15 * BUSTER_MS);
    p.turns[0].failed = true;
    State last = { .failures = 2 };
    memset(&r, 0, sizeof(r));
    BUSTER_CHECK(execute(j, &last, safe, 0, &r, w.horizon) == 30 * BUSTER_MS);
    BUSTER_CHECK(last.failures == 3 && last.stopped && !last.receipt && last.cells == 1);
    BUSTER_CHECK(r.busy == 30 * BUSTER_MS && r.stale == 15 * BUSTER_MS);
    p.turns[0].failed = false;
    trial_cell(&p, 1, 21, 25);
    p.turns[0].limit++;
    run(&w, safe, &r);
    BUSTER_CHECK(r.busy == 25 * BUSTER_MS && r.stale == 10 * BUSTER_MS && r.state[0].cells == 1);
    puts("Release cleanup on a truncated or terminal turn, exact mark, cut during cleanup and third failure passed");
}

static void admission_edges(void)
{
    const Profile p = trial();
    reset(5 * BUSTER_S);
    add_job(&w, &p, 0, 0);
    Job* pending = add_job(&w, &p, BUSTER_S, 0);
    BUSTER_CHECK(mark_job(pending, pending->key, w.horizon));
    run(&w, safe, &r);
    BUSTER_CHECK(!r.admission.queued && r.open == 1 && r.retired == 1);
    pending->mark++;
    run(&w, safe, &r);
    BUSTER_CHECK(r.admission.queued == 1 && r.admission.pending == 4 * BUSTER_S);
    BUSTER_CHECK(r.open == 2 && !r.retired);
    reset(30 * BUSTER_S);
    add_outside(&w, 0, 10 * BUSTER_S, true);
    Job* queued = add_job(&w, &p, 0, 0);
    BUSTER_CHECK(mark_job(queued, queued->key, BUSTER_S));
    run(&w, safe, &r);
    BUSTER_CHECK(!r.busy && !r.complete && r.retired == 1 && r.state[0].close == 10 * BUSTER_S);
    puts("Mark at admission cutoff, one ns later and zero-cost retirement on entry passed");
}

// The real three-failure stop, corruption and prefix-preserving resume also
// run in rebuild.sh. Exercise the same pause and failure states here, including
// a success between two failure streaks and a nonzero partial attempt cost.
static void interruption(void)
{
    Profile p = { .first_pass = 2 };
    trial_hold(&p, 0, 1000, 1000, true);
    trial_hold(&p, 0, 1000, 1000, true);
    trial_cell(&p, 0, 200, 1000);
    trial_hold(&p, 0, 200, 1000, false);
    for (int i = 0; i < 3; i++)
    {
        trial_hold(&p, 1, 200, 1000, true);
    }
    trial_cell(&p, 1, 200, 1000);
    trial_hold(&p, 1, 200, 1000, false);
    reset(300 * BUSTER_S);
    Job* j = add_job(&w, &p, 0, 0);
    run(&w, safe, &r);
    const State stopped = r.state[0];
    BUSTER_CHECK(stopped.stopped && stopped.failures == 3 && stopped.cells == 1);
    BUSTER_CHECK(stopped.close == 127 * BUSTER_S && r.served == 6 && r.busy == 6 * BUSTER_S);
    BUSTER_CHECK(r.drained_failures == 1 && !r.complete && !r.qualified);
    // Explicit resume of the same job after repairs. A new run starts at
    // the next missing cell. The old run cannot annotate this controller.
    Job resume = *j;
    resume.key.run++;
    resume.arrival = 200 * BUSTER_S;
    BUSTER_CHECK(!mark_job(&resume, j->key, resume.arrival));
    State resumed = {
        .turns = stopped.turns,
        .cells = stopped.cells,
    };
    memset(&r, 0, sizeof(r));
    const Tick end = execute(&resume, &resumed, safe, resume.arrival, &r, w.horizon);
    BUSTER_CHECK(end == 201 * BUSTER_S && resumed.receipt == end && resumed.cells == 2 && !resumed.failures);
    BUSTER_CHECK(mark_job(j, j->key, 40 * BUSTER_S));
    run(&w, safe, &r);
    BUSTER_CHECK(r.retired == 1 && r.served == 2 && !r.complete && r.state[0].close == 62 * BUSTER_S);
    puts("Failure streak reset, 30 s backoff, third-failure exit, stopped prefix and legitimate resume passed");
}

static void fairness(void)
{
    const Policy bounded = {
        .retire = CellBoundary,
        .passes = 1,
        .age = 120 * BUSTER_S,
    };
    Ready line[3] = {
        { .at = 0, .cost = 100 },
        { .at = 1, .cost = 50 },
        { .at = 2, .cost = 10 },
    };
    BUSTER_CHECK(choose(line, 3, 5, 6, bounded) == 2);
    BUSTER_CHECK(choose(line, 3, 5, 2, bounded) == 1);
    BUSTER_CHECK(choose(line, 3, 5, 1, bounded) == 0);
    BUSTER_CHECK(choose(line, 3, 1, 6, bounded) == 1);
    BUSTER_CHECK(choose(line, 3, bounded.age, BUSTER_NEVER, bounded) == 0);
    line[1].passed = 1;
    BUSTER_CHECK(choose(line, 3, 5, 6, bounded) == 1);
    line[0].passed = 1;
    BUSTER_CHECK(choose(line, 3, 5, 6, bounded) == 0);
    reset(100000 * BUSTER_S);
    const Profile* a = by_id("49de802e9c4b0725");
    const Profile* b = by_id("6bc04a0939fa471c");
    const Profile* c = by_id("9c7b6e4730609bd2");
    add_job(&w, a, 0, 500 * BUSTER_MS);
    for (int i = 0; i < 80; i++)
    {
        add_job(&w, i % 2 ? b : c, i * BUSTER_S, 500 * BUSTER_MS);
    }
    add_outside(&w, 0, 60 * BUSTER_S, true);
    add_outside(&w, 100 * BUSTER_S, 60 * BUSTER_S, true);
    run(&w, bounded, &r);
    BUSTER_CHECK(r.qualified == 81 && r.passes > 0 && r.max_passes == 1 && r.nightly_served == 2);
    BUSTER_CHECK(!r.over120 && r.state[0].receipt < r.last);
    puts("Bounded overtaking, exact age cutoff, outside barrier and long job among 80 short ones passed");
}

static void appointments(void)
{
    static Sequence original;
    static Sequence revised;
    static Result before;
    const Policy aged = {
        .retire = CellBoundary,
        .age = 600 * BUSTER_S,
        .order = Guarded,
        .weight = 4,
    };
    Profile a = { .first_pass = 1 };
    trial_cell(&a, 0, 100, 59990);
    trial_hold(&a, 0, 100, 60000, false);
    Profile b = a;
    b.lane = BUSTER_OPT_FULL;
    Profile c = { .first_pass = 1 };
    trial_cell(&c, 0, 100, 20000);
    trial_hold(&c, 0, 100, 20000, false);
    reset(25 * BUSTER_S);
    Job* x = add_job(&w, &a, 0, BUSTER_S);
    Job* y = add_job(&w, &b, 0, BUSTER_S);
    add_job(&w, &c, 250 * BUSTER_MS, BUSTER_S);
    add_outside(&w, 3 * BUSTER_S, 5 * BUSTER_S, true);
    schedule(&w, keep, &before, &original);
    compact(&w, &original, &before, aged, &r, &revised);
    BUSTER_CHECK(!r.qualified && !r.advances && ceiling(&w, &before, &original) == 0);
    BUSTER_CHECK(mark_job(x, x->key, 500 * BUSTER_MS) && mark_job(y, y->key, 500 * BUSTER_MS));
    schedule(&w, keep, &before, &original);
    BUSTER_CHECK(original.grants[2].job < 0 && original.grants[2].start == 122 * BUSTER_S);
    compact(&w, &original, &before, aged, &r, &revised);
    BUSTER_CHECK(r.qualified == 1 && r.advances == 1 && r.state[2].receipt == 23 * BUSTER_S);
    BUSTER_CHECK(revised.grants[2].job == 2 && revised.grants[3].start == 23 * BUSTER_S);
    BUSTER_CHECK(r.busy == 23 * BUSTER_S && r.outside == 2 * BUSTER_S && ceiling(&w, &before, &original) == 1);
    b.turns[0].held--;
    schedule(&w, keep, &before, &original);
    compact(&w, &original, &before, aged, &r, &revised);
    BUSTER_CHECK(!r.qualified && !r.advances && revised.grants[2].job < 0);
    BUSTER_CHECK(r.state[2].receipt == 29 * BUSTER_S && ceiling(&w, &before, &original) == 1);
    puts("Exactly 120 s of uncommitted time, one ns below, protected nightly and attainable ceiling passed");

    b.turns[0].held++;
    w.outside[0].ready = 900 * BUSTER_MS;
    w.outside[0].nightly = false;
    Policy slack = aged;
    slack.outside_guard = 120 * BUSTER_S;
    schedule(&w, keep, &before, &original);
    compact(&w, &original, &before, aged, &r, &revised);
    BUSTER_CHECK(!r.qualified && !r.advances && revised.grants[2].job == -1);
    compact(&w, &original, &before, slack, &r, &revised);
    BUSTER_CHECK(r.qualified == 1 && r.advances == 1 && revised.grants[2].job == 2);
    BUSTER_CHECK(revised.grants[3].job == -1 && revised.grants[3].start == 23 * BUSTER_S);
    Policy buffer = slack;
    buffer.outside_guard = 240 * BUSTER_S;
    compact(&w, &original, &before, buffer, &r, &revised);
    BUSTER_CHECK(!r.qualified && !r.advances && revised.grants[2].job == -1);
    add_outside(&w, 950 * BUSTER_MS, BUSTER_S, true);
    schedule(&w, keep, &before, &original);
    compact(&w, &original, &before, slack, &r, &revised);
    BUSTER_CHECK(!r.qualified && !r.advances && revised.grants[2].job == -1);
    BUSTER_CHECK(revised.grants[3].job == -2 && revised.grants[3].start == 7 * BUSTER_S);
    BUSTER_CHECK(r.nightly_served == 1 && r.nightly_wait <= before.nightly_wait);
    puts("Outside slack, extra reserve, ordinary appointment and waiting nightly behind an earlier request passed");
}

static void archived(void)
{
    int cells = 0;
    int turns = 0;
    for (int i = 0; i < nprofile; i++)
    {
        const Profile* p = &profiles[i];
        reset(3600 * BUSTER_S);
        const Tick settle = 500 * BUSTER_MS;
        Job* j = add_job(&w, p, 0, settle);
        run(&w, safe, &r);
        BUSTER_CHECK(r.qualified == !p->outcome && r.complete == 1 && r.served == p->nturn);
        const Tick busy = r.busy;
        Tick at = 0;
        for (int k = 0; k < p->nturn; k++)
        {
            const Turn h = p->turns[k];
            const Tick entry = at + settle;
            for (int m = h.first; m < h.limit; m++)
            {
                const Cell c = p->cells[m];
                const Tick stamps[] = {
                    entry + c.begin,
                    entry + (c.begin + c.end) / 2,
                    entry + c.end,
                };
                for (int b = 0; b < 3; b++)
                {
                    j->mark = stamps[b];
                    run(&w, safe, &r);
                    const bool published = m + 1 == p->ncell && b != 0;
                    BUSTER_CHECK(r.obsolete == published && r.retired == !published);
                    BUSTER_CHECK(r.state[0].receipt == (published ? entry + c.end : 0));
                    BUSTER_CHECK(!r.complete && !r.qualified && r.busy <= busy);
                    BUSTER_CHECK(r.state[0].cells == m + (b != 0));
                    const Tick cleanup = h.held - p->cells[h.limit - 1].end;
                    BUSTER_CHECK(r.stale == cleanup + (b == 1 ? entry + c.end - j->mark : 0));
                }
                cells++;
            }
            at = entry + h.held + BUSTER_S;
            turns++;
        }
    }
    BUSTER_CHECK(cells == 1800 && turns == 204);
    printf("%d profiles, %d turns, %d start/interior/end marks and %d retained uncredited final receipts passed\n",
           nprofile, turns, 3 * cells, 2 * nprofile);
}

int main(void)
{
    load_profiles();
    boundaries();
    identities();
    cutoffs();
    extremes();
    cleanup();
    admission_edges();
    interruption();
    fairness();
    appointments();
    exhaustive();
    archived();
    return 0;
}
