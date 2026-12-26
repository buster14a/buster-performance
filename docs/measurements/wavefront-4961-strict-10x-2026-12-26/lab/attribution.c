// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define main budget_main
#include "budget.c"
#undef main

enum { Stages = 10, Counters = 5, StageRounds = 9 };
static const char* const stage_name[] = {
    "read", "lex", "names", "expand", "structure", "file", "body", "encode", "elf", "rest"
};
static double share[Modes][Projects][Stages][Values];

static double add_ics[Modes][Projects][2];
static const char* const extra_labels[] = { "cy_repeat2_u", "ret_ops_u", "ic_from_l2_u", "ic_from_sys_u" };

static void read_fills(void)
{
    FILE* f = file_at("r", "tables/additional.tsv");
    char buf[8192];
    char* v[30];
    insist(fields(f, buf, v, 30) == 15, "extra measurements");
    int n = 0;
    while ((n = fields(f, buf, v, 30)))
    {
        insist(n == 15, "additional format");
        int m = 0;
        while (m < Modes && strcmp(mode[m], v[0]))
        {
            ++m;
        }
        insist(m < Modes, "additional mode");
        const int p = project(v[1]);
        for (int i = 0; i < 2; ++i)
        {
            if (!strcmp(v[2], extra_labels[2 + i]))
            {
                add_ics[m][p][i] = strtod(v[5], NULL);
            }
        }
    }
    fclose(f);
}

static void read_stage(FILE* out, const char* file, int m, int g, int reps)
{
    FILE* f = file_at("r", "data/%s.stages", file);
    char buf[8192];
    char* v[64];
    for (int p = 0; p < Projects; ++p)
    {
        if (!use(m, p))
        {
            continue;
        }
        double x[Stages][Counters][StageRounds] = { 0 };
        const Row* row = &rows[m][p];
        for (int r = 0; r < reps; ++r)
        {
            for (int u = 0; u < (m == Cold ? units[p] : 1); ++u)
            {
                const int n = fields(f, buf, v, 64);
                insist(n == 52 && !strcmp(v[0], "stage") && number(v[1]) + 1 == (unsigned)g, "stage line");
                for (int i = 0; i < Stages; ++i)
                {
                    for (int j = 0; j < Counters; ++j)
                    {
                        x[i][j][r] += (double)number(v[2 + i * Counters + j]);
                    }
                }
            }
        }
        for (int j = 1; j < Counters; ++j)
        {
            double total = 0.;
            double med[Stages];
            for (int i = 0; i < Stages; ++i)
            {
                med[i] = quantile(x[i][j], reps, .5);
                total += med[i];
            }
            const char* label = names[g][j - 1];
            double plain = row->group[g].mid[j - 1];
            if (g == Cost)
            {
                label = extra_labels[j - 1];
                plain = j == 1 ? row->group[Core].mid[0] :
                        j == 2 ? row->group[Cost].mid[3] : add_ics[m][p][j - 3];
                insist(plain > 0., "missing uninstrumented retire/fetch event");
            }
            for (int i = 0; i < Stages; ++i)
            {
                const double corr = total > 0. ? med[i] * plain / total : 0.;
                fprintf(out, "%s\t%s\t%s\t%s\t%d\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.5f\t%.7g\t%.7g\t%.7g\t%.7g\n",
                        mode[m], suite[p], label, stage_name[i], reps,
                        quantile(x[i][0], reps, .5), quantile(x[i][j], reps, .1), med[i], quantile(x[i][j], reps, .9),
                        total, plain, plain > 0. ? total / plain : 0., corr, corr / row->source, corr / row->w[Lex], corr / row->w[Pp]);
                if (g == Core)
                {
                    share[m][p][i][j - 1] = corr;
                }
            }
        }
    }
    insist(!fields(f, buf, v, 64), "extra stage line");
    fclose(f);
}

static void estimates(FILE* out, int m, int p)
{
    double (*s)[Values] = share[m][p];
    const Row* r = &rows[m][p];
    const double all = r->group[Cost].mid[0];
    const double user = r->group[Core].mid[0];
    printf("%-6s %-9s", mode[m], suite[p]);
    for (int i = 0; i < Stages; ++i)
    {
        printf(" %4.1f", 100. * s[i][0] / all);
    }
    puts("");
    // Cost of the *current* residual after deleting a whole region for
    // free. A sensitivity, not a simultaneous bottleneck sum or a forecast.
    static const char* const cuts[] = { "front", "names", "back", "body", "code", "structure", "kernel_only_cut", "file", "parse_and_lower", "lex", "expand", "all_compute" };
    static const unsigned masks[] = { 30, 4, 480, 64, 128, 16, 1024, 32, 112, 2, 8, 254 };
    for (unsigned k = 0; k < sizeof(masks) / sizeof(*masks); ++k)
    {
        double removed = (masks[k] & 1024u) ? all - user : 0.;
        double ins = 0.;
        double miss = 0.;
        for (int i = 0; i < Stages; ++i)
        {
            if ((masks[k] >> i) & 1u)
            {
                removed += s[i][0];
                ins += s[i][1];
                miss += s[i][3];
            }
        }
        fprintf(out, "%s\t%s\t%s\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.6f\t%.6f\t%.7g\n",
                mode[m], suite[p], cuts[k], removed / all, removed / 1e6, (all - removed) / 1e6,
                (all - removed) / r->source, (all - removed) / r->w[Pp], all / (all - removed),
                all / (all - removed * .5), all / (all - removed * .75), ins / r->w[Pp], miss / r->w[Pp]);
    }
}

int main(int argc, char** argv)
{
    FILE* out = file_at("w", "tables/stages.tsv");
    FILE* limits = file_at("w", "tables/deletion.tsv");
    fprintf(out, "mode\tproject\tevent\tstage\trounds\tswitches\tp10\tmedian\tp90\tinstrumented_total\tplain_total\tinst_to_plain\trescaled\tper_B\tper_lex\tper_pp\n");
    fprintf(limits, "mode\tproject\tcut\tfraction\tremoved_Mc\tresidual_Mc\tresidual_c_B\tresidual_c_pp\tinfinite_x\thalf_cost_x\tquarter_cost_x\tins_pp\tmiss_pp\n");
    puts("                              read  lex  ids   pp stru file body  enc  elf rest");
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
        samples(m);
        read_stage(out, mode[m], m, Core, m == Cold ? 5 : 9);
        for (int p = 0; p < Projects; ++p)
        {
            if (use(m, p))
            {
                estimates(limits, m, p);
            }
        }
    }
    read_stage(out, "2", Native, Fetch, 5);
    read_stage(out, "3", Native, Fill, 5);
    read_stage(out, "6", Native, Pipe, 5);
    if (argc == 2 && !strcmp(argv[1], "phases"))
    {
        read_fills();
        for (int m = 0; m < Modes; ++m)
        {
            for (int g = Cost; g <= Stall; ++g)
            {
                if (m == Native && (g == Fetch || g == Fill || g == Pipe))
                {
                    continue;
                }
                char stem[80];
                snprintf(stem, sizeof(stem), "phase.%s.%d", mode[m], g - 1);
                read_stage(out, stem, m, g, m == Cold ? 5 : 7);
            }
        }
    }
    else
    {
        insist(argc == 1, "use attribution [phases]");
    }
    insist(!fclose(out) && !fclose(limits), "stage tables");
    return 0;
}
