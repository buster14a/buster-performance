// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Costs per accounted phase. All 'price' columns are models. Reconstruct
// separate counters from their own runs. Do not sum unrelated stall events.
#define BUSTER_PHASE_REPORT
#include "model.c"

enum Indicator { Cy, Ins, Br, Miss, Ret, Disp, Load, Store, If2, If3, Data, Data2, Data3, Ext,
                 Walk, SlotFe, SlotBe, Rep1, Rep2, Indicators };
static const char* const label[Indicators] = {
    "cy_u", "ins_u", "br_u", "misp_u", "ret_ops_u", "disp_u", "ld_disp_u", "st_disp_u",
    "ic_from_l2_u", "ic_from_sys_u", "dc_fill_u", "dc_local_l2_u", "dc_ccx_u", "dc_dram_io_u",
    "dtlb_walk_u", "empty_fe_u", "empty_be_u", "cy_repeat_u", "cy_repeat2_u"
};
typedef struct DomainCost DomainCost;
struct DomainCost
{
    double vals[Indicators];
    uint32_t mask;
};
static DomainCost tally[Modes][Projects][10];
static double allowance[Modes][Projects];

static int run_id(const char* key)
{
    int m = 0;
    while (m < Modes && strcmp(key, mode[m]))
    {
        ++m;
    }
    insist(m < Modes, key);
    return m;
}

static void collect(void)
{
    char b[8192], *v[24];
    FILE* f = file_at("r", "tables/stages.tsv");
    while (fields(f, b, v, 24))
    {
        for (int j = 0; j < Indicators; ++j)
        {
            if (!strcmp(v[2], label[j]))
            {
                const int m = run_id(v[0]);
                const int p = project(v[1]);
                int i = 0;
                while (i < 10 && strcmp(stages[i], v[3]))
                {
                    ++i;
                }
                insist(i < 10, "stage");
                DomainCost* cost = &tally[m][p][i];
                insist((cost->mask & (1u << j)) == 0, "duplicate phase");
                cost->mask |= 1u << j;
                cost->vals[j] = strtod(v[12], NULL);
            }
        }
    }
    fclose(f);
    f = file_at("r", "tables/residual.tsv");
    while (fields(f, b, v, 24))
    {
        if (!strcmp(v[2], "least_full"))
        {
            const int m = run_id(v[0]);
            const int p = project(v[1]);
            allowance[m][p] = .10 * rows[m][p].group[Cost].mid[0] - strtod(v[4], NULL) * 1e6;
        }
    }
    fclose(f);
}

static void report_one(FILE* f, FILE* g, int m, int p)
{
    const Row* r = &rows[m][p];
    const double t = r->w[Pp];
    const double budget = r->group[Cost].mid[0] * .10;
    const double left = allowance[m][p];
    const double ops = r->group[Cost].mid[3];
    double check = 0.;
    insist(left && left < budget, "missing kernel allowance");
    for (int i = 0; i < 10; ++i)
    {
        const DomainCost* stage = &tally[m][p][i];
        insist(stage->mask == (1u << Indicators) - 1u, "need attribution phases");
        const double* z = stage->vals;
        check += z[Ret];
        const double y = z[Cy];
        const double law = .185 * z[Ins] + 27. * z[Miss];
        const double perfect = z[Ret] / 8.;
        const double price = z[Miss] * 25.6;
        const double max_share_drift = fmax(fabs(y - z[Rep1]), fabs(y - z[Rep2])) / budget / 10.;
        fprintf(f, "%s\t%s\t%s\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f",
                mode[m], suite[p], stages[i], y / r->source, y / r->w[Lex], y / t, y / budget / 10.,
                y / budget, perfect / budget, left > 0. ? perfect / left : -1., max_share_drift);
        for (int j = 1; j <= SlotBe; ++j)
        {
            fprintf(f, "\t%.8g", z[j] / t);
        }
        fprintf(f, "\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n",
                64. * (z[If2] + z[If3]) / t, 64. * z[Data] / t, perfect / t, price / t, law / t,
                (y - law) / t, y > 0. ? z[Disp] / (8. * y) : 0., y > 0. ? perfect / y : 0.,
                (perfect + price) / t, left / t, (left - perfect - price) / t);
    }
    insist(fabs(check / ops - 1.) < .00001, "user ops conservation");
    // How much change *outside* a domain would be needed even if it
    // vanished? Conversely can we afford its old ops at peak if all other
    // stages become free? Stress the latter with 25.6 exposed cycles/miss.
    for (unsigned plan = 0; plan < sizeof(plans) / sizeof(*plans); ++plan)
    {
        const Plan* q = &plans[plan];
        if (q->mask & Kernel)
        {
            continue;
        }
        double x[Indicators] = { 0 };
        for (int i = 0; i < 10; ++i)
        {
            if (q->mask & (1 << i))
            {
                for (int j = 0; j < Indicators; ++j)
                {
                    x[j] += tally[m][p][i].vals[j];
                }
            }
        }
        const double remain_ops = fmax(0., ops - x[Ret]);
        const double price = 25.6 * x[Miss];
        const double same = x[Ret] / 8.;
        const double free_others = left - same;
        const double free_this = left - remain_ops / 8.;
        fprintf(g, "%s\t%s\t%s\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\t%.7g\n",
                mode[m], suite[p], q->name, x[Cy] / t, x[Ins] / t, x[Ret] / t, x[Miss] / t,
                remain_ops / t, left / t, free_this / t, free_others / t, (free_others - price) / t,
                left > 0. ? remain_ops / (8. * left) : -1., left > 0. ? same / left : -1.,
                left > 0. ? (same + price) / left : -1.);
    }
}

int main(void)
{
    read_parts();
    collect();
    FILE* f = file_at("w", "tables/phases.tsv");
    FILE* g = file_at("w", "tables/pressure_by_domain.tsv");
    fprintf(f, "mode\tproject\tstage\tc_B\tc_lex\tc_pp\tshare\tto_goal\tpeak_to_goal\tpeak_to_net_goal"
               "\tmax_share_drift");
    for (int j = 1; j <= SlotBe; ++j)
    {
        fprintf(f, "\t%s_pp", label[j]);
    }
    fprintf(f, "\tIC_B_pp\tDC_B_pp\tpeak_c_pp\tmiss_price_pp\tlaw_pp\tlaw_error_pp\tdisp_share\tret_share"
               "\tpeak_plus_misses_pp\tnet_allow_pp\tleft_if_rest_free_pp\n");
    fprintf(g, "mode\tproject\tplan\tc_pp\tins_pp\tops_pp\tmisp_pp\tother_ops_pp\tallow_c_pp"
               "\tleft_delete_plan_pp\tleft_delete_other_pp\tleft_delete_other_with_misses_pp"
               "\tother_min_divisor\tplan_min_divisor\tplan_plus_misses_divisor\n");
    for (int m = 0; m < Modes; ++m)
    {
        for (int p = 0; p < Projects; ++p)
        {
            if (use(m, p))
            {
                report_one(f, g, m, p);
            }
        }
    }
    insist(!fclose(f) && !fclose(g), "phase models");
    return 0;
}
