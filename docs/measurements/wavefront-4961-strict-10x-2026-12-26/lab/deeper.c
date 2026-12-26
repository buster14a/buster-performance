// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Additional user and kernel events, separate from the primary campaign.
#define BUSTER_DETAIL 1
#define main budget_main
#include "budget.c"
#undef main

enum { IFill = Sys + 1, Front, Taken, Indirect, Recover, KFetch, Redir, Reference };
static const char* const description[Groups][Values] = {
    [IFill] = { "ic_from_l2_u", "ic_from_sys_u", "ic_req_l2_u", "ic_miss_l2_u" },
    [Front] = { "ic_access_u", "oc_access_u", "itlb_hit_l2_u", "itlb_walk_u" },
    [Taken] = { "br_taken_u", "br_taken_misp_u", "br_uncond_u", "br_uncond_misp_u" },
    [Indirect] = { "br_ind_u", "br_ind_misp_u", "ret_u", "ret_misp_u" },
    [Recover] = { "flush_stall_u", "taken_stall_u", "load_q_stall_u", "store_q_stall_u" },
    [KFetch] = { "ic_from_l2_k", "ic_from_sys_k", "dc_near_k", "dtlb_walk_k" },
    [Redir] = { "resync_u", "ex_redirect_u", "dec_redirect_u", "dir_mismatch_u" },
    [Reference] = { "cy_u", "ins_u", "misp_u", "ic_miss_u" }
};

static void one(FILE* table, FILE* ratios, int m)
{
    FILE* f = file_at("r", "data/detail.%s", mode[m]);
    int n = 0;
    char line[8192];
    char* v[30];
    while ((n = fields(f, line, v, 30)))
    {
        if (!strcmp(v[0], "sample"))
        {
            const int g = group_index(v, n);
            int p = project(v[2]);
            insist(g >= IFill && use(m, p), "extra group");
            insist(number(v[6]) == (unsigned)(m == Cold ? units[p] : 1), "exec count");
            consume(&rows[m][p].group[g], v, g);
        }
        else if (!strcmp(v[0], "files"))
        {
            int p = project(v[2]);
            insist(number(v[6]) == rows[m][p].w[Bytes] && (p == 7 || !strcmp(v[7], rows[m][p].sha)), "detail mismatch");
        }
    }
    fclose(f);
    for (int p = 0; p < Projects; ++p)
    {
        if (!use(m, p))
        {
            continue;
        }
        Row* r = &rows[m][p];
        Row* fixed = &rows[units[p] == 1 ? Native : Cold][p];
        Series* s = r->group;
        for (int g = IFill; g <= Reference; ++g)
        {
            insist(s[g].n == s[IFill].n && s[g].n >= 5, "extra measurements");
            midpoints(&s[g]);
            for (int i = 0; i < Values; ++i)
            {
                double x = s[g].mid[i];
                fprintf(table, "%s\t%s\t%s\t%d\t%.1f\t%.1f\t%.1f\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\t%.9g\n",
                        mode[m], suite[p], description[g][i], s[g].n, quantile(s[g].x[i], s[g].n, .1),
                        x, quantile(s[g].x[i], s[g].n, .9), x / r->top, x / r->source, x / r->w[Lex],
                        x / r->w[Pp], x / r->w[Bytes], x / fixed->source, x / fixed->w[Lex], x / fixed->w[Pp]);
            }
        }
        const double l1 = s[IFill].mid[0] + s[IFill].mid[1];
        const double l2 = s[IFill].mid[2];
        const double ins = s[Reference].mid[1];
        const double miss = s[Reference].mid[2];
        const double cycles = s[Reference].mid[0];
        const double tags = s[Reference].mid[3];
        fprintf(ratios, "%s\t%s\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n",
                mode[m], suite[p], 1000. * l1 / ins, 1000. * tags / ins, l1 / l2, tags / s[Front].mid[0],
                s[IFill].mid[3] / l2, 64. * l1 / r->source, 64. * l1 / r->w[Pp], s[Redir].mid[3] / miss,
                s[Indirect].mid[1] / miss, s[Indirect].mid[3] / miss, s[Taken].mid[1] / miss,
                s[Recover].mid[0] / cycles, s[Recover].mid[1] / cycles, s[Recover].mid[2] / cycles, s[Recover].mid[3] / cycles);
    }
}

int main(void)
{
    FILE* a = file_at("w", "tables/additional.tsv");
    FILE* b = file_at("w", "tables/redirects.tsv");
    fprintf(a, "mode\tproject\tmetric\tn\tp10\tmedian\tp90\tper_top_B\tper_entered_B\tper_lex\tper_pp\tper_output_B\tper_fixed_B\tper_fixed_lex\tper_fixed_pp\n");
    fprintf(b, "mode\tproject\tI_fills_ki\tI_tag_miss_ki\tfills_req\tI_tag_miss_rate\tI_L2_miss_rate\tI_fill_B_B\tI_fill_B_pp\tdir_misp_share\tind_misp_share\tret_misp_share\ttaken_misp_share\tflush_dispatch_stall\ttaken_dispatch_stall\tldq_dispatch_stall\tstq_dispatch_stall\n");
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
    }
    for (int m = 0; m < Modes; ++m)
    {
        one(a, b, m);
    }
    insist(!fclose(a) && !fclose(b), "tables");
    return 0;
}
