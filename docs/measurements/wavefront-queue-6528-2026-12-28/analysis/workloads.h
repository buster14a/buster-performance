// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Arrival generators for the fixed experiment. Every policy receives the
// same offered work, retired generations and background requests in a trial.
#pragma once
#include "model.h"

#define BUSTER_WINDOW_COUNT 133
#define BUSTER_PERIOD (6120 * BUSTER_S)
#define BUSTER_SCENARIOS 8
#define BUSTER_SEEDS 128
#define BUSTER_PAIRS 5

typedef struct Scenario Scenario;
struct Scenario
{
    const char* name;
    int interval;
    int burst;
    bool mixed;
    bool later;
    bool paired;
    bool quiet;
};

static const Scenario scenarios[BUSTER_SCENARIOS] = {
    { .name = "light", .interval = 1800, .burst = 1 },
    { .name = "loaded", .interval = 600, .burst = 1 },
    { .name = "saturated", .interval = 240, .burst = 1 },
    { .name = "burst", .interval = 1800, .burst = 5 },
    { .name = "four_classes", .interval = 450, .burst = 1, .mixed = true },
    { .name = "pairs", .interval = 900, .burst = 1, .paired = true },
    { .name = "later_full", .interval = 600, .burst = 1, .later = true },
    { .name = "dedicated", .interval = 240, .burst = 1, .quiet = true },
};

static Outside background[BUSTER_WINDOW_COUNT];
static Tick earliest_attempt[BUSTER_WINDOW_COUNT];
static Tick latest_attempt[BUSTER_WINDOW_COUNT];
static int nbackground;

static Tick time_field(const char* field)
{
    char* end;
    const double s = strtod(field, &end);
    BUSTER_CHECK(!*end && isfinite(s) && s >= 0 && s <= 6120);
    return llround(s * BUSTER_S);
}

static void load_background(const char* path)
{
    Table t;
    FILE* file = open_table(&t, path);
    BUSTER_CHECK(next_row(&t, file) && t.n == 30);
    int observed = 0;
    while (next_row(&t, file))
    {
        BUSTER_CHECK(t.n == 30);
        if (same(t.f[2], "-"))
        {
            const Tick start = time_field(t.f[4]);
            const Tick end = time_field(t.f[5]);
            const bool known = same(t.f[14], "blocked") || same(t.f[14], "direct");
            BUSTER_CHECK(nbackground < BUSTER_WINDOW_COUNT && end > start);
            const Tick low = known ? time_field(t.f[17]) : 0;
            const Tick high = known ? time_field(t.f[18]) : start;
            BUSTER_CHECK(low <= high && high <= start);
            observed += known;
            earliest_attempt[nbackground] = low;
            latest_attempt[nbackground] = high;
            background[nbackground++] = (Outside){
                .ready = known ? (low + high) / 2 : start,
                .service = end - start,
            };
        }
    }
    BUSTER_CHECK(nbackground == 107 && observed == 93);
}

// Independent draws for workload, mark eligibility and mark time. Never
// advance the stream based on eligibility, simulated progress or policy.
static uint32_t draw(uint32_t* state, unsigned n)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return (uint32_t)(((uint64_t)x * n) >> 32);
}

static const Profile* select_profile(const Scenario* sc, uint32_t* rng, int ordinal)
{
    const Profile* choices[BUSTER_PROFILES];
    int n = 0;
    for (int i = 0; i < nprofile; i++)
    {
        const Profile* p = &profiles[i];
        const bool early = same(p->group, "historic") || same(p->group, "matched");
        const bool later = same(p->group, "after") || same(p->group, "late") || same(p->group, "observed");
        if ((sc->later ? later : early) && (!sc->mixed || p->lane == ordinal % BUSTER_CLASSES))
        {
            choices[n++] = p;
        }
    }
    BUSTER_CHECK(n > 0);
    return choices[draw(rng, (unsigned)n)];
}

static void generate(Work* w, int scenario, int percent, int seed, Tick horizon, Tick settle)
{
    static const char* const pairs[][2] = {
        { "cef22aa1f9fd8142", "e363237277d9faaf" },
        { "dfd9a878e9fbb728", "2956bf27be3a54ec" },
        { "356cd801ce866beb", "451dab847e897c6f" },
    };
    BUSTER_CHECK(scenario >= 0 && scenario < BUSTER_SCENARIOS && percent >= 0 && percent <= 100 && seed > 0);
    const Scenario* sc = &scenarios[scenario];
    uint32_t rng = (uint32_t)seed * 2654435761u;
    w->count = 0;
    w->others = 0;
    w->horizon = horizon;
    for (Tick t = 0; t < horizon; t += BUSTER_PERIOD)
    {
        if (!sc->quiet)
        {
            for (int i = 0; i < nbackground; i++)
            {
                const Tick ready = t + background[i].ready;
                if (ready < horizon)
                {
                    add_outside(w, ready, background[i].service, false);
                }
            }
        }
        // A fixture, not an observed hook. The second nightly starts while
        // jobs are already competing. Neither job is eligible for priority.
        add_outside(w, t, 90 * BUSTER_S, true);
        if (t + BUSTER_PERIOD / 2 < horizon)
        {
            add_outside(w, t + BUSTER_PERIOD / 2, 90 * BUSTER_S, true);
        }
    }
    const Tick interval = sc->interval * BUSTER_S;
    for (Tick t = 0; t < horizon; t += interval)
    {
        // Start with a simultaneous request, then jitter independently
        // inside each arrival bucket. Use the same stream for every cutoff.
        const Tick arrival = t + (t ? draw(&rng, (unsigned)(sc->interval * 500)) * BUSTER_MS : 0);
        if (arrival >= horizon)
        {
            break;
        }
        for (int k = 0; k < sc->burst; k++)
        {
            const unsigned pair = draw(&rng, 3);
            const Profile* p = select_profile(sc, &rng, w->count);
            Job* j = add_job(w, sc->paired ? by_id(pairs[pair][0]) : p, arrival, settle);
            Job* companion = NULL;
            if (sc->paired)
            {
                companion = add_job(w, by_id(pairs[pair][1]), arrival, settle);
                companion->pair = w->count - 1;
                companion->key.owner = j->key.owner;
                companion->key.generation = j->key.generation;
            }
            const unsigned roll = draw(&rng, 100);
            const Tick mark = arrival + (30 + draw(&rng, 1471)) * BUSTER_S;
            if (roll < (unsigned)percent)
            {
                BUSTER_CHECK(mark_job(j, j->key, mark));
                if (companion)
                {
                    BUSTER_CHECK(mark_job(companion, companion->key, mark));
                }
            }
        }
    }
}
