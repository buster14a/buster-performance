// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Symbol-level samples from complete native invocations. PMU skid and
// out-of-line helpers limit the attribution. Filter to the compiler DSO.
#include "read.h"

enum { Symbols = 4096, Name = 256, Top = 30 };
static char symbol[Symbols][Name];
static uint64_t count[Symbols][2];
static int order[Symbols];
static int n;
static int key;

static int find(const char* label)
{
    int slot = 0;
    while (slot < n && strcmp(label, symbol[slot]))
    {
        ++slot;
    }
    if (slot == n)
    {
        insist(n < Symbols && strlen(label) < Name, "symbol count");
        strcpy(symbol[n++], label);
    }
    return slot;
}

static int decreasing(const void* a, const void* b)
{
    const int x = *(const int*)a;
    const int y = *(const int*)b;
    const uint64_t i = count[x][key];
    const uint64_t j = count[y][key];
    return i == j ? strcmp(symbol[x], symbol[y]) : (i > j ? -1 : 1);
}

static double measure(const char* mode, const char* project_name, const char* quantity)
{
    FILE* f = file_at("r", "tables/metrics.tsv");
    char line[8192];
    char* k[24];
    double r = -1.;
    while (fields(f, line, k, 24))
    {
        if (!strcmp(k[0], mode) && !strcmp(k[1], project_name) && !strcmp(k[2], quantity))
        {
            r = atof(k[5]);
        }
    }
    insist(r > 0., "PMU metric");
    fclose(f);
    return r;
}

static void build(FILE* out, FILE* totals, const char* driver, const char* mode, int p)
{
    n = 0;
    memset(count, 0, sizeof(count));
    const char* activity[] = { "cycles", "branch-misses" };
    uint64_t sum[] = { 0u, 0u };
    const char* project_name = suite[p];
    const double all = measure(mode, project_name, "cy_all");
    const double user = measure(mode, project_name, "cy_u");
    const double misses = measure(mode, project_name, "misp_u");
    const int runs[] = { 31, 67, 31, 11, 67, 11, 31, 31 };
    for (int j = 0; j < 2; ++j)
    {
        FILE* file = file_at("r", "data/p.%s.%s.%s", driver, project_name, activity[j]);
        char line[1024];
        while (fgets(line, sizeof(line), file))
        {
            char label[Name];
            unsigned long c;
            insist(sscanf(line, "%lu %255s", &c, label) == 2, "perf script");
            const int h = find(label);
            count[h][j] += c;
            sum[j] += c;
        }
        insist(feof(file) && sum[j], "profile completeness");
        fclose(file);
    }
    for (int i = 0; i < n; ++i)
    {
        order[i] = i;
    }
    for (key = 0; key < 2; ++key)
    {
        qsort(order, n, sizeof(order[0]), decreasing);
        double total = 0.;
        double top_five = 0.;
        double top_ten = 0.;
        int half = 0;
        int nine = 0;
        for (int i = 0; i < n; ++i)
        {
            const int o = order[i];
            const double a = (double)count[o][0] / sum[0];
            const double b = (double)count[o][1] / sum[1];
            if (i < Top)
            {
                fprintf(out, "%s\t%s\t%s\t%d\t%s\t%lu\t%lu\t%.7f\t%.7f\t%.7f\t%.5f\t%.2f\n",
                        mode, project_name, activity[key], i + 1, symbol[o], count[o][0], count[o][1],
                        a, b, a * user / all, a * user / 1e6, b * misses);
            }
            half += total < .5;
            nine += total < .9;
            total += key ? b : a;
            if (i == 4)
            {
                top_five = total;
            }
            if (i == 9)
            {
                top_ten = total;
            }
        }
        insist(fabs(1. - total) < 1e-6 && nine, "samples");
        const int e = find("wf_eval_expr");
        const double t = (double)count[e][key] / sum[key];
        const double scaled = key ? 1879. / misses : 113711. / user;
        fprintf(totals, "%s\t%s\t%s\t%d\t%lu\t%.6f\t%s\t%.6f\t%.6f\t%.6f\t%d\t%d\t%.6f\t%.6f\n",
                mode, project_name, activity[key], runs[p], sum[key], sum[key] * scaled / runs[p],
                symbol[order[0]], (double)count[order[0]][key] / sum[key], top_five,
                top_ten, half, nine, t, key ? 0. : 1. / (1. - t * user / all));
    }
}

int main(void)
{
    FILE* dest = file_at("w", "tables/profile.tsv");
    FILE* summary = file_at("w", "tables/concentration.tsv");
    fputs("mode\tproject\trank_by\trank\tsymbol\tcycles_samples\tmiss_samples\tuser_cycles_share"
          "\tuser_miss_share\tall_cycle_share\tapprox_Mcy_u\tapprox_misses_u\n", dest);
    fputs("mode\tproject\tevent\truns\tsamples\tperiod_scaled_over_pmu\tfirst\tfirst_share\tfive_share"
          "\tten_share\tn50\tn90\texpr_share\tfree_eval_x_if_cycles\n", summary);
    for (int i = 0; i < Projects; ++i)
    {
        build(dest, summary, "buster-wf-cc", "batch", i);
        if (i >= 2 && i <= 4)
        {
            build(dest, summary, "strict", "strict", i);
        }
    }
    insist(!fclose(dest) && !fclose(summary), "files");
    return 0;
}
