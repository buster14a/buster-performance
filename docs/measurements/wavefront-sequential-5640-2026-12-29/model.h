// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exact enumeration under the empirical whole-history model. No latent
// round is filled in. Every simulated retry gets two new, complete draws.
static const int bp[] = { -50, 0, 25, 50, 75, 90, 99, 100, 101, 105, 110, 125, 150, 200, 300 };

static Path draw4(const Pool *b, int c, int index)
{
    const Cell *a = &b->s[index / 16]->cells[c + 8 * (index / 2 % 8)];
    require(a->n == 25 && !b->genuine, "need uncensored block");
    return balanced(a, 2, 0, index % 2);
}

static View combine(Path a)
{
    View v = { 0 };
    for (int n = 13; n <= 25; ++n)
    {
        for (int side = 0; side < 2; ++side)
        {
            v.x[n][side] = total(a, n, side);
        }
    }
    return v;
}

static Rates baseline(const Pool *b, int c, double theta)
{
    int n = 16 * b->size;
    View blocks[256];
    require(n <= BUSTER_COUNT(blocks), "block limit");
    double first = 0, exact = 0;
    int hit = 0;
    for (int i = 0; i < n; ++i)
    {
        Path path = draw4(b, c, i);
        blocks[i] = combine(path);
        Decision d = decide(path, theta, 0, 25);
        hit += d.over;
        first += d.today_s;
        exact += d.exact_s;
    }
    double retry = 0, shorter = 0;
    int over = 0;
    for (int i = 0; hit && i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            Path path = { .a = &blocks[i], .b = &blocks[j] };
            Decision d = decide(path, theta, 1, 25);
            over += d.over;
            retry += d.today_s;
            shorter += d.exact_s;
        }
    }
    double q = (double)hit / n;
    double a = q * over / (n * n);
    return (Rates){
        .pass = 1 - a,
        .alarm = a,
        .count = 1 + q,
        .seconds = first / n + overhead[c] + q * (retry / (n * n) + overhead[c]),
        .exact_s = exact / n + overhead[c] + q * (shorter / (n * n) + overhead[c]),
        .retry = q
    };
}

static double percent(int basis_points)
{
    return 1 + basis_points * .0001;
}

static void scenarios(const Pool *b, const Plan *p, FILE *cells, FILE *families)
{
    int complete = !strcmp(b->name, "fit") || !strcmp(b->name, "test") || !strcmp(b->name, "variant") || !strcmp(b->name, "reserve");
    int width = p->family / 8;
    Rates zero[4][8] = { 0 }, shifted[4][8] = { 0 };
    const char *methods[] = { "sign", "today", "exact", "local", "uniform" };
    for (int row = -1; row < BUSTER_COUNT(bp); ++row)
    {
        int effect = row < 0 ? 0 : bp[row];
        for (int c = 0; c < width; ++c)
        {
            shifted[0][c] = sign_cell(b, p, c, percent(effect), 1, 1);
            if (local[c].cap && uniform.cap)
            {
                shifted[2][c] = sign_cell(b, &local[c], c, percent(effect), 1, 1);
                shifted[3][c] = sign_cell(b, &uniform, c, percent(effect), 1, 1);
            }
            if (complete)
            {
                shifted[1][c] = baseline(b, c, percent(effect));
            }
        }
        if (row < 0)
        {
            memcpy(zero, shifted, sizeof(zero));
            continue;
        }
        for (int m = 0; m < (uniform.cap ? 5 : 3); ++m)
        {
            if (!complete && (m == 1 || m == 2))
            {
                continue;
            }
            int k = m <= 1 ? m : m - 1;
            for (int c = 0; c < width; ++c)
            {
                Rates r = shifted[k][c];
                fprintf(cells, "%s\t%d\t%s\t%s\t%d\t%.10g\t%.10g\t%.10g\t%.8f\t%.8f\t%.8f\n",
                        b->name, p->family, methods[m], names[c], effect, r.pass, r.alarm, fmax(0, 1 - r.pass - r.alarm),
                        r.count, m == 2 ? r.exact_s : r.seconds, r.retry);
            }
            // One or eight affected placements of a named corpus, or all cells.
            for (int scenario = 0; scenario <= 2 * width; ++scenario)
            {
                int all = scenario == 2 * width;
                int affected = all ? p->family : scenario % 2 ? 8 : 1;
                double pass = 1, quiet = 1, missed = 1, no_false_alarm = 1;
                double blocks = 0, cost = 0, retries = 0;
                for (int c = 0; c < width; ++c)
                {
                    for (int j = 0; j < 8; ++j)
                    {
                        int hit = all || (c == scenario / 2 && j < affected);
                        Rates r = hit ? shifted[k][c] : zero[k][c];
                        pass *= r.pass;
                        quiet *= 1 - r.alarm;
                        if (hit && effect > 100)
                        {
                            missed *= 1 - r.alarm;
                        }
                        else
                        {
                            no_false_alarm *= 1 - r.alarm;
                        }
                        blocks += r.count;
                        retries += r.retry;
                        cost += m == 2 ? r.exact_s : r.seconds;
                    }
                }
                fprintf(families, "%s\t%d\t%s\t%s\t%d\t%d\t%.10g\t%.10g\t%.10g\t%.10g\t%.10g\t%.10g\t%.6f\t%.6f\t%.6f\n",
                        b->name, p->family, methods[m], all ? "all" : names[scenario / 2], affected, effect,
                        pass, 1 - quiet, fmax(0, quiet - pass), effect > 100 ? pass : 0, 1 - no_false_alarm, 1 - missed, cost, blocks, retries);
            }
        }
    }
}

static void robustness(FILE *f, Pool b, Plan p, const char *id, double bias, double scale)
{
    double clean = 1, power = 1, two = 1, false_pass = 0, no_alarm = 1, cost = 0;
    for (int c = 0; c < p.family / 8; ++c)
    {
        Rates r = sign_cell(&b, &p, c, 1, bias, scale);
        Rates edge = sign_cell(&b, &p, c, 1.01, bias, scale);
        clean *= pow(r.pass, 8);
        cost += 8 * r.seconds;
        power = fmin(power, sign_cell(&b, &p, c, 1.015, bias, scale).alarm);
        two = fmin(two, sign_cell(&b, &p, c, 1.02, bias, scale).alarm);
        false_pass = fmax(false_pass, sign_cell(&b, &p, c, 1.0101, bias, scale).pass);
        no_alarm *= pow(1 - edge.alarm, 8);
    }
    fprintf(f, "%s\t%d\t%s\t%.5f\t%.2f\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\t%.5f\n",
            b.name, p.family, id, bias, scale, clean, power, two, false_pass, 1 - no_alarm, cost);
}

static void analyze(Plan chosen)
{
    FILE *f = open_file("tables/rates.tsv", "w");
    FILE *h = open_file("tables/sensitivity.tsv", "w");
    FILE *cuts = open_file("tables/boundary.tsv", "w");
    fprintf(f, "pool\tK\tmethod\tcorpus\tbp\tpass\talarm\topen\tblocks\tcell_s\tretries\n");
    fprintf(h, "pool\tK\tomit\tbias\tscale\tclean_pass\tmin_detect_1.5\tmin_detect_2\tmax_cell_pass_1.01pct\tall_edge_alarm\tclean_cell_s\n");
    fprintf(cuts, "K\tn\tmax_not_below_for_pass\tmax_not_above_for_alarm\tpass_by_n_at_edge\talarm_by_n_at_edge\n");
    const char *group[] = { "fit", "test", "variant", "recent", "AA", "AApair", "AAopt", "reserve" };
    for (int family = 16; family <= 64; family += 48)
    {
        FILE *g = open_file(family == 16 ? "tables/pair.tsv" : "tables/family.tsv", "w");
        fprintf(g, "pool\tK\tmethod\tcorpus\thit_cells\tbp\tpass\talarm\topen\tfalse_pass\tfalse_alarm\tdetect\tcell_s\tblocks\tretries\n");
        Plan p = plan(chosen.copies, chosen.rounds, chosen.cap, chosen.rho, family);
        for (int n = 1; n <= p.cap; ++n)
        {
            Plan prefix = plan(p.copies, p.rounds, n, p.rho, family);
            Rates edge = absorb(&prefix, .5, .5);
            fprintf(cuts, "%d\t%d\t%d\t%d\t%.12g\t%.12g\n", family, n, p.pass[n], p.alarm[n], edge.pass, edge.alarm);
        }
        for (int i = 0; i < BUSTER_COUNT(group); ++i)
        {
            Pool b = pool(group[i]);
            if (family == 64 && b.s[0]->count != 8)
            {
                continue;
            }
            scenarios(&b, &p, f, g);
            robustness(h, b, p, "-", 1, 1);
            if (!i && family == 64)
            {
                for (int j = 0; j < b.size; ++j)
                {
                    Pool left = b;
                    left.s[j] = left.s[--left.size];
                    robustness(h, left, p, b.s[j]->id, 1, 1);
                }
                const double bias[] = { .998, .999, 1.001, 1.002 };
                for (int j = 0; j < BUSTER_COUNT(bias); ++j)
                {
                    robustness(h, b, p, "-", bias[j], 1);
                }
                robustness(h, b, p, "-", 1, 1.5);
                robustness(h, b, p, "-", 1, 2);
            }
        }
        fclose(g);
    }
    fclose(cuts);
    fclose(f);
    fclose(h);
}
