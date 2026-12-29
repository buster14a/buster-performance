// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Stress test with synchronized empirical sweep draws. A wave contains
// at most one block per still-active cell. No controller or live machine.
#define BUSTER_RUNS 8192
static uint64_t state;

static unsigned pick(unsigned bound)
{
    state ^= state >> 12;
    state ^= state << 25;
    state ^= state >> 27;
    uint64_t x = state * UINT64_C(2685821657736338717);
    return (unsigned)(((x >> 32) * bound) >> 32);
}

typedef struct Block Block;
struct Block
{
    Trial run;
    double aa[2];
};

// The four copies of one original build, in time order. Synthetic arm
// reversal exchanges the two pairs. Compare late vs early within each.
static Block block(const Cell *a, int arm, int flip, const Plan *p, double theta)
{
    require(p->copies == 1, "control design assumes one quartet");
    int n = p->rounds;
    int x = arm;
    int y = 3 - arm;
    Block b = { .run = trial(a, 0, p, arm, flip, theta) };
    b.aa[flip] = a->medians[y + 4][n] / a->medians[x][n];
    b.aa[1 - flip] = a->medians[x + 4][n] / a->medians[y][n];
    return b;
}

typedef struct Track Track;
struct Track
{
    int below;
    int above;
    int verdict;
    int good[4];
    int controls;
    int done;
};

static void observe(Track *t, const Plan *p, Block b, int n, int guard)
{
    if (!t->verdict)
    {
        t->below += b.run.ratio < BUSTER_LIMIT;
        t->above += b.run.ratio > BUSTER_LIMIT;
        t->verdict = classify(p, n, t->below, t->above);
    }
    for (int j = 0; guard && j < 4; ++j)
    {
        double ratio = b.aa[j / 2];
        t->good[j] += j % 2 ? ratio > 1 / BUSTER_LIMIT : ratio < BUSTER_LIMIT;
        if (n - t->good[j] <= p->pass[n])
        {
            t->controls |= 1 << j;
        }
    }
    t->done = (t->verdict && (!guard || t->controls == 15)) || n == p->cap;
}

typedef struct Cost Cost;
struct Cost
{
    double launch;
    double setup;
    double used;
    double longest;
    double budget[64];
    int holds;
    int blocks;
    int spawns;
};

static int new_prices;

static void charge(Cost *c, double launch, double setup, int spawns, double budget)
{
    require(launch + setup < 90, "oversize modeled cell");
    int full = new_prices ? .16 + c->used + (budget > 0 ? budget : c->longest) >= 100
                          : c->used + launch + setup > 90;
    if (c->used == 0 || full)
    {
        c->used = 0;
        c->longest = 0;
        ++c->holds;
    }
    c->longest = fmax(c->longest, launch + setup);
    c->used += launch + setup;
    c->launch += launch;
    c->setup += setup;
    c->spawns += spawns;
    ++c->blocks;
}

// For today's controller reserve the full next cell using a previously
// observed sample rate. The second stage may start in the first stage's hold.
static void price_screen(Cost *cost, int i, int c, int pad, int again, double launch, int n, double unscored)
{
    double budget = again ? 2 * cost->budget[i] : pad ? cost->budget[c] : 0;
    charge(cost, launch, overhead[c], (1 + again) * (24 + 16 * n), budget);
    if (!again)
    {
        cost->budget[i] = 27 * (launch - unscored) / n;
    }
}

typedef struct Stats Stats;
struct Stats
{
    int pass;
    int alarm;
    int bad_aa;
    int false_alarm;
    int detect;
    double launch;
    double setup;
    double holds;
    double blocks;
    double spawns;
    double seconds[BUSTER_RUNS];
};

static void record(Stats *s, int run, Cost c, int alarm, int open, int aa, int detect, int false_alarm)
{
    s->pass += !alarm && !open && !aa;
    s->alarm += alarm && !aa;
    s->false_alarm += false_alarm && !aa;
    s->detect += detect && !aa;
    s->bad_aa += aa;
    s->holds += c.holds;
    s->blocks += c.blocks;
    s->spawns += c.spawns;
    s->launch += c.launch;
    s->setup += c.setup;
    s->seconds[run] = c.launch + c.setup + .75 * c.holds;
}

static int rank_cost(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

static void show(FILE *f, Stats *s, const char *set, int width, const char *method, int affected, int effect)
{
    qsort(s->seconds, BUSTER_RUNS, sizeof(double), rank_cost);
    double n = BUSTER_RUNS;
    double avg = (s->launch + s->setup + .75 * s->holds) / n;
    fprintf(f, "%s\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\n",
            set, width * 8, method, affected, effect, BUSTER_RUNS, s->pass, s->alarm, BUSTER_RUNS - s->pass - s->alarm,
            s->false_alarm, s->detect, s->bad_aa, s->spawns / n, s->blocks / n, s->holds / n, s->launch / n, s->setup / n,
            avg, s->seconds[BUSTER_RUNS / 2], s->seconds[95 * BUSTER_RUNS / 100], s->seconds[BUSTER_RUNS - 1]);
}

// Choose one sweep, one cyclic pad shift and one orientation per wave,
// preserving the shape across corpora and most neighbors. First epochs and
// both halves of any retest use independent draws. Never sample by round.
typedef struct Wave Wave;
struct Wave
{
    const Panel *s;
    int shift;
    int flip;
    int arm;
};

static Wave wave(const Pool *b)
{
    Wave w;
    w.s = b->s[pick(b->size)];
    w.shift = pick(8);
    w.flip = pick(2);
    w.arm = pick(2);
    return w;
}

static const Cell *donor(Wave w, int c, int pad)
{
    return &w.s->cells[8 * ((pad + w.shift) % 8) + c];
}

static void current_runs(FILE *f, const Pool *b, int width, int hit, int effect)
{
    Stats today = { 0 }, exact = { 0 };
    state = UINT64_C(564029);
    for (int run = 0; run < BUSTER_RUNS; ++run)
    {
        Cost x = { 0 }, y = { 0 };
        int retry[64] = { 0 };
        int alarm = 0, detect = 0, false_alarm = 0;
        for (int again = 0; again <= 1; ++again)
        {
            Wave u = wave(b);
            Wave v = wave(b);
            if (!new_prices)
            {
                x.used = 0;
                y.used = 0;
            }
            for (int i = 0; i < width * 8; ++i)
            {
                if (again && !retry[i])
                {
                    continue;
                }
                int c = i % width;
                int pad = i / width;
                int affected = hit == width * 8 || (!c && pad < hit);
                double theta = affected ? percent(effect) : 1;
                Path path = balanced(donor(u, c, pad), 2, 0, u.flip);
                View first, second;
                if (again)
                {
                    first = combine(path);
                    second = combine(balanced(donor(v, c, pad), 2, 0, v.flip));
                    path = (Path){ .a = &first, .b = &second };
                }
                Decision d = decide(path, theta, again, 25);
                double unscored = again ? 0 : total(path, 0, 0).sec + theta * total(path, 0, 1).sec;
                price_screen(&x, i, c, pad, again, d.today_s, d.today, unscored);
                price_screen(&y, i, c, pad, again, d.exact_s, d.exact, unscored);
                retry[i] = d.over;
                if (again && d.over)
                {
                    alarm = 1;
                    detect |= affected && effect > 100;
                    false_alarm |= !affected || effect <= 100;
                }
            }
        }
        record(&today, run, x, alarm, 0, 0, detect, false_alarm);
        record(&exact, run, y, alarm, 0, 0, detect, false_alarm);
    }
    show(f, &today, b->name, width, "today", hit, effect);
    show(f, &exact, b->name, width, "exact", hit, effect);
}

static void sequential_runs(FILE *f, const Pool *b, int width, int hit, int effect, int guard, int sticky)
{
    Stats s = { 0 };
    state = UINT64_C(564029);
    for (int run = 0; run < BUSTER_RUNS; ++run)
    {
        Cost cost = { 0 };
        Track t[64] = { 0 };
        int left = width * 8;
        Wave w = { 0 };
        for (int n = 1; n <= BUSTER_CAP && left; ++n)
        {
            if (!sticky || n == 1 || pick(5))
            {
                w = wave(b);
            }
            cost.used = 0;
            for (int i = 0; i < width * 8; ++i)
            {
                if (!t[i].done)
                {
                    int c = i % width;
                    int pad = i / width;
                    const Plan *p = &local[c];
                    double theta = hit == width * 8 || (!c && pad < hit) ? percent(effect) : 1;
                    Block z = block(donor(w, c, pad), w.arm, w.flip, p, theta);
                    charge(&cost, z.run.launch, overhead[c], 12 + 8 * p->rounds, cost.budget[c]);
                    cost.budget[c] = fmax(cost.budget[c], z.run.launch + overhead[c]);
                    observe(&t[i], p, z, n, guard);
                    left -= t[i].done;
                }
            }
        }
        require(left == 0, "unfinished path");
        int alarm = 0, open = 0, aa = 0, detect = 0, false_alarm = 0;
        for (int i = 0; i < width * 8; ++i)
        {
            int bad = effect > 100 && (hit == width * 8 || (i % width == 0 && i / width < hit));
            alarm |= t[i].verdict == ALARM;
            detect |= bad && t[i].verdict == ALARM;
            false_alarm |= !bad && t[i].verdict == ALARM;
            open |= t[i].verdict == OPEN;
            aa |= guard && t[i].controls != 15;
        }
        record(&s, run, cost, alarm, open, aa, detect, false_alarm);
    }
    show(f, &s, b->name, width, sticky ? "sticky" : guard ? "guard" : "local", hit, effect);
}

static void simulations(void)
{
    FILE *f = open_file(new_prices ? "tables/current.tsv" : "tables/holds.tsv", "w");
    fprintf(f, "pool\tK\tmethod\thit_cells\tbp\tN\tpass\talarm\topen\tfalse_alarm\tdetect\tAA_veto\tlaunches\tblocks\tholds\tlaunch_s\tsetup_s\tmachine_s\tmedian_s\tp95_s\tmax_s\n");
    const int effects[] = { 0, 50, 90, 100, 101, 110, 150, 200 };
    for (int j = 0; j < 2; ++j)
    {
        Pool b = pool(j ? "reserve" : "fit");
        for (int width = 2; width <= 8; width += 6)
        {
            const int hits[] = { 1, 8, 8 * width };
            for (int k = 0; k < BUSTER_COUNT(hits); ++k)
            {
                for (int e = 0; e < BUSTER_COUNT(effects); ++e)
                {
                    if ((!e && k) || (k == 1 && e != 1 && e != 4 && e != 6) || (!j && e && e != 4 && e != 6))
                    {
                        continue;
                    }
                    int hit = hits[k];
                    int effect = effects[e];
                    current_runs(f, &b, width, hit, effect);
                    sequential_runs(f, &b, width, hit, effect, 0, 0);
                    if (k == 0 || e == 3)
                    {
                        sequential_runs(f, &b, width, hit, effect, 1, 0);
                        sequential_runs(f, &b, width, hit, effect, 0, 1);
                    }
                }
            }
        }
    }
    fclose(f);
}
