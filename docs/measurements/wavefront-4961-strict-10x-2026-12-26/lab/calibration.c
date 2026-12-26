// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Calibration runs use the same context and output volumes as main.
// A ratio is a budget comparison. It is not a speedup for a compiler.
#include "read.h"

enum { MaxArms = 16 };
static Series samples[MaxArms][Cost + 1];
static int count;
static char labels[MaxArms][64];
static int arm_index(const char* label)
{
    int a = 0;
    while (a < count && strcmp(labels[a], label))
    {
        ++a;
    }
    insist(a < MaxArms && strlen(label) < sizeof(labels[a]), "arm");
    if (a == count)
    {
        strcpy(labels[a], label);
        ++count;
    }
    return a;
}

static void row(FILE* out, const char* run, const char* mode, int p)
{
    insist(count > 0 && !strcmp(labels[0], "buster-wf-cc"), "need main first");
    for (int a = 0; a < count; ++a)
    {
        Series* s = samples[a];
        for (int g = 0; g <= Cost; ++g)
        {
            insist(s[g].n == samples[0][Time].n, "incomplete");
            midpoints(&s[g]);
        }
        const double ns = s[Time].mid[0];
        const double cy = s[Cost].mid[0];
        const int n = s[Time].n;
        const double base = samples[0][Time].mid[0];
        const double budget = samples[0][Cost].mid[0] / 10.;
        fprintf(out, "%s\t%s\t%s\t%s\t%d\t%.8f\t%.8f\t%.8f\t%.8f\t%.3f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\t%.5f\n",
                run, mode, suite[p], labels[a], n, s[Time].x[0][0]/1e6, quantile(s[Time].x[0], n, .1)/1e6, ns/1e6,
                quantile(s[Time].x[0], n, .9)/1e6, ns/units[p], base/ns, cy/1e6, s[Cost].mid[1]/1e6, s[Core].mid[0]/1e6,
                s[Cost].mid[2]/1e6, s[Cost].mid[3]/1e6, budget/1e6, (budget-cy)/1e6, (budget-cy)/units[p]);
    }
    count = 0;
    memset(samples, 0, sizeof(samples));
}

static void run(FILE* out, const char* name, const char* mode)
{
    FILE* f = file_at("r", "data/%s.%s", name, mode);
    char line[8192];
    char* v[20];
    int n = 0;
    int p = -1;
    while ((n = fields(f, line, v, 20)))
    {
        if (!strcmp(v[0], "sample"))
        {
            const int g = group_index(v, n);
            insist(g <= Cost && !strcmp(mode, v[1]), "unexpected counter or mode");
            const int current = project(v[2]);
            if (p != current)
            {
                if (p >= 0)
                {
                    row(out, name, mode, p);
                }
                p = current;
            }
            consume(&samples[arm_index(v[3])][g], v, g);
        }
    }
    insist(p >= 0, "rows");
    row(out, name, mode, p);
    fclose(f);
}

int main(int argc, char** argv)
{
    FILE* out = file_at("w", "tables/io.tsv");
    fprintf(out, "run\tmode\tproject\tarm\tn\tmin_ms\tp10_ms\tms\tp90_ms\tns_tu\tmain_over_ms\tMcy\tMcy_k\tMcy_u\tMins_k\tMops_u\tbudget_Mcy\tleft_Mcy\tleft_cy_tu\n");
    for (int i = 1; i < argc; ++i)
    {
        run(out, argv[i], "batch");
        run(out, argv[i], "cold");
    }
    insist(argc > 1 && fclose(out) == 0, "calibration");
    return 0;
}
