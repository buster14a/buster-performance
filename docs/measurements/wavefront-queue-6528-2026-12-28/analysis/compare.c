// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Paired sweeps of the fixed queue fixtures. Execute every arm to exhaustion,
// but score receipt times and occupancy at exactly the same elapsed cutoff.
#include "workloads.h"
#include "ordered.h"

static const Policy policies[] = {
    { .name = "keep", .retire = Keep },
    { .name = "admit", .retire = Admission },
    { .name = "entry", .retire = Entry },
    { .name = "cell", .retire = CellBoundary },
    { .name = "short", .retire = Keep, .passes = 1, .age = 120 * BUSTER_S },
    { .name = "both", .retire = CellBoundary, .passes = 1, .age = 120 * BUSTER_S },
    { .name = "ordered", .retire = CellBoundary, .order = Ordered },
    { .name = "reserved", .retire = CellBoundary, .order = Reserved },
    { .name = "fill", .retire = CellBoundary, .order = Fill },
    { .name = "short_fill", .retire = CellBoundary, .order = ShortFill, .weight = 3 },
    { .name = "guarded", .retire = CellBoundary, .order = Guarded, .age = -BUSTER_S, .weight = 3 },
    { .name = "aged", .retire = CellBoundary, .order = Guarded, .age = 600 * BUSTER_S, .weight = 4 },
};

#define BUSTER_ARMS (int)(sizeof(policies) / sizeof(*policies))

static const int rates[] = { 0, 10, 25, 50 };
static const Policy bounded = {
    .name = "bounded",
    .retire = CellBoundary,
    .passes = 8,
    .age = 600 * BUSTER_S,
};
static Work w;
static Result base;
static Result candidate;
static Sequence reference;
static Sequence evaluated;
static int first_seed = 1;
static int last_seed = BUSTER_SEEDS;
static int owners;
static bool replace;
static const char* population = "all";

typedef struct Pool Pool;
struct Pool
{
    Tick data[1024 * BUSTER_SEEDS * BUSTER_SCENARIOS];
    int count;
    int pending;
    Tick pending_age;
};

typedef struct Summary Summary;
struct Summary
{
    int trials;
    int jobs;
    int marks;
    int complete;
    int qualified;
    int active;
    int full;
    int good_full;
    int pairs;
    int current_pairs;
    int by_lane[BUSTER_CLASSES];
    int published_old;
    int retired;
    int open;
    int granted;
    int turns;
    int over;
    int others_over;
    int nightly;
    int passes;
    int max_passes;
    int advances;
    int drained;
    int drained_good;
    int wins;
    int losses;
    int net;
    int evidence_losses;
    int full_losses;
    int pair_losses;
    int drain_losses;
    int current_losses;
    int tail_losses;
    int oldest_losses;
    int night_losses;
    int worst;
    int first_loss;
    int lost_jobs;
    int late_jobs;
    int outside_late;
    int outside_jobs;
    Tick max_delay;
    Tick max_later_outside;
    Tick max_nightly;
    Tick max_hold;
    Tick busy;
    Tick outside;
    Tick stale;
    Tick drain;
    Tick elapsed;
};

static Pool machine;
static Pool admission;
static Pool outside;

static int order(const void* a, const void* b)
{
    const Tick x = *(const Tick*)a;
    const Tick y = *(const Tick*)b;
    return (x > y) - (x < y);
}

static Tick quantile(const Tick* times, int n, int percent)
{
    return n ? times[(percent * n - 1) / 100] : -1;
}

static void clear(Pool* p)
{
    p->count = 0;
    p->pending = 0;
    p->pending_age = 0;
}

static void merge(Pool* p, const Sample* s)
{
    BUSTER_CHECK(p->count + s->n <= (int)(sizeof(p->data) / sizeof(*p->data)));
    memcpy(p->data + p->count, s->v, sizeof(Tick) * (size_t)s->n);
    p->count += s->n;
    p->pending += s->queued;
    p->pending_age = larger(p->pending_age, s->pending);
}

static void describe(Pool* p)
{
    qsort(p->data, (size_t)p->count, sizeof(Tick), order);
    printf("\t%d\t%.3f\t%.3f\t%.3f\t%d\t%.3f", p->count,
           p->count ? seconds(quantile(p->data, p->count, 50)) : -1,
           p->count ? seconds(quantile(p->data, p->count, 95)) : -1,
           p->count ? seconds(p->data[p->count - 1]) : -1, p->pending, seconds(p->pending_age));
}

// Sensitivity: drop even historical passes that had already become unwanted
// by the end of the window. No superseded generation qualifies its successor.
static int still_current(const Result* r)
{
    int n = 0;
    for (int i = 0; i < w.count; i++)
    {
        const Job* j = &w.jobs[i];
        n += j->mark > w.horizon && !j->key.profile->outcome && wanted(j, &r->state[i], w.horizon);
    }
    return n;
}

static void accumulate(Summary* s, Result* r, int seed)
{
    s->trials++;
    s->jobs += w.count;
    for (int i = 0; i < w.count; i++)
    {
        const Job* j = &w.jobs[i];
        const State* a = &base.state[i];
        const State* b = &r->state[i];
        s->marks += j->mark <= w.horizon;
        if (wanted(j, a, w.horizon))
        {
            s->lost_jobs += !j->key.profile->outcome && !wanted(j, b, w.horizon);
        }
        if (wanted(j, a, BUSTER_NEVER) && (!b->receipt || b->receipt > a->receipt))
        {
            s->late_jobs++;
            if (b->receipt)
            {
                s->max_delay = larger(s->max_delay, b->receipt - a->receipt);
            }
        }
    }
    int q = 0;
    for (int i = 0; i < evaluated.n; i++)
    {
        const Grant g = evaluated.grants[i];
        if (g.job < 0)
        {
            while (q < reference.n && reference.grants[q].job >= 0)
            {
                q++;
            }
            BUSTER_CHECK(q < reference.n && g.job == reference.grants[q].job);
            const Tick shift = g.start - reference.grants[q++].start;
            s->outside_jobs++;
            s->outside_late += shift > 0;
            s->max_later_outside = larger(shift, s->max_later_outside);
        }
    }
    s->elapsed += w.horizon;
    s->complete += r->complete;
    s->qualified += r->qualified;
    s->active += still_current(r);
    s->full += r->full;
    s->good_full += r->positive_full;
    s->pairs += r->pairs;
    s->current_pairs += r->current_pairs;
    for (int i = 0; i < BUSTER_CLASSES; i++)
    {
        s->by_lane[i] += r->by_lane[i];
    }
    s->published_old += r->obsolete;
    s->retired += r->retired;
    s->open += r->open;
    s->granted += r->served;
    s->turns += r->done_turns;
    s->over += r->over120;
    s->others_over += r->outside120;
    s->nightly += r->nightly_served;
    s->max_nightly = larger(s->max_nightly, r->nightly_wait);
    s->passes += r->passes;
    s->advances += r->advances;
    s->max_passes = (int)larger(s->max_passes, r->max_passes);
    s->max_hold = larger(s->max_hold, r->peak);
    s->busy += r->busy;
    s->outside += r->outside;
    s->stale += r->stale;
    s->drain += larger(w.horizon, r->last);
    s->drained += r->drained;
    s->drained_good += r->drained_good;
    BUSTER_CHECK(!r->over120 && !r->oversize && !r->drained_failures);
    BUSTER_CHECK(r->drained + r->drained_retired + r->obsolete <= w.count);
    BUSTER_CHECK(r->served == r->wait.n && r->last > 0);
    merge(&machine, &r->wait);
    merge(&admission, &r->admission);
    merge(&outside, &r->other);
    qsort(r->wait.v, (size_t)r->wait.n, sizeof(Tick), order);
    qsort(base.wait.v, (size_t)base.wait.n, sizeof(Tick), order);
    const int difference = r->qualified - base.qualified;
    s->net += difference;
    s->wins += difference > 0;
    s->losses += difference < 0;
    s->evidence_losses += r->complete < base.complete;
    s->full_losses += r->positive_full < base.positive_full;
    s->pair_losses += r->pairs < base.pairs;
    s->drain_losses += r->drained_good < base.drained_good;
    s->current_losses += still_current(r) < still_current(&base);
    s->tail_losses += quantile(r->wait.v, r->wait.n, 95) > quantile(base.wait.v, base.wait.n, 95);
    s->oldest_losses += quantile(r->wait.v, r->wait.n, 100) > quantile(base.wait.v, base.wait.n, 100);
    s->night_losses += r->nightly_served < base.nightly_served || r->nightly_wait > base.nightly_wait;
    if (difference < s->worst)
    {
        s->worst = difference;
        s->first_loss = seed;
    }
}

static void header(void)
{
    printf("scenario\tmark_pct\tseconds\tsettle_ms\tpolicy\tbypass_cap\tage_s\tbaseline\ttrials\tjobs\tmarks\tcomplete\tqualified\tqualified_h\tcomplete_h\tcurrent\tfull\tfull_pass\tpairs");
    printf("\tcc\topt\tcc_sub\topt_sub\tobsolete\tretired\topen\tgrants\tturns_per_complete\tlong_sweeps\tlong_other\tpeak_s\tnightly_done\tnightly_max_s\tpasses\tmax_passes");
    printf("\tmean_busy_s\tmean_other_s\tmean_idle_s\tmean_stale_s\tdrain_complete\tdrain_good\tdrain_good_h\tmean_drain_s");
    printf("\twin\ttie\tloss\tnet\tworst\tworst_seed\tevidence_losses\tfull_losses\tpair_losses\tdrain_losses\tcurrent_losses\ttail_losses\toldest_losses\tnightly_losses");
    for (int i = 0; i < 3; i++)
    {
        const char* k = i == 0 ? "machine" : i == 1 ? "admission" : "other";
        printf("\t%s_n\t%s_p50_s\t%s_p95_s\t%s_max_s\t%s_pending\t%s_pending_max_s", k, k, k, k, k, k);
    }
    puts("\tadvanced\topt_weight\tseed_first\tseed_last\tlost_jobs\tlate_jobs\tmax_delay_s\toutside_jobs\toutside_late\tmax_later_outside_s\towners\treplace\tcurrent_pairs\tpairs_h");
}

static void report(const Summary* s, const char* name, int pct, Tick settle, Policy policy, Policy ref)
{
    const double n = s->trials;
    const double hours = seconds(s->elapsed) / 3600;
    printf("%s\t%d\t%.0f\t%.0f\t%s\t%d\t%.0f\t%s\t%d\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%d\t%d\t%d\t%d",
           name, pct, seconds(s->elapsed) / n, (double)settle / BUSTER_MS, policy.name, policy.passes, seconds(policy.age), ref.name,
           s->trials, s->jobs, s->marks, s->complete, s->qualified, s->qualified / hours, s->complete / hours, s->active, s->full, s->good_full, s->pairs);
    printf("\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.4f\t%d\t%d\t%.3f\t%d\t%.3f\t%d\t%d",
           s->by_lane[0], s->by_lane[1], s->by_lane[2], s->by_lane[3], s->published_old, s->retired, s->open, s->granted,
           s->complete ? (double)s->turns / s->complete : -1, s->over, s->others_over, seconds(s->max_hold), s->nightly, seconds(s->max_nightly), s->passes, s->max_passes);
    printf("\t%.6f\t%.6f\t%.6f\t%.6f\t%d\t%d\t%.6f\t%.6f", seconds(s->busy) / n, seconds(s->outside) / n,
           seconds(s->elapsed - s->busy - s->outside) / n, seconds(s->stale) / n, s->drained, s->drained_good, s->drained_good * 3600 / seconds(s->drain), seconds(s->drain) / n);
    printf("\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d", s->wins, s->trials - s->wins - s->losses, s->losses, s->net,
           s->worst, s->first_loss, s->evidence_losses, s->full_losses, s->pair_losses, s->drain_losses, s->current_losses, s->tail_losses, s->oldest_losses, s->night_losses);
    describe(&machine);
    describe(&admission);
    describe(&outside);
    printf("\t%d\t%d\t%d\t%d\t%d\t%d\t%.3f\t%d\t%d\t%.3f", s->advances, policy.passes ? 3 : policy.weight,
           first_seed, last_seed, s->lost_jobs, s->late_jobs, seconds(s->max_delay), s->outside_jobs, s->outside_late, seconds(s->max_later_outside));
    printf("\t%d\t%d\t%d\t%.6f\n", owners, replace, s->current_pairs, s->pairs / hours);
}

// Each pair is an offered, independently reviewed revision. A newer
// generation alone changes neither eligibility nor scheduling. The
// explicit fixture sends a separate exact marker to each previous driver.
static void generations(void)
{
    BUSTER_CHECK(owners > 0 && !(w.count % 2));
    for (int i = 0; i < w.count; i++)
    {
        Job* j = &w.jobs[i];
        BUSTER_CHECK(j->mark == BUSTER_NEVER && j->pair == (i % 2 ? i : 0));
        j->key.owner = (unsigned)(i / 2 % owners + 1);
        j->key.generation = (unsigned)(i / 2 / owners + 1);
        if (replace && i >= 2 * owners)
        {
            Job* old = &w.jobs[i - 2 * owners];
            BUSTER_CHECK(old->key.owner == j->key.owner && old->key.generation + 1 == j->key.generation);
            BUSTER_CHECK(!mark_job(old, j->key, j->arrival));
            BUSTER_CHECK(mark_job(old, old->key, j->arrival));
        }
    }
}

static void series(int first, int end, int percent, Policy policy, Policy ref, Tick horizon, Tick settle)
{
    Summary s = { 0 };
    clear(&machine);
    clear(&admission);
    clear(&outside);
    for (int i = first; i < end; i++)
    {
        for (int seed = first_seed; seed <= last_seed; seed++)
        {
            generate(&w, i, percent, seed, horizon, settle);
            if (owners)
            {
                BUSTER_CHECK(i == BUSTER_PAIRS && percent == 0);
                generations();
            }
            if (ref.order != Dynamic)
            {
                // Compare two protected alternatives directly. Both must
                // protect the continuing run, never each other's calendar.
                static Result continuing;
                static Sequence calendar;
                schedule(&w, policies[0], &continuing, &calendar);
                compact(&w, &calendar, &continuing, ref, &base, &reference);
                compact(&w, &calendar, &continuing, policy, &candidate, &evaluated);
            }
            else
            {
                schedule(&w, ref, &base, &reference);
                if (policy.order != Dynamic)
                {
                    BUSTER_CHECK(ref.retire == Keep && !ref.passes);
                    compact(&w, &reference, &base, policy, &candidate, &evaluated);
                }
                else
                {
                    schedule(&w, policy, &candidate, &evaluated);
                }
            }
            accumulate(&s, &candidate, seed);
        }
    }
    const char* name = first + 1 == end ? scenarios[first].name : population;
    report(&s, name, percent, settle, policy, ref);
}

static void main_cases(void)
{
    for (int i = 0; i <= BUSTER_SCENARIOS; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            for (int k = 0; k < BUSTER_ARMS; k++)
            {
                const bool all = i == BUSTER_SCENARIOS;
                series(all ? 0 : i, all ? i : i + 1, rates[j], policies[k], policies[0], BUSTER_PERIOD, 580 * BUSTER_MS);
            }
        }
    }
}

static void grid(void)
{
    const int caps[] = { 1, 2, 4, 8 };
    const int ages[] = { 60, 120, 240, 600 };
    for (int j = 0; j < 4; j++)
    {
        for (int k = 0; k < 4; k++)
        {
            for (int i = 0; i < 4; i++)
            {
                const Policy trial = {
                    .name = "bounded",
                    .retire = CellBoundary,
                    .passes = caps[k],
                    .age = ages[i] * BUSTER_S,
                };
                series(0, BUSTER_SCENARIOS, rates[j], trial, policies[3], BUSTER_PERIOD, 580 * BUSTER_MS);
            }
        }
    }
}

static void appointments(void)
{
    const int ages[] = { -1, 0, 60, 120, 240, 360, 480, 600, 720, 900 };
    for (int weight = 1; weight <= 4; weight++)
    {
        for (int i = 0; i < (int)(sizeof(ages) / sizeof(*ages)); i++)
        {
            const Policy trial = {
                .name = "guarded",
                .retire = CellBoundary,
                .age = ages[i] * BUSTER_S,
                .order = Guarded,
                .weight = weight,
            };
            series(0, BUSTER_SCENARIOS, 25, trial, policies[0], BUSTER_PERIOD, 580 * BUSTER_MS);
        }
    }
}

static Policy protected_policy(const char* name, bool early, int guard)
{
    Policy p = policies[BUSTER_ARMS - 1];
    BUSTER_CHECK(same(p.name, "aged") && p.age == 600 * BUSTER_S && p.weight == 4);
    p.name = name;
    p.release_early = early;
    p.outside_guard = guard * BUSTER_S;
    return p;
}

static void holdout(const char* variant)
{
    const bool early = same(variant, "release");
    const bool slack = same(variant, "slack");
    const Policy chosen = policies[BUSTER_ARMS - 1];
    const Policy release = protected_policy("release", true, 0);
    const Policy flexible = protected_policy("slack", false, 120);
    const Policy standard[] = { policies[0], policies[3], bounded, chosen, release };
    const Policy outside_trial[] = { policies[0], chosen, flexible };
    const Policy* arms = slack ? outside_trial : standard;
    const int n = slack ? 3 : early ? 5 : 4;
    first_seed = slack ? 3201 : early ? 1665 : BUSTER_SEEDS + 1;
    last_seed = first_seed + 1023;
    for (int j = 0; j < 4; j++)
    {
        for (int k = 0; k < n; k++)
        {
            series(0, BUSTER_SCENARIOS, rates[j], arms[k], policies[0], BUSTER_PERIOD, 580 * BUSTER_MS);
            if (rates[j] == 25)
            {
                for (int i = 0; i < BUSTER_SCENARIOS; i++)
                {
                    series(i, i + 1, rates[j], arms[k], policies[0], BUSTER_PERIOD, 580 * BUSTER_MS);
                }
            }
        }
        if (slack)
        {
            series(0, BUSTER_SCENARIOS, rates[j], flexible, chosen, BUSTER_PERIOD, 580 * BUSTER_MS);
        }
    }
    if (early)
    {
        first_seed = 2689;
        last_seed = 3200;
        replace = true;
        for (owners = 1; owners <= 4; owners *= 2)
        {
            for (int k = 0; k < n; k++)
            {
                series(BUSTER_PAIRS, BUSTER_PAIRS + 1, 0, arms[k], policies[0], 2 * BUSTER_PERIOD, 580 * BUSTER_MS);
            }
        }
    }
}

// Separate seed range for the two-by-two comparison and extra reserve.
static void confirmation(void)
{
    const Policy slack = protected_policy("slack", false, 120);
    const Policy both = protected_policy("combined", true, 120);
    const Policy buffer = protected_policy("buffer", false, 240);
    const Policy arms[] = {
        policies[0],
        policies[BUSTER_ARMS - 1],
        protected_policy("release", true, 0),
        slack,
        both,
        buffer,
    };
    first_seed = 4225;
    last_seed = 5248;
    for (int k = 0; k < (int)(sizeof(arms) / sizeof(*arms)); k++)
    {
        series(0, BUSTER_SCENARIOS, 25, arms[k], policies[0], BUSTER_PERIOD, 580 * BUSTER_MS);
    }
    series(0, BUSTER_SCENARIOS, 25, both, slack, BUSTER_PERIOD, 580 * BUSTER_MS);
    series(0, BUSTER_SCENARIOS, 25, buffer, slack, BUSTER_PERIOD, 580 * BUSTER_MS);
}

static void replacements(void)
{
    first_seed = 1153;
    last_seed = 1664;
    const Policy frozen = policies[BUSTER_ARMS - 1];
    Policy mate = frozen;
    mate.prefer_pair = true;
    mate.name = "mate";
    const Policy arms[] = {
        policies[0], policies[1], policies[2], policies[3], frozen, mate, protected_policy("slack", false, 120),
    };
    const int streams[] = { 0, 2, 1, 2, 4 };
    for (int k = 0; k < 5; k++)
    {
        owners = streams[k];
        replace = k > 1;
        for (int i = 0; i < (int)(sizeof(arms) / sizeof(*arms)); i++)
        {
            series(BUSTER_PAIRS, BUSTER_PAIRS + 1, owners ? 0 : 25, arms[i], policies[0],
                   owners ? 2 * BUSTER_PERIOD : BUSTER_PERIOD, 580 * BUSTER_MS);
        }
    }
}

// Stress the imputed attempt times. These extremes are different inputs,
// never a confidence interval for the nonlinear queue outputs.
static void arrivals(void)
{
    const Policy arms[] = { policies[0], policies[3], bounded, policies[BUSTER_ARMS - 1], protected_policy("slack", false, 120) };
    const char* names[] = { "midpoints", "early", "late" };
    for (int j = 0; j < 3; j++)
    {
        population = names[j];
        if (j)
        {
            for (int i = 0; i < nbackground; i++)
            {
                background[i].ready = j == 1 ? earliest_attempt[i] : latest_attempt[i];
            }
        }
        for (int k = 0; k < (int)(sizeof(arms) / sizeof(*arms)); k++)
        {
            series(0, BUSTER_SCENARIOS, 25, arms[k], policies[0], BUSTER_PERIOD, 580 * BUSTER_MS);
        }
    }
}

static void sensitivity(void)
{
    const Tick horizon[] = { 3600 * BUSTER_S, 2 * BUSTER_PERIOD, 6 * BUSTER_PERIOD, BUSTER_PERIOD, BUSTER_PERIOD };
    const int settle[] = { 580, 580, 580, 250, 1500 };
    for (int j = 0; j < 5; j++)
    {
        for (int k = 0; k < BUSTER_ARMS; k++)
        {
            series(0, BUSTER_SCENARIOS, 25, policies[k], policies[0], horizon[j], settle[j] * BUSTER_MS);
        }
        series(0, BUSTER_SCENARIOS, 25, protected_policy("slack", false, 120), policies[0], horizon[j], settle[j] * BUSTER_MS);
    }
}

int main(int argc, char** argv)
{
    BUSTER_CHECK(argc == 3);
    load_profiles();
    load_background(argv[1]);
    header();
    if (same(argv[2], "main"))
    {
        main_cases();
    }
    else if (same(argv[2], "grid"))
    {
        grid();
    }
    else if (same(argv[2], "appointments"))
    {
        appointments();
    }
    else if (same(argv[2], "holdout") || same(argv[2], "release") || same(argv[2], "slack"))
    {
        holdout(argv[2]);
    }
    else if (same(argv[2], "replacements"))
    {
        replacements();
    }
    else if (same(argv[2], "arrivals"))
    {
        arrivals();
    }
    else if (same(argv[2], "confirmation"))
    {
        confirmation();
    }
    else
    {
        BUSTER_CHECK(same(argv[2], "sensitivity"));
        sensitivity();
    }
    BUSTER_CHECK(!fflush(stdout));
    return 0;
}
