// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Sensitivity to the five reserved sweeps. Enumerate the 126 multinomial
// compositions of five intact draws. Do not resample individual rounds.
#define BUSTER_RESAMPLES 3125

static void schedule(void)
{
    FILE *f = open_file("tables/rule.tsv", "w");
    fprintf(f, "corpus\tcopies_per_label\trounds\tcap\trho\tpass_at_edge\talarm_at_edge\tpass_min_n_by_dissent\talarm_min_n_by_dissent\n");
    double total = 0;
    for (int c = 0; c < 8; ++c)
    {
        const Plan *p = &local[c];
        Rates r = absorb(p, .5, .5);
        total += 8 * r.alarm;
        require(r.pass <= .05 && r.alarm <= .05 / 64, "invalid schedule");
        fprintf(f, "%s\t%d\t%d\t%d\t%.1f\t%.12g\t%.12g", names[c], p->copies, p->rounds, p->cap, p->rho, r.pass, r.alarm);
        for (int j = 0; j < 2; ++j)
        {
            const int *x = j ? p->alarm : p->pass;
            for (int n = 1; n <= p->cap; ++n)
            {
                if (x[n] > x[n - 1])
                {
                    require(x[n] == x[n - 1] + 1, "boundary skipped a dissent");
                    fprintf(f, "%c%d", x[n] ? ',' : '\t', n);
                }
            }
        }
        fputc('\n', f);
    }
    printf("family alarm bound %.10f\n", total);
    fclose(f);
}

static void intervals(const Pool *b)
{
    FILE *f = open_file("tables/panels.tsv", "w");
    fprintf(f, "corpus\tmethod\tbp\tmetric\tp025\tp50\tp975\n");
    require(b->size == 5, "reserve size");
    const int effects[] = { 0, 90, 101, 150 };
    const char *metric[] = { "pass", "alarm", "cell_s" };
    for (int c = 0; c < 8; ++c)
    {
        for (int j = 0; j < BUSTER_COUNT(effects); ++j)
        {
            double theta = percent(effects[j]);
            double a[2][3][BUSTER_RESAMPLES];
            int t = 0;
            for (int i = 0; i < BUSTER_RESAMPLES; ++i)
            {
                int k = i, prev = -1;
                Pool sample = *b;
                int sorted = 1;
                int weight = 120, run = 1;
                for (int m = 0; m < 5; ++m)
                {
                    int digit = k % 5;
                    sorted &= digit >= prev;
                    run = digit == prev ? run + 1 : 1;
                    weight /= run;
                    prev = digit;
                    sample.s[m] = b->s[digit];
                    k /= 5;
                }
                if (sorted)
                {
                    const Rates r[] = { baseline(&sample, c, theta), sign_cell(&sample, &local[c], c, theta, 1, 1) };
                    require(t + weight <= BUSTER_RESAMPLES, "multinomial weight");
                    for (int n = 0; n < weight; ++n)
                    {
                        for (int m = 0; m < 2; ++m)
                        {
                            a[m][0][t] = r[m].pass;
                            a[m][1][t] = r[m].alarm;
                            a[m][2][t] = r[m].seconds;
                        }
                        ++t;
                    }
                }
            }
            require(t == BUSTER_RESAMPLES, "resampling mass");
            for (int m = 0; m < 2; ++m)
            {
                for (int s = 0; s < 3; ++s)
                {
                    double *x = a[m][s];
                    qsort(x, t, sizeof(double), rank_cost);
                    fprintf(f, "%s\t%s\t%d\t%s\t%.10g\t%.10g\t%.10g\n",
                            names[c], m ? "local" : "today", effects[j], metric[s], x[t / 40], x[t / 2], x[t * 39 / 40]);
                }
            }
        }
    }
    fclose(f);
}

static void stress(const Pool *b)
{
    FILE *f = open_file("tables/stress.tsv", "w");
    fprintf(f, "corpus\tpad\tbias\tnoise_multiplier\tpass_zero\talarm_0.9\tpass_1.01\talarm_1.5\talarm_2\n");
    for (int c = 0; c < 8; ++c)
    {
        for (int pad = -1; pad < 8; ++pad)
        {
            const double shift[] = { 1, .999, 1.001, 1, 1 };
            const double stretch[] = { 1, 1, 1, 1.5, 2 };
            for (int j = 0; j < (pad < 0 ? 5 : 1); ++j)
            {
                const int effect[] = { 0, 90, 101, 150, 200 };
                fprintf(f, "%s\t%d\t%.4f\t%.1f", names[c], pad < 0 ? -1 : 528 * pad, shift[j], stretch[j]);
                for (int m = 0; m < BUSTER_COUNT(effect); ++m)
                {
                    Rates r = estimate(b, &local[c], c, percent(effect[m]), shift[j], stretch[j], pad);
                    fprintf(f, "\t%.10g", m == 0 || m == 2 ? r.pass : r.alarm);
                }
                fputc('\n', f);
            }
        }
    }
    fclose(f);
}

// On each genuine cc A/A receipt bound the *first* screen under a scaled
// alternative, holding the realized timings fixed. Do not invent missing tails.
static void censoring(void)
{
    FILE *f = open_file("tables/controls.tsv", "w");
    fprintf(f, "id\tcorpus\tbp\tforced_under\tforced_retry\tunknown\traw_AA_outside\tavg_launch_s\n");
    for (int i = 0; i < panel_count; ++i)
    {
        Panel *p = &panels[i];
        if (!p->equal || p->opt)
        {
            continue;
        }
        for (int c = 0; c < p->count; ++c)
        {
            for (int j = 0; j < BUSTER_COUNT(bp); ++j)
            {
                int under = 0, retry = 0, noisy = 0;
                double cost = 0;
                for (int pad = 0; pad < 8; ++pad)
                {
                    const Cell *a = &p->cells[8 * pad + c];
                    const Sum *s = a->ab.x[a->n];
                    double theta = percent(bp[j]);
                    under += theta * s[1].high <= BUSTER_LIMIT * s[0].low;
                    retry += theta * s[1].low > BUSTER_LIMIT * s[0].high;
                    noisy += a->control > BUSTER_LIMIT || a->control < 1 / BUSTER_LIMIT;
                    cost += (s[0].sec + s[1].sec) / (8 * (24 + 16 * a->n));
                }
                fprintf(f, "%s\t%s\t%d\t%d\t%d\t%d\t%d\t%.9f\n", p->id, names[c], bp[j], under, retry, 8 - under - retry, noisy, cost);
            }
        }
    }
    fclose(f);
}
