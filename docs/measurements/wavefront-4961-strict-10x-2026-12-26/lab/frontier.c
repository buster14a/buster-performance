// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Denominator and sensitivity tests. None of the hypothetical machines below
// is a measured compiler. All single-resource pressures are NON-additive.
#define main budget_main
#include "budget.c"
#undef main

enum { Empty, Exit, Read, Short, Same, LeastExit, LeastTiny, LeastFull, Present, Controls };
static const char* const ctl[] = { "free", "nano", "sources", "skim", "seek", "least_exit", "least_64", "least_full", "current" };
static double kern[Modes][Projects][Controls];
static double wall[Modes][Projects][Controls];
static double operand[Modes][Projects][2];

static int selected(const char* label)
{
    int m = 0;
    while (m < Modes && strcmp(mode[m], label))
    {
        ++m;
    }
    insist(m < Modes, label);
    return m;
}

static double real(const char* s)
{
    char* end = NULL;
    const double x = strtod(s, &end);
    insist(end > s && !*end && isfinite(x), "decimal");
    return x;
}

// Favor the alternative architecture. Within an equivalence class, take
// the lowest *median* for any control including small-environment runs.
// Wall and kernel are minimized separately. No compiler uses these paths.
static void include_control(int m, int p, int k, char** v)
{
    const double cy = real(v[12]) * 1e6;
    const double ns = real(v[7]) * 1e6;
    if (kern[m][p][k] == 0. || kern[m][p][k] > cy)
    {
        kern[m][p][k] = cy;
    }
    if (wall[m][p][k] == 0. || wall[m][p][k] > ns)
    {
        wall[m][p][k] = ns;
    }
}

static void collect(void)
{
    for (int m = 0; m < Modes; ++m)
    {
        inventory(m);
        samples(m);
    }
    char buf[8192];
    char* v[64];
    FILE* f = file_at("r", "tables/io.tsv");
    while (fields(f, buf, v, 64))
    {
        if (!strcmp(v[0], "min"))
        {
            const int p = project(v[2]);
            const int m = selected(v[1]);
            for (int k = Exit; k <= Same; ++k)
            {
                if (!strcmp(v[3], ctl[k]))
                {
                    kern[m][p][k] = real(v[12]) * 1e6;
                    wall[m][p][k] = real(v[7]) * 1e6;
                }
            }
        }
        if (strcmp(v[0], "run") && strcmp(v[0], "fresh"))
        {
            const int p = project(v[2]);
            const int m = selected(v[1]);
            if (!strcmp(v[3], "nano") || !strcmp(v[3], "exit") || !strcmp(v[3], "nothing"))
            {
                include_control(m, p, LeastExit, v);
            }
            if (!strcmp(v[3], "touchat") || !strcmp(v[3], "closeat") || !strcmp(v[3], "skim"))
            {
                include_control(m, p, LeastTiny, v);
            }
            if (!strcmp(v[3], "replace") || !strcmp(v[3], "fullat") || !strcmp(v[3], "seek") || !strcmp(v[3], "rewrite"))
            {
                include_control(m, p, LeastFull, v);
            }
        }
    }
    fclose(f);
    f = file_at("r", "tables/traffic.tsv");
    while (fields(f, buf, v, 64))
    {
        if (strcmp(v[0], "mode"))
        {
            const int p = project(v[1]);
            const int m = selected(v[0]);
            operand[m][p][0] = real(v[4]);
            operand[m][p][1] = real(v[5]);
        }
    }
    fclose(f);
    for (int m = 0; m < Modes; ++m)
    {
        for (int p = 0; p < Projects; ++p)
        {
            if (use(m, p))
            {
                const Series* s = rows[m][p].group;
                for (int k = Exit; k < Present; ++k)
                {
                    if (m == Strict)
                    {
                        // Same argv and main files as a native batch.
                        kern[m][p][k] = kern[Native][p][k];
                        wall[m][p][k] = wall[Native][p][k];
                    }
                    insist(kern[m][p][k] > 0. && wall[m][p][k] > 0., "control");
                }
                kern[m][p][Present] = s[Cost].mid[1];
                wall[m][p][Present] = s[Time].mid[0] * s[Cost].mid[1] / s[Cost].mid[0];
                insist(operand[m][p][0] > 0. && operand[m][p][1] > 0., "traffic");
            }
        }
    }
}

static void strip(FILE* f, int m, int p, int k)
{
    const Row* r = &rows[m][p];
    const Series* s = r->group;
    const double all = s[Cost].mid[0];
    const double ret = s[Cost].mid[3];
    const double user = s[Core].mid[0];
    const double br_misses = s[Core].mid[3];
    const double pp = r->w[Pp];
    const double b = r->source;
    const double gates = kern[m][p][k];
    const double budget = .1 * all;
    const double left = budget - gates;
    const double factor = left > 0. ? user / left : -1.;
    const double kept = left > 0. ? left * 8. / ret : 0.;
    const double ppm = fmax(0., left / pp);
    fprintf(f, "%s\t%s\t%s\t%.5f\t%.5f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\n",
            mode[m], suite[p], ctl[k], budget / 1e6, gates / 1e6, left / b, left / pp, left / r->w[Lex],
            factor, ppm * 8., kept, left > 0. ? left / br_misses / 20. : 0.,
            left > 0. ? left / br_misses / 27. : 0., left > 0. ? left / br_misses / 35. : 0.,
            all / (gates + ret / 8.), all / (gates + ret / 16.), all / (gates + ret / 32.),
            (.1 * s[Time].mid[0] - wall[m][p][k]) / 1e6);
}

static void pressures(FILE* f, int m, int p)
{
    const Row* r = &rows[m][p];
    const Series* s = r->group;
    const double all = s[Cost].mid[0];
    const double goal = .1 * all;
    const double loads = s[Pipe].mid[0] + s[Pipe].mid[2];
    const double stores = s[Pipe].mid[1] + s[Pipe].mid[2];
    const double w = s[Time].mid[0];
    const double read = operand[m][p][0];
    const double put = operand[m][p][1];
    const double ins = s[Core].mid[1];
    const double misses = s[Core].mid[3];
    const double law = .185 * ins + 27. * misses;
    const double user = s[Core].mid[0];
    const double fills = 64. * s[Fill].mid[0];
    const double ext = 64. * (s[Mem].mid[2] + s[Sys].mid[3]);
    fprintf(f, "%s\t%s\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n",
            mode[m], suite[p], goal / 1e6, ins / goal, s[Core].mid[2] / goal, misses / goal, s[Cost].mid[3] / goal, s[Pipe].mid[3] / goal,
            loads / goal, stores / goal, read / goal, put / goal, fills / goal, ext / goal, r->w[Bytes] / goal,
            read * 10. / w, put * 10. / w, fills * 10. / w, ext * 10. / w, 10. * r->w[Bytes] / w,
            s[Pipe].mid[3] / (8. * user), s[Cost].mid[3] / (8. * user), law / user, law / goal, ins * .185 / goal,
            misses * 27. / goal, s[Cost].mid[1] / goal);
}

// Aggregate over the same workloads in a mode. The strict and cold tables
// differ from batch only on the multi-input projects. Convert cycles to time
// with that row's measured wall/cycle ratio before totaling.
static void scenarios(FILE* out, FILE* by, int m, int k, double divisor, double width, double miss_cost, double keep_misses)
{
    double old = 0.;
    double modeled = 0.;
    double geo = 0.;
    double slow = 1e30;
    double fast = 0.;
    int worst = 0;
    int hits = 0;
    for (int p = 0; p < Projects; ++p)
    {
        const int run = use(m, p) ? m : Native;
        const Row* r = &rows[run][p];
        const Series* s = r->group;
        const double a = s[Cost].mid[0];
        const double t = s[Time].mid[0];
        const double fixed = kern[run][p][k];
        const double useful = s[Cost].mid[3] / (width * divisor);
        // Add a penalty here ONLY for the explicitly serial scenario.
        // Set to zero for the perfect machine. Do not separately add any
        // FE-slot loss, memory or data access charge in either model.
        const double redirect = s[Core].mid[3] * keep_misses * miss_cost;
        const double x = fixed + useful + redirect;
        const double speed = a / x;
        old += t;
        modeled += t / speed;
        geo += log(speed);
        if (speed < slow)
        {
            worst = p;
            slow = speed;
        }
        fast = fmax(speed, fast);
        hits += speed >= 10.;
        fprintf(by, "%s\t%s\t%s\t%.4g\t%.3g\t%.4g\t%.4g\t%.5f\t%.5f\t%.5f\t%.6f\t%.6f\t%.6f\t%.6f\n",
                mode[m], suite[p], ctl[k], divisor, width, miss_cost, keep_misses, fixed / 1e6, useful / 1e6,
                redirect / 1e6, x / r->source, x / r->w[Pp], t / speed / 1e6, speed);
    }
    fprintf(out, "%s\t%s\t%.4g\t%.3g\t%.4g\t%.4g\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%s\t%d\n",
            mode[m], ctl[k], divisor, width, miss_cost, keep_misses, old / 1e6, modeled / 1e6, old / modeled,
            exp(geo / Projects), slow, fast, suite[worst], hits);
}

int main(void)
{
    collect();
    FILE* r = file_at("w", "tables/residual.tsv");
    FILE* f = file_at("w", "tables/pressure.tsv");
    FILE* a = file_at("w", "tables/scenarios.tsv");
    FILE* b = file_at("w", "tables/prices.tsv");
    fprintf(r, "mode\tproject\tkernel\tbudget_Mcy\tkernel_Mcy\tleft_c_B\tleft_c_pp\tleft_c_lex\tuser_x_needed\tmax_ops_pp\tret_ops_kept\tmiss20_kept\tmiss27_kept\tmiss35_kept\tsame_ops_x\thalf_ops_x\tquarter_ops_x\twall_minus_control_ms\n");
    fprintf(f, "mode\tproject\tbudget_Mcy\tins_c\tbr_c\tmiss_c\tret_ops_c\tdisp_c\tld_disp_c\tst_disp_c\tread_B_c\twrite_B_c\tfill_B_c\texternal_B_c\tobject_B_c\tread_GBs\twrite_GBs\tfill_GBs\texternal_GBs\tobject_GBs\tdisp_share\tret_share\tdelta_law_over_user\tdelta_law_over_budget\tdelta_ins_over_budget\tdelta_miss_over_budget\tkernel_over_budget\n");
    fprintf(a, "mode\tkernel\tops_divisor\twidth\tserial_cost\tmiss_kept\tbase_ms\tmodel_ms\ttotal_x\tgeomean_x\tmin_x\tmax_x\tweakest\tge_10\n");
    fprintf(b, "mode\tproject\tkernel\tops_divisor\twidth\tserial_cost\tmiss_kept\tkernel_Mcy\tops_Mcy\tredirect_Mcy\tc_B\tc_pp\tms\tx\n");
    for (int m = 0; m < Modes; ++m)
    {
        for (int p = 0; p < Projects; ++p)
        {
            if (use(m, p))
            {
                pressures(f, m, p);
                for (int k = 0; k < Controls; ++k)
                {
                    strip(r, m, p, k);
                }
            }
        }
        const int choices[] = { Empty, Exit, Same, LeastExit, LeastTiny, LeastFull, Present };
        for (unsigned j = 0; j < sizeof(choices) / sizeof(*choices); ++j)
        {
            const int k = choices[j];
            for (int d = 1; d <= 8; d *= 2)
            {
                scenarios(a, b, m, k, d, 8., 0., 0.);
                scenarios(a, b, m, k, d, 6., 0., 0.);
                scenarios(a, b, m, k, d, 8., 20., .25);
                scenarios(a, b, m, k, d, 8., 25.6, .25);
                scenarios(a, b, m, k, d, 8., 35., .25);
            }
        }
    }
    insist(!fclose(r) && !fclose(f) && !fclose(a) && !fclose(b), "table write");
    return 0;
}
