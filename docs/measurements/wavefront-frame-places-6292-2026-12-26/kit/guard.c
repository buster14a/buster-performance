// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read the guard or matched-address runs from kit/whole on stdin. Require all 25 complete pairs per workload and placement.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    ROUNDS = 25,
    LAYOUTS = 4,
    WORKLOADS = 7,
    METRICS = 3,
};
static const char* const matched[] = { "calls", "closures", "tables" };
static const char* const programs[] = { "st", "arithmetic", "calls", "closures", "strings", "tables", "rad" };
static const char* const units[] = { "ms", "cycles", "instructions" };
static double times[WORKLOADS][METRICS][LAYOUTS][2][ROUNDS];

static void check(int ok)
{
    if (!ok)
    {
        fprintf(stderr, "missing or invalid samples\n");
        exit(1);
    }
}

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    check(argc == 1 || (argc == 2 && !strcmp(argv[1], "control")));
    const int control = argc == 2;
    const int layouts = control ? 4 : 3;
    const int workloads = control ? 3 : 7;
    const char* const* names = control ? matched : programs;
    char line[1024];
    int count = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        char arm[16];
        char name[32];
        int pad;
        int r;
        double wall;
        double cycles;
        double instructions;
        check(sscanf(line, "%15s %31s %d %d %lf %*s %*s %*s %*s %lf %*s %*s %lf",
                     arm, name, &pad, &r, &wall, &cycles, &instructions) == 7);
        const int a = strcmp(arm, "head") == 0;
        const int p = control ? pad - 72 : pad / 3;
        check((a || !strcmp(arm, "base")) && (control || pad % 3 == 0) && p >= 0 && p < layouts && r >= 0 && r < ROUNDS);
        int b = 0;
        while (b < workloads && strcmp(name, names[b]))
        {
            b += 1;
        }
        check(b < workloads && times[b][0][p][a][r] == 0 && wall > 0 && cycles > 0 && instructions > 0);
        times[b][0][p][a][r] = wall / 1e6;
        times[b][1][p][a][r] = cycles;
        times[b][2][p][a][r] = instructions;
        count += 1;
    }
    check(!ferror(stdin) && count == ROUNDS * 2 * layouts * workloads);
    puts("program\tmetric\tlayout\tbase\thead\thead/base");
    for (int b = 0; b < workloads; b += 1)
    {
        for (int e = 0; e < METRICS; e += 1)
        {
            double total = 0;
            for (int p = 0; p < layouts; p += 1)
            {
                double median[2];
                for (int a = 0; a < 2; a += 1)
                {
                    double* values = times[b][e][p][a];
                    qsort(values, ROUNDS, sizeof(*values), compare);
                    median[a] = values[ROUNDS / 2];
                }
                const double ratio = median[1] / median[0];
                printf("%s\t%s\t%d\t%.6f\t%.6f\t%.8f\n", names[b], units[e], control ? 72 + p : p * 3, median[0], median[1], ratio);
                total += log(ratio);
            }
            printf("%s\t%s\tgeomean\t-\t-\t%.8f\n", names[b], units[e], exp(total / layouts));
        }
    }
    return 0;
}
