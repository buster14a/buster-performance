// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Aggregate the three multi-TU suites, in native corpus order. Each census
// run was in cold mode. mincore ranges can overlap or include an entire THP.
#include "read.h"

enum { Width = 25, Max = 32, Tiers = 5, Rows = 1600 };
static const char* const tier[Tiers] = { "all", "tiny", "medium", "dense", "large" };
static uint64_t expected[Rows][3];

typedef struct Population Population;
struct Population
{
    int n;
    uint64_t sum[Width];
    double faults[Rows];
};

static void summarize(FILE* dest, const char* variant, int p, int level, Population* group)
{
    const int n = group->n;
    if (n > 0)
    {
        const double p10 = quantile(group->faults, n, 0.1);
        const double med = quantile(group->faults, n, 0.5);
        const double p90 = quantile(group->faults, n, 0.9);
        fprintf(dest, "%s\t%s\t%s\t%d\t%lu\t%.2f\t%.2f\t%.2f", variant, suite[p], tier[level], n,
                group->sum[8], p10, med, p90);
        for (int j = 3; j < Width; ++j)
        {
            fprintf(dest, "\t%.3f", group->sum[j] / (double)n);
        }
        fputc('\n', dest);
        if (!level)
        {
            printf("%-12s %-9s mean %.2f faults, %.2f member pages, %.2f tile pages, %.2f dir entries\n",
                   variant, suite[p], group->sum[8] / (double)n, group->sum[10] / (double)n, group->sum[12] / (double)n,
                   group->sum[17] / (double)n);
        }
    }
}

static void census(FILE* dest, const char* name, bool first)
{
    FILE* f = file_at("r", "data/%s.pages", name);
    int line = 0;
    char buf[8192];
    char* v[Max];
    for (int p = 2; p < 5; ++p)
    {
        Population distribution[Tiers] = {0};
        for (int u = 0; u < units[p]; ++u)
        {
            insist(fields(f, buf, v, Max) == Width && !strcmp(v[0], "page"), "page count");
            const uint64_t row[3] = { number(v[2]), number(v[23]), number(v[24]) };
            if (first)
            {
                memcpy(expected[line], row, sizeof(row));
            }
            insist(!memcmp(expected[line], row, sizeof(row)), "flags, output size or structs changed");
            ++line;
            const int level = (row[0] & 2) ? 1 : (row[0] & 128) ? 3 : (row[0] & 4) ? 2 : 4;
            for (int j = 0; j <= 1; ++j)
            {
                Population* g = distribution + (j ? level : 0);
                g->faults[g->n++] = (double)number(v[8]);
                for (int k = 3; k < Width; ++k)
                {
                    g->sum[k] += number(v[k]);
                }
            }
        }
        for (int k = 0; k < Tiers; ++k)
        {
            summarize(dest, name, p, k, distribution + k);
        }
    }
    insist(!fields(f, buf, v, Max), "extra rows");
    fclose(f);
}

int main(int argc, char** argv)
{
    insist(argc > 1, "pagestats mcstock mcdrawer ...");
    FILE* dest = file_at("w", "tables/pages.tsv");
    fputs("driver\tproject\tclass\tn\ttotal_faults\tp10\tmedian\tp90\tbefore_tables\thot_used\thot_cap\tvfs_used_init"
          "\tafter_init\tfaults\troot\tmembers\tlabels\ttile\tvfs\tl2\tsrc\tslab\tdirty_sets\tvfs_used\tvfs_floor"
          "\tvfs_populated\tt1s_shift\tt1_shift\tobject_B\tstructs\n", dest);
    for (int i = 1; i < argc; ++i)
    {
        census(dest, argv[i], i == 1);
    }
    insist(!fclose(dest), "page table");
    return 0;
}
