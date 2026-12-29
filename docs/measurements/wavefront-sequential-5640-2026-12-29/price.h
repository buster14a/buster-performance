// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Price correction only. Keep all decisions and pools frozen. Apply the
// measured paired loader delta by corpus, check the resulting per-block
// residual against complete later logs and check the ranking on fit data.
static void price_check(void)
{
    source = "price";
    FILE *f = open_file("loader", "r");
    char line[512];
    require(fgets(line, sizeof(line), f) != NULL, "loader header");
    double prior[8];
    memcpy(prior, overhead, sizeof(prior));
    for (int i = 0; i < 64; ++i)
    {
        int position;
        char name[64], order[4];
        long a, b;
        require(fgets(line, sizeof(line), f) &&
                sscanf(line, "%d %63s %3s %*s %*s %*s %ld %*s %*s %ld", &position, name, order, &a, &b) == 5 &&
                position == i / 8 && !strcmp(name, names[i % 8]) && (!strcmp(order, "AB") || !strcmp(order, "BA")),
                "loader pair");
        overhead[i % 8] -= (a - b) * 1e-9 / 8;
    }
    require(!fgets(line, sizeof(line), f), "extra loader data");
    fclose(f);
    f = open_file("recent-clocks", "r");
    FILE *out = open_file("tables/observed.tsv", "w");
    fprintf(out, "id\tcells\tholds\tinner_s\ttiming_s\tlaunch_s\tresidual_s\told_model_s\tnew_model_s\n");
    char id[17];
    double held, timed;
    int cells, holds, rows = 0;
    while (fscanf(f, "%16s %d %d %lf %lf", id, &cells, &holds, &held, &timed) == 5)
    {
        int i = 0;
        while (i < panel_count && strcmp(panels[i].id, id))
        {
            ++i;
        }
        require(i < panel_count && 8 * panels[i].count == cells && !panels[i].opt, "clock join");
        double old = 0, updated = 0, launch = 0;
        for (int j = 0; j < 64; ++j)
        {
            if (panels[i].mask & (1 << (j % 8)))
            {
                const Cell *a = &panels[i].cells[j];
                require(ratio(&a->ab, a->n) <= BUSTER_LIMIT, "clock retest");
                launch += (a->first + a->warm + a->samples) * 1e-9;
                old += prior[j % 8];
                updated += overhead[j % 8];
            }
        }
        fprintf(out, "%s\t%d\t%d\t%.2f\t%.2f\t%.6f\t%.6f\t%.6f\t%.6f\n",
                id, cells, holds, held, timed, launch, timed - launch, old, updated);
        ++rows;
    }
    require(rows == 17 && feof(f), "later logs");
    fclose(f);
    fclose(out);

    Pool fit = pool("fit");
    f = open_file("tables/second-grid.tsv", "r");
    require(fgets(line, sizeof(line), f) != NULL, "grid header");
    out = open_file("tables/prices.tsv", "w");
    fprintf(out, "corpus\told_setup_s\tnew_setup_s\tchosen_cell_s\tnext_best_cell_s\tqualifying\n");
    for (int c = 0; c < 8; ++c)
    {
        require(overhead[c] > 0, "nonpositive residual");
        const Plan *p = &local[c];
        double best = sign_cell(&fit, p, c, 1, 1, 1).seconds, alt = INFINITY;
        int count = 0;
        rewind(f);
        require(fgets(line, sizeof(line), f) != NULL, "header");
        while (fgets(line, sizeof(line), f))
        {
            char name[64];
            int copies, rounds, cap, eligible;
            double rho;
            require(sscanf(line, "%63s %d %d %d %lf %*s %*s %*s %d", name, &copies, &rounds, &cap, &rho, &eligible) == 6, "grid");
            if (eligible && !strcmp(name, names[c]))
            {
                ++count;
                if (p->copies != copies || p->rounds != rounds || p->cap != cap || p->rho != rho)
                {
                    Plan q = plan(copies, rounds, cap, rho, 64);
                    alt = fmin(alt, sign_cell(&fit, &q, c, 1, 1, 1).seconds);
                }
            }
        }
        require(count > 1 && best <= alt, "updated ranking");
        fprintf(out, "%s\t%.10f\t%.10f\t%.12f\t%.12f\t%d\n", names[c], prior[c], overhead[c], best, alt, count);
    }
    fclose(f);
    fclose(out);
    new_prices = 1;
    simulations();
}
