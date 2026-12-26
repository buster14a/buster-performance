// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Sensitivity if the named domain as a whole changes cost. The bounded
// implementations generally touch only a subset. Never add nested rows.
#define main budget_main
#include "budget.c"
#undef main

enum Domain { Input = 1, Lexical = 2, Name = 4, Expand = 8, Structure = 16, File = 32,
              BodyWalk = 64, Encode = 128, Object = 256, Other = 512, Kernel = 1024 };
enum { AllUser = Kernel - 1, All = Kernel + AllUser };
static const char* const stages[] = {
    "read", "lex", "names", "expand", "structure", "file", "body", "encode", "elf", "rest"
};
static double parts[Modes][Projects][11];
typedef struct Plan Plan;
struct Plan
{
    const char* name;
    int mask;
};
static const Plan plans[] = {
    { "rank", Name },
    { "quotient", Name },
    { "feed", Lexical | Name },
    { "guard", Lexical | Expand },
    { "ledger", Lexical | Expand },
    { "defer", Lexical | Expand },
    { "ordinal", Lexical | Expand },
    { "catalog", Lexical | Name | Expand },
    { "pending", Lexical | Name | Expand },
    { "atlas", Name | Expand | File | BodyWalk | Other | Kernel },
    { "hinge", Structure | Other | Kernel },
    { "weave", Structure | Other | Kernel },
    { "berth", Input | Other | Kernel },
    { "circuit", BodyWalk },
    { "stripe", BodyWalk },
    { "frames", BodyWalk },
    { "descent", BodyWalk },
    { "plane", Structure | BodyWalk },
    { "packet", BodyWalk | File | Encode },
    { "words", Encode },
    { "initialization", Other | Kernel },
    { "IO", Input | Object | Kernel },
    { "relay", Lexical | Name | Expand | Structure | File | BodyWalk | Encode | Other | Kernel },
    { "front", Lexical | Name | Expand | Structure },
    { "all_semantics", Structure | File | BodyWalk },
    { "whole_back", File | BodyWalk | Encode | Object },
    { "all_compute", Lexical | Name | Expand | Structure | File | BodyWalk | Encode },
    { "kernel", Kernel },
    { "user", AllUser },
    { "whole", All }
};

static void read_parts(void)
{
    FILE* f = file_at("r", "tables/stages.tsv");
    char b[8192], *v[24];
    while (fields(f, b, v, 24))
    {
        if (!strcmp(v[2], "cy_u"))
        {
            int m = 0;
            while (m < Modes && strcmp(mode[m], v[0]))
            {
                ++m;
            }
            int k = 0;
            while (k < 10 && strcmp(stages[k], v[3]))
            {
                ++k;
            }
            insist(m < Modes && k < 10, "stage key");
            parts[m][project(v[1])][k] = strtod(v[12], NULL);
        }
    }
    fclose(f);
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
        samples(m);
        for (int p = 0; p < Projects; ++p)
        {
            if (use(m, p))
            {
                double sum = 0;
                for (int k = 0; k < 10; ++k)
                {
                    sum += parts[m][p][k];
                }
                const Series* s = rows[m][p].group;
                insist(fabs(1. - sum / s[Core].mid[0]) < .00001, "stage sum");
                // Use the residual so the model closes exactly instead of
                // adding independently sampled medians of both fractions.
                parts[m][p][10] = s[Cost].mid[0] - sum;
            }
        }
    }
}

static void simulate(FILE* f, FILE* g, int m, const Plan* plan, double retained)
{
    double before = 0., after = 0., gain = 0., slow = 1e9, best = 0.;
    int worst = 0;
    for (int p = 0; p < Projects; ++p)
    {
        const int run = use(m, p) ? m : Native;
        const Row* r = &rows[run][p];
        const Row* fixed = &rows[units[p] > 1 ? Cold : Native][p];
        const Series* s = r->group;
        const double cy = s[Cost].mid[0];
        double changed = 0.;
        for (int i = 0; i < 11; ++i)
        {
            if (plan->mask & (1 << i))
            {
                changed += parts[run][p][i];
            }
        }
        const double target = cy - changed * (1. - retained);
        const double x = cy / target;
        const double ms = s[Time].mid[0] / 1e6;
        before += ms;
        after += ms / x;
        gain += log(x);
        if (x < slow)
        {
            worst = p;
            slow = x;
        }
        best = fmax(best, x);
        if (run == m)
        {
            fprintf(f, "%s\t%s\t%s\t%d\t%.4g\t%.7f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n",
                    mode[m], suite[p], plan->name, plan->mask, retained, changed / cy, cy / 1e6, target / 1e6,
                    target / r->source, target / r->w[Lex], target / r->w[Pp], target / fixed->source, target / fixed->w[Pp],
                    ms / x, x, changed > .9 * cy ? changed / (changed - .9 * cy) : -1.);
        }
    }
    fprintf(g, "%s\t%s\t%.4g\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%s\n",
            mode[m], plan->name, retained, before, after, before / after, exp(gain / Projects), slow, best, suite[worst]);
}

#ifndef BUSTER_PHASE_REPORT
int main(void)
{
    read_parts();
    FILE* f = file_at("w", "tables/domains.tsv");
    FILE* g = file_at("w", "tables/domain_totals.tsv");
    fprintf(f, "mode\tproject\tdesign\tmask\tcost_left\tshare\tbase_Mcy\tmodel_Mcy\tc_B\tc_lex\tc_pp\tc_fixed_B\tc_fixed_pp\tms\tx\tlocal_x_needed_for_10\n");
    fprintf(g, "mode\tdesign\tcost_left\tbase_ms\tmodel_ms\ttotal_x\tgeomean_x\tslowest_x\tfastest_x\tweakest\n");
    const double fractions[] = { .9, .75, .5, .25, 0. };
    for (int m = 0; m < Modes; ++m)
    {
        for (unsigned j = 0; j < sizeof(plans) / sizeof(*plans); ++j)
        {
            for (unsigned k = 0; k < sizeof(fractions) / sizeof(*fractions); ++k)
            {
                if (fractions[k] != 0. || plans[j].mask != All)
                {
                    simulate(f, g, m, &plans[j], fractions[k]);
                }
            }
        }
    }
    insist(!fclose(f) && !fclose(g), "output");
    return 0;
}
#endif
