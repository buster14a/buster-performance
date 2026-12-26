// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read extra-1.tsv, extra-8.tsv and extra-40.tsv in that order. One sample per fresh invocation.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LAYOUTS = 72, SCRIPTS = 5, EVENTS = 5, REPEATS = 16 };
static double times[LAYOUTS][SCRIPTS][EVENTS][2][REPEATS];
static const char* const names[] = { "calls", "closures", "strings", "tables", "arithmetic" };
static const char* const events[] = { "ms", "cycles", "instructions", "branches", "misses" };

static void check(int ok)
{
    if (!ok)
    {
        fprintf(stderr, "bad or incomplete Lua data\n");
        exit(1);
    }
}

static double midpoint(int k, int b, int e, int a)
{
    const int n = k == 1 ? 16 : 4;
    double* x = times[k][b][e][a];
    for (int i = 0; i < n; i += 1)
    {
        const double t = x[i];
        check(t > 0);
        int j = i;
        while (j > 0 && t < x[j - 1])
        {
            x[j] = x[j - 1];
            j -= 1;
        }
        x[j] = t;
    }
    return (x[n / 2 - 1] + x[n / 2]) * 0.5;
}

int main(void)
{
    char arm[64];
    char script[64];
    int k = 0;
    int r = 0;
    double x[17];
    while (scanf("%63s%63s%d%d", arm, script, &k, &r) == 4)
    {
        const int a = strcmp(arm, "head") == 0 ? 1 : strcmp(arm, "base") == 0 ? 0 : -1;
        int b = 0;
        while (b < SCRIPTS && strcmp(script, names[b]) != 0)
        {
            b += 1;
        }
        check(a >= 0 && b < SCRIPTS && (k == 1 || (k >= 8 && k < LAYOUTS)) && r >= 0 && r < (k == 1 ? 16 : 4));
        for (int i = 0; i < 17; i += 1)
        {
            check(scanf("%lf", &x[i]) == 1);
        }
        for (int e = 0; e < EVENTS; e += 1)
        {
            check(times[k][b][e][a][r] == 0);
            times[k][b][e][a][r] = e == 0 ? x[0] / 1e6 : x[2 + 3 * e];
        }
    }
    check(feof(stdin));
    puts("script\tevent\tset\tbase\thead\thead_over_base\tbest\tworst\tworst_layout\twins");
    fprintf(stderr, "script\tevent\tlayout\tbase\thead\thead_over_base\n");
    for (int b = 0; b < SCRIPTS; b += 1)
    {
        for (int e = 0; e < EVENTS; e += 1)
        {
            for (int many = 0; many <= 1; many += 1)
            {
                const int start = many ? 8 : 1;
                const int count = many ? 64 : 1;
                double main_log = 0;
                double head_log = 0;
                double best = 100;
                double worst = 0;
                int where = -1;
                int wins = 0;
                for (int i = start; i < start + count; i += 1)
                {
                    const double main = midpoint(i, b, e, 0);
                    const double head = midpoint(i, b, e, 1);
                    const double ratio = head / main;
                    main_log += log(main);
                    head_log += log(head);
                    wins += head < main;
                    best = fmin(best, ratio);
                    where = ratio > worst ? i : where;
                    worst = fmax(worst, ratio);
                    fprintf(stderr, "%s\t%s\t%d\t%.6f\t%.6f\t%.8f\n", names[b], events[e], i, main, head, ratio);
                }
                printf("%s\t%s\t%s\t%.6f\t%.6f\t%.8f\t%.8f\t%.8f\t%d\t%d\n", names[b], events[e], many ? "8-71" : "1",
                       exp(main_log / count), exp(head_log / count), exp((head_log - main_log) / count), best, worst, where, wins);
            }
        }
    }
    return 0;
}
