// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Off-contest conventional single-pass compiler. Its processed bytes, tokens,
// code quality, output and accepted language differ from the stock compiler.
#define main budget_main
#include "budget.c"
#undef main

static void contrast(FILE* out, int m)
{
    FILE* f = file_at("r", "data/tcc.%s", mode[m]);
    int n;
    char buf[8192];
    char* v[30];
    Series t[Projects][5] = { 0 };
    uint64_t sizes[Projects] = { 0 };
    while ((n = fields(f, buf, v, 30)))
    {
        if (n > 1)
        {
            const int p = project(v[2]);
            const Row* r = &rows[m][p];
            if (!strcmp(v[0], "files"))
            {
                insist(n == 8 && number(v[4]) == (unsigned)units[p] && number(v[5]) == r->top, "tcc result list");
                sizes[p] = number(v[6]);
            }
            else
            {
                const int g = group_index(v, n);
                insist(g <= Fill && number(v[6]) == (unsigned)(m == Cold ? units[p] : 1), "tcc group");
                consume(&t[p][g], v, g);
            }
        }
    }
    fclose(f);
    int observed = 0;
    for (int p = 0; p < Projects; ++p)
    {
        if (sizes[p])
        {
            ++observed;
            const Row* r = &rows[m][p];
            const Series* s = t[p];
            for (int g = Time; g <= (m == Cold ? Cost : Fill); ++g)
            {
                insist(s[g].n == (m == Cold ? 5 : 7), "tcc rounds");
                midpoints(&t[p][g]);
            }
            const double cy = s[Cost].mid[0];
            const double ns = s[Time].mid[0];
            fprintf(out, "%s\t%s\t%d\t%lu\t%lu\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f"
                         "\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.0f\t%.0f\n",
                    mode[m], suite[p], s[Time].n, r->w[Bytes], sizes[p], r->group[Time].mid[0] / 1e6,
                    ns / 1e6, ns / r->group[Time].mid[0], cy / 1e6, cy / r->top, cy / r->source,
                    cy / r->w[Lex], cy / r->w[Pp], s[Core].mid[1] / r->w[Pp],
                    s[Core].mid[2] / r->w[Pp], s[Core].mid[3] / r->w[Pp], s[Cost].mid[1] / cy,
                    sizes[p] / ns, s[Time].mid[1], s[Time].mid[2]);
        }
    }
    insist(observed == (m == Cold ? 2 : 4), "tcc gates");
}

int main(void)
{
    FILE* out = file_at("w", "tables/tcc.tsv");
    fprintf(out, "mode\tproject\tn\tbase_B\ttcc_B\tbase_ms\ttcc_ms\ttcc_div_base\tMcycles\tc_topB"
                 "\tc_refB\tc_reflex\tc_refpp\tins_refpp\tbr_refpp\tmiss_refpp\tkernel_fraction\tGBs\tfaults\tpeak_KiB\n");
    for (int m = Native; m < Modes; ++m)
    {
        inventory(m);
        samples(m);
        if (m != Strict)
        {
            contrast(out, m);
        }
    }
    insist(!fclose(out), "tcc reference table");
    return 0;
}
