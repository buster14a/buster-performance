// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Join the instrumented children in launch order to the projects in the
// sample driver. Check both this run and the PMU run against fresh objects.
#include "read.h"

enum { Arms = 4, MaxUnits = 1336, Columns = 20 };
static const char* const arm[] = { "od", "of", "cd", "cf" };
static uint64_t bytes[Projects];
static char sha[Projects][65];

static void reference(void)
{
    FILE* f = file_at("r", "raw/fresh-0.tsv");
    char line[8192];
    char* v[20];
    while (fields(f, line, v, 20))
    {
        if (!strcmp(v[0], "files") && !strcmp(v[3], "od-0"))
        {
            const int p = project(v[2]);
            insist(strlen(v[7]) == 64 && !bytes[p], "reference");
            bytes[p] = number(v[6]);
            strcpy(sha[p], v[7]);
        }
    }
    insist(fclose(f) == 0, "fresh");
}

static void check_digest(char** v, int p, int a, bool census)
{
    char name[32];
    snprintf(name, sizeof(name), census ? "count-%s" : "%s-0", arm[a]);
    insist(!strcmp(v[0], "files") && !strcmp(v[1], "cold") && project(v[2]) == p &&
           !strcmp(v[3], name) && number(v[4]) == (unsigned)units[p] &&
           number(v[6]) == bytes[p] && !strcmp(v[7], sha[p]), "object digest or order");
}

static void count_sets(void)
{
    FILE* src = file_at("r", "raw/census.tsv");
    FILE* index = file_at("r", "raw/census-out.tsv");
    FILE* out = file_at("w", "memory.tsv");
    fprintf(out, "project\tarm\tunits\tenabled\tassigned\tqueries\tl1_misses\tset_probes\tdir_reads\t"
                 "empty\tinsert_probes\tdir_insert_reads\treads_per_query\tdependent_probes_per_query\t"
                 "store_init_B\tstore_end_B\tdir_init_B\tdir_end_B\tanon_init_B\tanon_end_B\tfields\tobject_B\n");
    char line[8192];
    char* v[20];
    for (int p = 0; p < Projects; p += 1)
    {
        insist(fields(index, line, v, 20) && !strncmp(v[0], "inputs of ", 10), "project list");
        static uint64_t control[MaxUnits][Columns];
        for (int a = 0; a < Arms; a += 1)
        {
            insist(fields(index, line, v, 20) == 8, "missing project");
            check_digest(v, p, a, true);
            uint64_t sum[Columns] = { 0 };
            for (int u = 0; u < units[p]; u += 1)
            {
                insist(fields(src, line, v, 20) == Columns && !strcmp(v[0], "count"), "census row");
                uint64_t x[Columns];
                for (int i = 1; i < Columns; i += 1)
                {
                    x[i] = number(v[i]);
                    sum[i] += x[i];
                    if (a == 0)
                    {
                        control[u][i] = x[i];
                    }
                }
                const int same[] = { 1, 4, 5, 6, 7, 10, 18, 19 };
                for (unsigned i = 0; i < sizeof(same) / sizeof(*same); i += 1)
                {
                    insist(x[same[i]] == control[u][same[i]], "different per-unit work");
                }
                const bool enabled = (a & 1) && (x[1] & (2u | 4u)) && !(x[1] & (64u | 128u));
                insist(x[2] == enabled && x[3] == (enabled ? x[4] : 0) && x[3] <= 8192u, "sets");
                insist(x[8] == (enabled ? x[7] : 0) && x[9] <= x[8] &&
                       x[11] == (enabled ? x[10] : 0), "translation counts");
                insist(x[16] && x[17] && x[19], "missing observation");
            }
            insist(sum[19] == bytes[p], "object bytes");
            fprintf(out, "%s\t%s\t%d", suite[p], arm[a], units[p]);
            for (int i = 2; i < Columns; i += 1)
            {
                if (i == 4)
                {
                    continue;
                }
                if (i == 12)
                {
                    const double n = sum[5] ? (double)sum[5] : 1.;
                    fprintf(out, "\t%.8f\t%.8f", sum[8] / n, (sum[8] - sum[9]) / n);
                }
                fprintf(out, "\t%lu", sum[i]);
            }
            fputc('\n', out);
        }
    }
    insist(!fields(src, line, v, 20) && !fields(index, line, v, 20), "extra child");
    insist(!fclose(src) && !fclose(index) && !fclose(out), "census close");
}

static uint64_t tokens(int p)
{
    FILE* src = file_at("r", "raw/tokens.tsv");
    FILE* out = file_at("r", "raw/tokens-out.tsv");
    char line[8192];
    char* v[20];
    uint64_t sum = 0;
    for (int i = 0; i < units[p]; i += 1)
    {
        insist(fields(src, line, v, 20) == 1, "token count");
        sum += number(v[0]);
    }
    insist(!fields(src, line, v, 20) && sum > 0, "tokens");
    insist(fields(out, line, v, 20) && fields(out, line, v, 20) == 8 &&
           project(v[2]) == p && number(v[4]) == (unsigned)units[p] &&
           number(v[6]) == bytes[p] && !strcmp(v[7], sha[p]), "token digest");
    insist(!fclose(src) && !fclose(out), "token close");
    return sum;
}

static Series data[Projects][Arms][Groups];

static void read_counters(bool cache)
{
    int checked[Projects] = { 0 };
    FILE* src = file_at("r", cache ? "raw/cache.tsv" : "raw/pmu.tsv");
    char line[8192];
    char* v[20];
    int n = 0;
    while ((n = fields(src, line, v, 20)))
    {
        if (!strncmp(v[0], "inputs of ", 10))
        {
            continue;
        }
        insist((n == 8 || n == 16) && !strcmp(v[1], "cold"), "PMU row");
        const int p = project(v[2]);
        insist(cache ? p == project("musl1336") : units[p] > 1, "unexpected PMU project");
        if (n == 8)
        {
            insist(checked[p] < Arms, "extra digest");
            check_digest(v, p, checked[p]++, false);
            continue;
        }
        int a = 0;
        while (a < Arms && strncmp(arm[a], v[3], 2))
        {
            a += 1;
        }
        insist(a < Arms && !strcmp(v[3] + 2, "-0") && number(v[6]) == (unsigned)units[p], "PMU work");
        const int g = group_index(v, n);
        insist(cache ? (g == Fetch || g == Fill || g == L2) : (g == Core || g == Cost), "PMU events");
        consume(&data[p][a][g], v, g);
    }
    for (int p = 0; p < Projects; p += 1)
    {
        if (cache ? p == project("musl1336") : units[p] > 1)
        {
            insist(checked[p] == Arms, "PMU preflight");
        }
    }
    insist(!fclose(src), "PMU source close");
}

static void counters(void)
{
    const int musl = project("musl1336");
    const uint64_t denom = tokens(musl);
    read_counters(false);
    read_counters(true);
    FILE* out = file_at("w", "counters.tsv");
    FILE* norm = file_at("w", "musl.tsv");
    fprintf(out, "project\tarm\tuser_cycles\tuser_ins\tuser_branches\tuser_misses\tall_cycles\t"
                 "kernel_cycles\tkernel_ins\tuser_ops\tuser_IPC\n");
    fprintf(norm, "arm\tpp\tuser_cycles\tuser_ins\tuser_branches\tuser_misses\tall_cycles\t"
                  "kernel_cycles\tkernel_ins\tuser_ops\tIC_misses\tOC_misses\tdecoder\tOC_dispatch\t"
                  "DC_fills\tdemand\tprefetch\tDTLB_misses\tL2DC_access\tL2DC_hit\tL2_fill\twalks\n");
    for (int p = 0; p < Projects; p += 1)
    {
        if (units[p] == 1)
        {
            continue;
        }
        for (int a = 0; a < Arms; a += 1)
        {
            fprintf(out, "%s\t%s", suite[p], arm[a]);
            if (p == musl)
            {
                fprintf(norm, "%s\t%lu", arm[a], denom);
            }
            const int groups[] = { Core, Cost, Fetch, Fill, L2 };
            for (int index = 0; index < (p == musl ? 5 : 2); index += 1)
            {
                const int g = groups[index];
                Series* s = &data[p][a][g];
                insist(s->n == 5, "PMU rounds");
                midpoints(s);
                for (int i = 0; i < Values; i += 1)
                {
                    if (index < 2)
                    {
                        fprintf(out, "\t%.0f", s->mid[i]);
                    }
                    if (p == musl)
                    {
                        fprintf(norm, "\t%.6f", s->mid[i] / denom);
                    }
                }
            }
            if (p == musl)
            {
                fputc('\n', norm);
            }
            const double* core = data[p][a][Core].mid;
            fprintf(out, "\t%.5f\n", core[1] / core[0]);
        }
    }
    insist(!fclose(norm) && !fclose(out), "PMU close");
}

int main(void)
{
    reference();
    count_sets();
    counters();
    return 0;
}
