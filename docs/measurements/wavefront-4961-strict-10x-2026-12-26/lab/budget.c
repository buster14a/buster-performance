// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run from the evidence root, data/ for inputs and tables/ for outputs.
#include "read.h"

enum { Native, Strict, Cold, Modes };
static const char* const mode[] = { "batch", "strict", "cold" };
static const char* const names[Groups][Values] = {
    { "ns", "faults", "rss_kiB", NULL },
    { "cy_u", "ins_u", "br_u", "misp_u" },
    { "cy_all", "cy_k", "ins_k", "ret_ops_u" },
    { "ic_miss_u", "oc_miss_u", "dec_disp_u", "oc_disp_u" },
    { "dc_fill_u", "demand_u", "prefetch_u", "dtlb1_miss_u" },
    { "dc_local_l2_u", "dc_ccx_u", "dc_dram_io_u", "demand_dram_io_u" },
    { "dc_l2_req_u", "dc_l2_hit_u", "l2_fill_u", "dtlb_walk_u" },
    { "ld_disp_u", "st_disp_u", "ldst_disp_u", "disp_u" },
    { "empty_fe_u", "empty_be_u", "mask08_u", "cy_repeat_u" },
    { "br_k", "misp_k", "dc_fill_k", "dc_dram_io_k" },
};

enum { Headers, Included, Mapped, Lex, Pp, Tiles, Overlap, Packs, Literals, Body, Functions, MaxBody,
       Mops, Text, Bytes, TotalLex, Ident, Symbols, Relocs, TileSize, EngineSize, Counts };

typedef struct Row Row;
struct Row
{
    uint64_t w[Counts];
    uint64_t top;
    uint64_t source;
    char sha[65];
    Series group[Groups];
};
static Row rows[Modes][Projects];

static bool use(int m, int p)
{
    return m == Native || units[p] > 1;
}

static void inventory(int m)
{
    FILE* tuples = file_at("r", "data/%s.work", mode[m]);
    FILE* hashes = file_at("r", "data/%s.hashes", mode[m]);
    char buf[8192];
    char* v[64];
    int n = 0;
    while ((n = fields(hashes, buf, v, 64)))
    {
        if (!strcmp(v[0], "files"))
        {
            insist(n == 8 && strlen(v[7]) == 64, "digest format");
            const int p = project(v[2]);
            Row* r = &rows[m][p];
            insist((int)number(v[4]) == units[p], "unit count");
            r->top = number(v[5]);
            r->w[Bytes] = number(v[6]);
            if (r->sha[0])
            {
                insist(!strcmp(r->sha, v[7]), "inventory changes an object");
            }
            else
            {
                strcpy(r->sha, v[7]);
            }
        }
    }
    fclose(hashes);
    for (int p = 0; p < Projects; ++p)
    {
        if (use(m, p))
        {
            Row* r = &rows[m][p];
            const uint64_t object_bytes = r->w[Bytes];
            r->w[Bytes] = 0u;
            insist(r->top && !strcmp(r->sha, rows[Native][p].sha), "different batch and singleton objects");
            for (int k = 0; k < units[p]; ++k)
            {
                n = fields(tuples, buf, v, 64);
                insist(n == Counts + 2 && !strcmp(v[0], "work"), "bad work row");
                for (int i = 0; i < Counts; ++i)
                {
                    uint64_t x = number(v[i + 2]);
                    if (i == MaxBody || i == TileSize || i == EngineSize)
                    {
                        if (r->w[i] < x)
                        {
                            r->w[i] = x;
                        }
                    }
                    else
                    {
                        r->w[i] += x;
                    }
                }
            }
            insist(object_bytes == r->w[Bytes], "serialized bytes vs fstat");
            r->source = r->top + r->w[Included];
            if (m == Cold)
            {
                insist(!memcmp(rows[Strict][p].w, r->w, sizeof(r->w)), "strict differs from singleton work");
            }
        }
    }
    insist(!fields(tuples, buf, v, 64), "extra work rows");
    fclose(tuples);
}

static void samples(int m)
{
    FILE* input = file_at("r", "data/%s.tsv", m == Native ? "main" : mode[m]);
    char buf[8192];
    char* v[64];
    int n;
    while ((n = fields(input, buf, v, 64)))
    {
        if (n > 1)
        {
            int p = project(v[2]);
            Row* r = &rows[m][p];
            if (!strcmp(v[0], "files"))
            {
                insist(n == 8 && (!strcmp(r->sha, v[7]) || !strcmp(suite[p], "lnk")) && number(v[6]) == r->w[Bytes], "sample digest");
            }
            else
            {
                int g = group_index(v, n);
                insist(number(v[6]) == (unsigned)(m == Cold ? units[p] : 1), "sample children");
                consume(&r->group[g], v, g);
            }
        }
    }
    fclose(input);
    for (int p = 0; p < Projects; ++p)
    {
        if (use(m, p))
        {
            Row* r = &rows[m][p];
            for (int k = 0; k < Groups; ++k)
            {
                insist(r->group[k].n >= 5 && r->group[k].n == r->group[0].n, "incomplete baseline");
                midpoints(&r->group[k]);
            }
        }
    }
}

static void report(FILE* table, FILE* metrics, FILE* costs, FILE* bounds, int m, int p)
{
    const Row* r = &rows[m][p];
    const Row* one = &rows[units[p] == 1 ? Native : Cold][p];
    const uint64_t* w = r->w;
    fprintf(table, "%s\t%s\t%d\t%lu\t%lu", mode[m], suite[p], units[p], r->top, r->source);
    for (int k = 0; k < Counts; ++k)
    {
        fprintf(table, "\t%lu", w[k]);
    }
    fprintf(table, "\t%lu\t%lu\t%lu\t%s\n", one->source, one->w[Lex], one->w[Pp], r->sha);
    for (int g = 0; g < Groups; ++g)
    {
        Series* s = &rows[m][p].group[g];
        for (int i = 0; i < Values && names[g][i]; ++i)
        {
            const double x = s->mid[i];
            fprintf(metrics, "%s\t%s\t%s\t%d\t%.1f\t%.1f\t%.1f\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\n",
                    mode[m], suite[p], names[g][i], s->n,
                    quantile(s->x[i], s->n, .1), x, quantile(s->x[i], s->n, .9),
                    x / r->top, x / r->source, x / w[Lex], x / w[Pp], x / w[Bytes],
                    x / one->source, x / one->w[Lex], x / one->w[Pp]);
        }
    }
    const Series* s = r->group;
    const double ns = s[Time].mid[0];
    const double all = s[Cost].mid[0];
    const double kern = s[Cost].mid[1];
    const double user = s[Core].mid[0];
    const double ins = s[Core].mid[1];
    const double br = s[Core].mid[2];
    const double miss = s[Core].mid[3];
    const double ops = s[Cost].mid[3];
    const double disp = s[Pipe].mid[3];
    const double budget = .1 * all;
    const double tok = w[Pp];
    const double fixed = one->w[Pp];
    fprintf(costs, "%s\t%s\t%.5f\t%.5f\t%.5f\t%.5f\t%.4f\t%.3f\t%.4f\t%.4f\t%.3f\t%.3f\t%.3f\t%.5f\t%.2f\t%.2f\t%.2f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\t%.3f\n",
            mode[m], suite[p], ns / 1e6, all / 1e6, user / 1e6, kern / 1e6, all / ns, 100. * kern / all,
            all / r->source, all / one->source, all / tok, all / fixed, ins / tok, ins / user,
            br / tok, miss / tok, miss * 100. / br,
            ops / tok, disp / tok, s[Stall].mid[0] / (8 * user), s[Stall].mid[1] / (8 * user),
            (s[Stall].mid[0] + s[Stall].mid[1] + disp) / (8 * user),
            (user + kern) / all, s[Fill].mid[0] * 64. / tok, s[Mem].mid[2] * 64. / tok,
            w[Bytes] / tok, w[Bytes] / ns, (double)one->source / ns, s[Time].mid[1], s[Time].mid[2]);
    // Independent resource constraints. None of these terms can be added
    // without an assumption about either overlap or serial time.
    fprintf(bounds, "%s\t%s\t%.6f\t%.6f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n",
            mode[m], suite[p], ns / 1e7, budget / 1e6, budget / r->source, budget / one->source,
            budget / w[Lex], budget / tok, budget / fixed, budget * 8 / tok, budget * 8 / fixed,
            ops / (8. * budget), kern / budget, miss / (budget / 20.), w[Bytes] / budget,
            one->source / budget, 10. * w[Bytes] / ns, 10. * one->source / ns,
            all / (kern + ops / 8.));
    printf("%-6s %-9s %9lu %8lu %8lu %7.2f ms %7.1f Mc %5.2f c/B %6.2f c/t %5.1f%% k %5.1f ops/t %4.1f target\n",
           mode[m], suite[p], r->source, w[Lex], w[Pp], ns / 1e6, all / 1e6, all / r->source, all / tok, 100 * kern / all, ops / tok, budget / tok);
}

int main(void)
{
    FILE* table = file_at("w", "tables/work.tsv");
    FILE* metrics = file_at("w", "tables/metrics.tsv");
    FILE* costs = file_at("w", "tables/costs.tsv");
    FILE* bounds = file_at("w", "tables/targets.tsv");
    fprintf(table, "mode\tproject\tunits\ttop_B\tentered_B\theaders\tinclude_B\tmapped_incl_B\tlex\tpp\ttiles\toverlap\tpacks\tpacked_literals\tbody\tfunctions\tmax_body\tmops\ttext_B\tobject_B\tlex_stats\tident_stats\tsymbols\trelocs\ttile_B\tengine_B\tfixed_B\tfixed_lex\tfixed_pp\tdigest\n");
    fprintf(metrics, "mode\tproject\tmetric\tn\tp10\tmedian\tp90\tper_top_B\tper_entered_B\tper_lex\tper_pp\tper_output_B\tper_fixed_B\tper_fixed_lex\tper_fixed_pp\n");
    fprintf(costs, "mode\tproject\tms\tMcy\tMcy_U\tMcy_K\tGHz\tkernel_pct\tc_B\tc_fixed_B\tc_pp\tc_fixed_pp\tins_pp\tipc\tbr_pp\tmiss_pp\tbr_miss_pct\tret_ops_pp\tdisp_pp\tempty_fe\tempty_be\tslot_check\tcycle_check\tdc_fill_B_pp\tdram_io_B_pp\tout_B_pp\tout_GBs\tfixed_in_GBs\tfaults\tpeak_KiB\n");
    fprintf(bounds, "mode\tproject\ttarget_ms\tMcy\tc_B\tc_fixed_B\tc_lex\tc_pp\tc_fixed_pp\tmax_ops_pp\tmax_ops_fixed_pp\tret_ops_factor\tkernel_factor\t20_miss_factor\tout_B_c\tfixed_in_B_c\tout_GBs\tfixed_in_GBs\tiso_ops_perfect_user_x\n");
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
        samples(m);
    }
    for (int m = 0; m < Modes; ++m)
    {
        for (int p = 0; p < Projects; ++p)
        {
            if (use(m, p))
            {
                report(table, metrics, costs, bounds, m, p);
            }
        }
    }
    insist(!fclose(table) && !fclose(metrics) && !fclose(costs) && !fclose(bounds), "writing tables");
    return 0;
}
