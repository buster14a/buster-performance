// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare mechanisms, keeping paired time, pad-zero counter comparisons
// and dynamic binary traces separate. Combine disjoint project totals.
#include "read.h"

enum { Width = 48, Designs = 64, Batch = 0, Strict, Cold, Modes };
enum { Cycles, Kernel, User, Instructions, Branches, Misses, Ops, Metrics };
enum { Mapped, Control, Load, Store, Trace };
static const char* const label[Modes] = { "batch", "strict", "cold" };
static const char* const counter[Metrics] = { "cy_all", "cy_k", "cy_u", "ins_u", "br_u", "misp_u", "ret_ops_u" };
typedef struct Evidence Evidence;
struct Evidence
{
    double pmu[2][Metrics];
    double bytes[2][Trace];
    double time[2];
    double faults;
    double goal;
    double io;
    double source, lex, pp, eq;
    int count, counters, traces;
};
typedef struct Design Design;
struct Design
{
    char name[80];
    Evidence data[Modes][Projects];
};
static Design plans[Designs];
static int total;

static int index_of(const char* x, const char* const a[], int n)
{
    int i = 0;
    while (i != n && strcmp(x, a[i]))
    {
        ++i;
    }
    return i;
}

static int which(const char* x)
{
    const int m = index_of(x, label, Modes);
    insist(m < Modes, "unknown mode");
    return m;
}

static double value(const char* x)
{
    char* end = NULL;
    const double r = strtod(x, &end);
    insist(*x && !*end && isfinite(r), "malformed value");
    return r;
}

static void inventory(const char* path, int width)
{
    FILE* f = file_at("r", "tables/%s.tsv", path);
    char b[8192];
    char* v[Width];
    insist(fields(f, b, v, Width) == width, "heading");
    int n = 0;
    while ((n = fields(f, b, v, Width)))
    {
        insist(n == width, path);
        if (!strcmp(path, "paired"))
        {
            int k = 0;
            while (k < total && strcmp(plans[k].name, v[0]))
            {
                ++k;
            }
            if (k == total)
            {
                insist(total < Designs && strlen(v[0]) < sizeof(plans[k].name), "too many designs");
                strcpy(plans[k].name, v[0]);
                ++total;
            }
            Evidence* e = &plans[k].data[which(v[1])][project(v[2])];
            insist(!e->count++, "repeated comparison");
            e->time[0] = value(v[5]);
            e->time[1] = value(v[6]);
            e->faults = value(v[14]);
            e->eq = value(v[16]);
        }
        else if (!strcmp(path, "deltas"))
        {
            const int j = index_of(v[5], counter, Metrics);
            if (j != Metrics)
            {
                const int m = which(v[1]);
                for (int k = 0; k < total; ++k)
                {
                    char name[128];
                    char series[160];
                    snprintf(name, sizeof(name), "%s%s-0", m == Strict ? "st" : "", plans[k].name);
                    snprintf(series, sizeof(series), "%s%s.%s.pmu", m == Strict ? "st" : "", plans[k].name, label[m]);
                    if (!strcmp(v[0], series) && !strcmp(v[4], name))
                    {
                        insist(!strcmp(v[3], m == Strict ? "strict-0" : "base-0"), "reference");
                        Evidence* e = &plans[k].data[m][project(v[2])];
                        insist(!e->pmu[0][j] && !e->pmu[1][j], "duplicate PMU");
                        ++e->counters;
                        e->pmu[0][j] = value(v[7]);
                        e->pmu[1][j] = value(v[8]);
                    }
                }
            }
        }
        else
        {
            const int off = !strcmp(path, "recount");
            const int m = which(v[off]);
            const int p = project(v[off + 1]);
            for (int k = 0; k < total; ++k)
            {
                Evidence* e = &plans[k].data[m][p];
                if (!strcmp(path, "work"))
                {
                    e->source = value(v[4]);
                    e->lex = value(v[8]);
                    e->pp = value(v[9]);
                }
                else if (!strcmp(path, "residual"))
                {
                    if (!strcmp(v[2], "least_full"))
                    {
                        e->goal = value(v[3]);
                        e->io = value(v[4]);
                    }
                }
                else if (!off || !strcmp(plans[k].name, v[0]))
                {
                    for (int j = 0; j < Trace; ++j)
                    {
                        e->bytes[off][j] = value(v[j + (off ? 5 : 2)]);
                    }
                    e->traces += off;
                }
            }
        }
    }
    fclose(f);
}

static void combine(Evidence* a, const Evidence* e)
{
    for (int i = 0; i < 2; ++i)
    {
        a->time[i] += e->time[i];
        for (int j = 0; j < Metrics; ++j)
        {
            a->pmu[i][j] += e->pmu[i][j];
        }
        for (int j = 0; j < Trace; ++j)
        {
            a->bytes[i][j] += e->bytes[i][j];
        }
    }
    a->count += e->count;
    a->faults += e->faults;
    a->goal += e->goal;
    a->io += e->io;
    a->source += e->source;
    a->pp += e->pp;
    a->lex += e->lex;
    a->eq += e->eq;
    a->counters += e->counters;
    a->traces += e->traces;
}

static void line(FILE* f, const char* name, int m, const char* project_name, const Evidence* e)
{
    insist(e->count && e->pp && e->source && e->lex && e->goal && e->time[1] > 0., "input and time");
    fprintf(f, "%s\t%s\t%s\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.4f\t%d\t%d", name, label[m], project_name,
            e->time[0], e->time[1], e->time[0] / e->time[1],
            e->eq * 1e6 / e->source, e->eq * 1e6 / e->lex, e->eq * 1e6 / e->pp, e->faults, e->counters / Metrics, e->traces);
    if (e->counters == Metrics * e->count)
    {
        double d[Metrics] = { 0 };
        for (int j = 0; j < Metrics; ++j)
        {
            d[j] = (e->pmu[1][j] - e->pmu[0][j]) / 1e6;
        }
        const double estimate = d[Instructions] * .185 + d[Misses] * 27.;
        const double issue = e->pmu[1][Ops] / 8e6;
        fprintf(f, "\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f",
                e->pmu[1][Cycles] / e->source, e->pmu[1][Cycles] / e->lex, e->pmu[1][Cycles] / e->pp,
                d[Cycles], d[Kernel], d[User], d[Instructions], d[Branches], d[Misses], d[Ops], estimate, d[User] - estimate,
                e->pmu[1][Ops] / e->pmu[0][Ops], e->pmu[1][Misses] / e->pmu[0][Misses],
                issue / e->goal, (issue + e->io) / e->goal);
    }
    else
    {
        for (int j = 0; j < 16; ++j)
        {
            fputs("\tNA", f);
        }
    }
    for (int j = 0; j < Trace; ++j)
    {
        if (e->traces == e->count)
        {
            fprintf(f, "\t%.6f\t%.6f", e->bytes[1][j] / e->bytes[0][j], (e->bytes[1][j] - e->bytes[0][j]) / e->pp);
        }
        else
        {
            fputs("\tNA\tNA", f);
        }
    }
    fputc('\n', f);
}

static void processes(FILE* f, const char* design, const char* name, int n, const Evidence* a, const Evidence* b)
{
    const double ds = a->time[0] - a->time[1];
    const double dc = b->time[0] - b->time[1];
    fprintf(f, "%s\t%s\t%d\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f",
            design, name, n, a->time[0], a->time[1], b->time[0], b->time[1], ds, dc,
            (dc - ds) * 1e3 / n, (a->faults - b->faults) / n);
    if (a->counters == Metrics * a->count && b->counters == Metrics * b->count)
    {
        for (int j = 0; j < Metrics; ++j)
        {
            const double strict = a->pmu[0][j] - a->pmu[1][j];
            const double cold = b->pmu[0][j] - b->pmu[1][j];
            fprintf(f, "\t%.4f", (cold - strict) / n);
        }
    }
    else
    {
        for (int j = 0; j < Metrics; ++j)
        {
            fputs("\tNA", f);
        }
    }
    fputc('\n', f);
}

int main(void)
{
    inventory("paired", 24);
    inventory("work", 30);
    inventory("residual", 18);
    inventory("traffic", 24);
    inventory("recount", 38);
    inventory("deltas", 16);
    FILE* f = file_at("w", "tables/mechanisms.tsv");
    fputs("design\tmode\tproject\tbase_ms\thead_ms\tspeedup\teq_c_B\teq_c_lex\teq_c_pp\td_faults\tn_pmu\tn_trace"
          "\thead_c_B\thead_c_lex\thead_c_pp\td_Mcy\td_Mcy_k\td_Mcy_u\td_Mins\td_Mbr\td_Mmiss\td_Mops"
          "\tpred_Mcy_u\tresidual_Mcy_u\tops_ratio\tmiss_ratio\tpeak_to_goal\tpeak_plus_io_to_goal"
          "\tins_ratio\td_ins_pp\tbr_ratio\td_br_pp\tload_ratio\td_load_pp\tstore_ratio\td_store_pp\n", f);
    FILE* g = file_at("w", "tables/process.tsv");
    fputs("design\tproject\tunits\tstrict_main_ms\tstrict_head_ms\tcold_main_ms\tcold_head_ms\tstrict_saved_ms"
          "\tcold_saved_ms\textra_saved_us_TU\textra_saved_faults_TU", g);
    for (int j = 0; j < Metrics; ++j)
    {
        fprintf(g, "\textra_saved_%s_TU", counter[j]);
    }
    fputc('\n', g);
    for (int k = 0; k < total; ++k)
    {
        const Design* d = &plans[k];
        Evidence lists[Modes] = { 0 };
        int n = 0;
        for (int m = 0; m < Modes; ++m)
        {
            Evidence all = { 0 };
            for (int p = 0; p < Projects; ++p)
            {
                const Evidence* e = &d->data[units[p] > 1 ? m : Batch][p];
                insist(e->count == 1 && (e->counters == Metrics || !e->counters) && e->traces <= 1, "incomplete record");
                if (m == Batch || units[p] > 1)
                {
                    line(f, d->name, m, suite[p], e);
                }
                combine(&all, e);
                if (units[p] > 1)
                {
                    combine(&lists[m], e);
                    if (m == Cold)
                    {
                        processes(g, d->name, suite[p], units[p], &d->data[Strict][p], e);
                        n += units[p];
                    }
                }
            }
            line(f, d->name, m, "suite", &all);
            line(f, d->name, m, "lists", &lists[m]);
        }
        processes(g, d->name, "lists", n, &lists[Strict], &lists[Cold]);
    }
    insist(total && !ferror(f) && !ferror(g) && !fclose(f) && !fclose(g), "mechanism summaries");
    printf("Mechanism and process summaries for %d designs.\n", total);
    return 0;
}
