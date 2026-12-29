// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count absorbing sign paths. A boundary is the largest permitted number
// of dissenting blocks, -1 if a decision is still impossible.
#define BUSTER_CAP 40
typedef struct Plan Plan;
struct Plan
{
    int copies;
    int rounds;
    int cap;
    int family;
    double rho;
    int pass[BUSTER_CAP + 1];
    int alarm[BUSTER_CAP + 1];
};

static void boundary(int *cut, int cap, double rho, double alpha)
{
    double mass[BUSTER_CAP + 1] = { 1 };
    double spent = 0;
    cut[0] = -1;
    for (int n = 1; n <= cap; ++n)
    {
        for (int j = n; j >= 0; --j)
        {
            mass[j] = .5 * (mass[j] + (j ? mass[j - 1] : 0));
        }
        cut[n] = cut[n - 1];
        for (int j = cut[n] + 1; j <= n / 2 && (rho || n == cap); ++j)
        {
            if (spent + mass[j] > alpha * (1 - pow(rho, j + 1)))
            {
                break;
            }
            spent += mass[j];
            mass[j] = 0;
            cut[n] = j;
        }
    }
    require(spent <= alpha, "overspent tail");
}

static Plan plan(int copies, int rounds, int cap, double rho, int family)
{
    Plan p = { .copies = copies, .rounds = rounds, .cap = cap, .family = family, .rho = rho };
    boundary(p.pass, cap, rho, .05);
    boundary(p.alarm, cap, rho, .05 / family);
    return p;
}

enum Verdict
{
    MORE,
    PASS,
    ALARM,
    OPEN
};

static int classify(const Plan *p, int n, int below, int above)
{
    int result = MORE;
    if (n - below <= p->pass[n])
    {
        result = PASS;
    }
    else if (n - above <= p->alarm[n])
    {
        result = ALARM;
    }
    else if (n == p->cap || (p->rho && n - below > p->pass[p->cap] && n - above > p->alarm[p->cap]))
    {
        result = OPEN;
    }
    return result;
}

typedef struct Rates Rates;
struct Rates
{
    double pass;
    double alarm;
    double count;
    double seconds;
    double exact_s;
    double retry;
};

// Exact at a continuous fair boundary. In empirical models both one-sided
// comparisons count equality as dissent. Track ties too if an atom occurs.
static Rates absorb(const Plan *p, double below, double above)
{
    double mass[BUSTER_CAP + 1][BUSTER_CAP + 1] = { { 1 } };
    double tie = fmax(0, 1 - below - above);
    Rates r = { 0 };
    for (int n = 1; n <= p->cap; ++n)
    {
        for (int j = n; j >= 0; --j)
        {
            for (int t = tie > 1e-14 ? n - j : 0; t >= 0; --t)
            {
                double m = above * mass[j][t] + (j ? below * mass[j - 1][t] : 0) + (t ? tie * mass[j][t - 1] : 0);
                int verdict = classify(p, n, j, n - j - t);
                r.count += m;
                r.pass += verdict == PASS ? m : 0;
                r.alarm += verdict == ALARM ? m : 0;
                mass[j][t] = verdict == MORE ? m : 0;
            }
        }
    }
    return r;
}

typedef struct Pool Pool;
struct Pool
{
    const char *name;
    int size;
    const Panel *s[32];
    int genuine;
};

static Pool pool(const char *name)
{
    Pool b = { .name = name };
    for (int i = 0; i < panel_count; ++i)
    {
        if (!strcmp(panels[i].group, name))
        {
            require(b.size < BUSTER_COUNT(b.s), "pool limit");
            b.s[b.size++] = &panels[i];
            b.genuine = panels[i].equal;
        }
    }
    require(b.size, "empty pool");
    return b;
}

static Path balanced(const Cell *a, int copies, int arm, int flip)
{
    return (Path){ .a = &a->split[arm], .b = copies == 2 ? &a->split[1 - arm] : NULL, .flip = flip, .flip_b = flip };
}

typedef struct Trial Trial;
struct Trial
{
    double ratio;
    double launch;
};

static Trial trial(const Cell *a, int genuine, const Plan *p, int arm, int flip, double theta)
{
    int k = p->rounds;
    require(k <= a->n, "censored prefix");
    double sec[2] = { 0 };
    double t[2] = { 0 };
    if (genuine)
    {
        // Real original ABBA order. Use either consecutive quartet for C=1.
        for (int j = 0; j < p->copies; ++j)
        {
            for (int side = 0; side < 2; ++side)
            {
                Sum s = a->quartet[(arm + j) % 2].x[k][side ^ flip];
                t[side] += s.mid;
                sec[side] += s.sec;
            }
        }
    }
    else
    {
        Path path = balanced(a, p->copies, arm, flip);
        for (int side = 0; side < 2; ++side)
        {
            Sum s = total(path, k, side);
            t[side] = s.mid;
            sec[side] = s.sec;
        }
    }
    return (Trial){ .ratio = theta * t[1] / t[0], .launch = sec[0] + theta * sec[1] };
}

static Rates estimate(const Pool *b, const Plan *p, int c, double theta, double bias, double scale, int pad)
{
    int below = 0;
    int above = 0;
    int count = 0;
    double cost = 0;
    for (int i = 0; i < b->size; ++i)
    {
        require(b->s[i]->mask & (1 << c), "wrong panel");
        for (int j = pad < 0 ? 0 : pad; j < (pad < 0 ? 8 : pad + 1); ++j)
        {
            const Cell *a = &b->s[i]->cells[8 * j + c];
            for (int arm = 0; arm < 3 - p->copies; ++arm)
            {
                for (int flip = 0; flip < 2; ++flip)
                {
                    Trial x = trial(a, b->genuine, p, arm, flip, theta);
                    double y = bias == 1 && scale == 1 ? x.ratio : bias * theta * pow(x.ratio / theta, scale);
                    below += y < BUSTER_LIMIT;
                    above += y > BUSTER_LIMIT;
                    cost += x.launch;
                    ++count;
                }
            }
        }
    }
    Rates r = absorb(p, (double)below / count, (double)above / count);
    r.seconds = r.count * (cost / count + overhead[c]);
    return r;
}

static Rates sign_cell(const Pool *b, const Plan *p, int c, double theta, double bias, double scale)
{
    return estimate(b, p, c, theta, bias, scale, -1);
}

typedef struct Score Score;
struct Score
{
    double clean;
    double power;
    double two;
    double cost;
    int eligible;
};

static Score score(const Pool *b, const Plan *p)
{
    Score s = { .clean = 1, .power = 1, .two = 1 };
    for (int c = 0; c < p->family / 8; ++c)
    {
        Rates r = sign_cell(b, p, c, 1, 1, 1);
        s.cost += 8 * r.seconds;
        s.clean *= pow(r.pass, 8);
        s.power = fmin(s.power, sign_cell(b, p, c, 1.015, 1, 1).alarm);
        s.two = fmin(s.two, sign_cell(b, p, c, 1.02, 1, 1).alarm);
    }
    s.eligible = s.clean >= .90 && s.power >= .80;
    return s;
}

static Plan local[8];
static Plan uniform;

static void second_search(const Plan *p, const Pool *b, FILE *out, double *best)
{
    double cost = 0;
    int ok = 1;
    for (int c = 0; c < 8; ++c)
    {
        double pass = 1, power = 1;
        double seconds = 0;
        for (int i = 0; i < 5; ++i)
        {
            Rates r = sign_cell(&b[i], p, c, 1, 1, 1);
            pass = fmin(pass, r.pass);
            power = fmin(power, sign_cell(&b[i], p, c, 1.015, 1, 1).alarm);
            if (!i)
            {
                seconds = r.seconds;
            }
        }
        int meets = pass >= 1 - .10 / 64 && power >= .80;
        if (meets && (seconds < best[c] || (seconds == best[c] && p->cap < local[c].cap)))
        {
            best[c] = seconds;
            local[c] = *p;
        }
        fprintf(out, "%s\t%d\t%d\t%d\t%.1f\t%.9f\t%.9f\t%.8f\t%d\n",
                names[c], p->copies, p->rounds, p->cap, p->rho, pass, power, seconds, meets);
        cost += 8 * seconds;
        ok &= meets;
    }
    if (ok && (cost < best[8] || (cost == best[8] && p->cap < uniform.cap)))
    {
        best[8] = cost;
        uniform = *p;
    }
}

static Plan search(const Pool *fit)
{
    FILE *f = open_file("tables/grid.tsv", "w");
    FILE *extra = open_file("tables/second-grid.tsv", "w");
    fprintf(extra, "corpus\tcopies\trounds\tcap\trho\tmin_pass_zero\tmin_alarm_150\tcell_s\teligible\n");
    Pool dev[] = { *fit, pool("test"), pool("variant"), pool("recent"), pool("AA") };
    double costs[9];
    for (int i = 0; i < 9; ++i)
    {
        costs[i] = INFINITY;
    }
    fprintf(f, "copies_per_label\trounds\tcap\trho\tpass_at_edge\talarm_bound\tclean_pass\tmin_detect_1.5\tmin_detect_2\tclean_cell_s\tqualifies\n");
    const int rounds[] = { 1, 3, 5, 7, 9, 13 };
    const int cap[] = { 11, 16, 21, 26, 32, 40 };
    const double rho[] = { 0, .3, .5, .7 };
    double best = INFINITY;
    Plan chosen = { 0 };
    for (int copies = 1; copies <= 2; ++copies)
    {
        for (int k = 0; k < BUSTER_COUNT(rounds); ++k)
        {
            for (int n = 0; n < BUSTER_COUNT(cap); ++n)
            {
                for (int j = 0; j < BUSTER_COUNT(rho); ++j)
                {
                    Plan p = plan(copies, rounds[k], cap[n], rho[j], 64);
                    Rates r = absorb(&p, .5, .5);
                    require(r.pass <= .05 && 64 * r.alarm <= .05, "boundary error");
                    Score s = score(fit, &p);
                    second_search(&p, dev, extra, costs);
                    fprintf(f, "%d\t%d\t%d\t%.1f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.5f\t%d\n",
                            copies, rounds[k], cap[n], rho[j], r.pass, 64 * r.alarm, s.clean, s.power, s.two, s.cost, s.eligible);
                    if (s.eligible && (s.cost < best || (s.cost == best && p.cap < chosen.cap)))
                    {
                        best = s.cost;
                        chosen = p;
                    }
                }
            }
        }
    }
    fclose(f);
    fclose(extra);
    for (int c = 0; c < 9; ++c)
    {
        Plan p = c == 8 ? uniform : local[c];
        printf("%s %d %d %d %.1f %.5f\n", c == 8 ? "uniform" : names[c], p.copies, p.rounds, p.cap, p.rho, costs[c]);
    }
    require(chosen.cap > 0, "no qualifying candidate");
    return chosen;
}
