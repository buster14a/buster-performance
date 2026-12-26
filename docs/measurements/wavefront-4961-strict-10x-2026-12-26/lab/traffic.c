// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compiler-internal architectural data operands, separate from PMU traffic.
#include "read.h"

enum { Sites = 100000, Functions = 3000, CodeLines = 131072, Read = 0, Write = 3 };
typedef struct Count Count;
struct Count
{
    uint64_t count[6];
    uint64_t branches;
    uint64_t ops;
    uint64_t code;
    uint64_t active;
    uint64_t vector;
    uint64_t rep;
};
typedef struct Func Func;
struct Func
{
    char name[256];
    Count stat;
};
static Func fn[Functions];
static int nf;
static uint64_t weight[CodeLines];
static uint64_t hits[Sites];
static FILE* summary;
static FILE* func;
static FILE* costs;

static unsigned read_counts(const char* prefix, const char* variant, int p)
{
    FILE* f = file_at("r", "data/%s.%s.%s", prefix, variant, suite[p]);
    memset(hits, 0, sizeof(hits));
    char line[8192];
    char* v[4];
    insist(fields(f, line, v, 4) == 3 && !strcmp(v[0], "sites") &&
           number(v[2]) == (!strcmp(variant, "cold") ? (uint64_t)units[p] : 1), "number of processes");
    const unsigned sites = (unsigned)number(v[1]);
    insist(sites < Sites, "site count");
    int n = 0;
    while ((n = fields(f, line, v, 4)))
    {
        const unsigned id = (unsigned)number(v[0]);
        insist(n == 2 && id < sites && !hits[id], "count row");
        hits[id] = number(v[1]);
    }
    fclose(f);
    return sites;
}

static int highest(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (y > x) - (y < x);
}

static int frequent(const void* a, const void* b)
{
    const Func* x = a;
    const Func* y = b;
    return x->stat.ops != y->stat.ops ? highest(&x->stat.ops, &y->stat.ops) : strcmp(x->name, y->name);
}

static int needed_lines(uint64_t ops, double q)
{
    int n = 0;
    uint64_t sum = 0;
    while (n < CodeLines && sum < (uint64_t)(ops * q))
    {
        sum += weight[n++];
    }
    return n;
}

static double metric(const char* mode, int p, const char* key)
{
    char line[8192];
    char* v[16];
    FILE* f = file_at("r", "tables/metrics.tsv");
    double r = -1.;
    while (fields(f, line, v, 16))
    {
        if (!strcmp(v[0], mode) && !strcmp(v[1], suite[p]) && !strcmp(v[2], key))
        {
            r = atof(v[5]);
        }
    }
    fclose(f);
    insist(r > 0., key);
    return r;
}

static void accumulate(Count* c, char** v, uint64_t h, uint64_t m)
{
    c->ops += h;
    c->branches += h * number(v[5]);
    c->code += h * number(v[2]);
    c->active += (h != 0) * number(v[2]);
    for (unsigned j = 0; j < 6; ++j)
    {
        c->count[j] += m * number(v[6 + j]);
    }
    c->vector += (*v[12] == 'v') * h;
    if (strcmp(v[3], v[4]) && (!strcmp(v[12], "movsb") || !strcmp(v[12], "stosd")))
    {
        c->rep += m;
    }
}

static uint64_t volume(Count c, int k)
{
    return c.count[k] + c.count[k + 1] + c.count[k + 2];
}

static void run(const char* mode, int p, uint64_t bytes, uint64_t lex, uint64_t pp, uint64_t fixed, uint64_t fixed_pp)
{
    const unsigned sites = read_counts("tr", mode, p);
    memset(weight, 0, sizeof(weight));
    memset(fn, 0, sizeof(fn));
    nf = 0;
    Count all = { 0 };
    char line[8192];
    char* v[15];
    FILE* f = file_at("r", "dyna/%s-0.map", !strcmp(mode, "strict") ? "strict" : "base");
    int n;
    uint64_t maxsite = 0;
    while ((n = fields(f, line, v, 15)))
    {
        insist(n == 14, "map fields");
        uint64_t b = number(v[3]);
        uint64_t m = number(v[4]);
        insist(b < sites && m < sites, "map verification");
        maxsite = maxsite < m ? m : maxsite;
        if (hits[b])
        {
            if (!nf || strcmp(v[13], fn[nf-1].name))
            {
                insist(nf < Functions && strlen(v[13]) < 256, "function capacity");
                strcpy(fn[nf++].name, v[13]);
            }
            const unsigned id = (unsigned)(number(v[1]) / 64u);
            insist(id < CodeLines, "low address");
            weight[id] += hits[b];
            accumulate(&all, v, hits[b], hits[m]);
            accumulate(&fn[nf-1].stat, v, hits[b], hits[m]);
        }
    }
    fclose(f);
    insist(maxsite + 1 == sites, "all mapped");
    qsort(fn, nf, sizeof(*fn), frequent);
    qsort(weight, CodeLines, sizeof(*weight), highest);
    const int l50 = needed_lines(all.ops, .5);
    const int l90 = needed_lines(all.ops, .9);
    const int l99 = needed_lines(all.ops, .99);
    uint64_t cover = 0;
    for (int i = 0; i < 512; ++i)
    {
        cover += weight[i];
    }
    const double pmu_i = metric(mode, p, "ins_u");
    const double pmu_br = metric(mode, p, "br_u");
    const double pmu_c = metric(mode, p, "cy_u");
    const uint64_t reads = volume(all, Read);
    const uint64_t writes = volume(all, Write);
    fprintf(summary, "%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%.6f\t%.6f\t%d\t%d\t%d\t%.6f\t%lu\t%lu\t%.6f\t%.6f\n",
            mode, suite[p], all.ops, all.branches, reads, writes, all.count[1], all.count[4], all.count[2], all.count[5],
            all.code, all.active, all.vector, all.rep, all.ops/pmu_i, all.branches/pmu_br, l50, l90, l99, (double)cover/all.ops,
            bytes, pp, reads/pmu_c, writes/pmu_c);
    printf("%-6s %-9s mapped/PMU I %.5f B %.5f read %.2f write %.2f B/input; RSP %.1f%%, 90%% at %.1f KiB\n",
           mode, suite[p], all.ops/pmu_i, all.branches/pmu_br, (double)reads/bytes, (double)writes/bytes,
           100. * (all.count[1] + all.count[4]) / (reads + writes), l90 / 16.);
    for (int k = 0; k < nf; ++k)
    {
        Count t = fn[k].stat;
        fprintf(func, "%s\t%s\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\t%lu\n",
                mode, suite[p], fn[k].name, t.ops, t.branches, volume(t, Read), volume(t, Write), t.count[1], t.count[4],
                t.count[2], t.count[5], t.code, t.active, t.vector);
    }
    const char* keys[] = { "read_B", "written_B", "rsp_read_B", "rsp_write_B", "rip_read_B", "rip_write_B", "insn_B", "insn", "br" };
    const uint64_t vals[] = { reads, writes, all.count[1], all.count[4], all.count[2], all.count[5], all.code, all.ops, all.branches };
    for (int j = 0; j < 9; ++j)
    {
        const double x = vals[j];
        fprintf(costs, "%s\t%s\t%s\t%lu\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\t%.8f\n",
                mode, suite[p], keys[j], vals[j], x/bytes, x/lex, x/pp, x/fixed, x/fixed_pp, x/pmu_c);
    }
}

int main(void)
{
    summary = file_at("w", "tables/traffic.tsv");
    costs = file_at("w", "tables/operands.tsv");
    func = file_at("w", "tables/functions.tsv");
    fputs("mode\tproject\tmapped_ins\tmapped_br\tread_B\twritten_B\trsp_load\trsp_store\trip_load\trip_store\tinsn_bytes\tactive_bytes\tV_ops\trep_steps\tins_to_pmu\tbr_to_pmu\tlines50\tlines90\tlines99\tshare512\tinput_B\tpp\tread_B_cy\twrite_B_cy\n", summary);
    fputs("mode\tproject\tevent\ttotal\tper_B\tper_lex\tper_pp\tper_fixed_B\tper_fixed_pp\tper_cy_u\n", costs);
    fputs("mode\tproject\tfunc\tins\tbr\tread_B\twritten_B\trsp_load\trsp_store\trip_load\trip_store\tinsn_bytes\tactive_bytes\tV_ops\n", func);
    FILE* work = file_at("r", "tables/work.tsv");
    char line[8192];
    char* v[40];
    int n = 0;
    int rows = 0;
    while ((n = fields(work, line, v, 40)))
    {
        if (strcmp(v[0], "mode"))
        {
            insist(n == 30, "work columns");
            run(v[0], project(v[1]), number(v[4]), number(v[8]), number(v[9]), number(v[26]), number(v[28]));
            ++rows;
        }
    }
    fclose(work);
    insist(rows == 14 && !fclose(summary) && !fclose(costs) && !fclose(func), "write traffic");
    return 0;
}
