// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare paired layout medians. Usage: analysis runs.tsv compile.tsv
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LAYOUTS = 33, ROUNDS = 32, METRICS = 4, CASES = 8 };
static const char* const cases[CASES] = { "calls", "tables", "strings", "arithmetic", "closures", "sqlite", "compile-sqlite", "compile-lua" };
static const char* const metrics[METRICS] = { "task-clock", "cycles", "instructions", "branch-misses" };
static double results[CASES][LAYOUTS][2][ROUNDS][METRICS];

static int compare(const void* a, const void* b)
{
    const double left = *(const double*)a;
    const double right = *(const double*)b;
    return (left > right) - (left < right);
}

static bool load(const char* path, bool compile)
{
    FILE* file = fopen(path, "r");
    char line[256];
    bool good = file != NULL;
    unsigned rows = 0;
    while (good && fgets(line, sizeof(line), file) != NULL)
    {
        char workload[32];
        char variant[16];
        unsigned layout;
        unsigned round;
        double values[METRICS];
        const int fields = sscanf(line, "%31s %u %u %15s %lf %lf %lf %lf", workload, &layout, &round, variant, values, values + 1, values + 2, values + 3);
        unsigned test = CASES;
        if (fields == 8)
        {
            for (unsigned i = 0; i < CASES; i += 1)
            {
                const char* name = compile && i >= 6 ? cases[i] + sizeof("compile-") - 1 : cases[i];
                if ((i >= 6) == compile && strcmp(workload, name) == 0)
                {
                    test = i;
                }
            }
        }
        const unsigned side = fields != 8 ? 2 : strcmp(variant, "base") == 0 ? 0 : strcmp(variant, "hot") == 0 ? 1 : 2;
        good = test < CASES && layout < LAYOUTS && round < ROUNDS && side < 2 && results[test][layout][side][round][0] == 0;
        for (unsigned m = 0; good && m < METRICS; m += 1)
        {
            good = values[m] > 0;
            results[test][layout][side][round][m] = values[m];
        }
        rows += good;
    }
    good = good && rows != 0 && !ferror(file);
    if (file != NULL)
    {
        fclose(file);
    }
    return good;
}

static double median(double* values, unsigned count)
{
    qsort(values, count, sizeof(*values), compare);
    return count % 2 != 0 ? values[count / 2] : (values[count / 2 - 1] + values[count / 2]) * 0.5;
}

static bool report(unsigned test, bool total_lua)
{
    bool valid = true;
    const bool compile = test >= 6;
    const unsigned layouts = compile ? 1 : test == 5 ? 32 : 33;
    printf("%s\n", total_lua ? "Lua total" : cases[test]);
    for (unsigned m = 0; valid && m < METRICS; m += 1)
    {
        double effects[LAYOUTS] = { 0 };
        double base_mean = 0;
        double hot_mean = 0;
        unsigned pairs = 0;
        unsigned worse = 0;
        const unsigned first_test = total_lua ? 0 : test;
        const unsigned past_test = total_lua ? 5 : test + 1;
        for (unsigned l = 0; l < layouts; l += 1)
        {
            double scores[2] = { 0 };
            double compile_effects[ROUNDS];
            for (unsigned workload = first_test; valid && workload < past_test; workload += 1)
            {
                unsigned n = 0;
                double base[ROUNDS];
                double hot[ROUNDS];
                for (unsigned r = 0; valid && r < ROUNDS; r += 1)
                {
                    const double a = results[workload][l][0][r][m];
                    const double b = results[workload][l][1][r][m];
                    valid = (a == 0) == (b == 0);
                    if (valid && a != 0)
                    {
                        base[n] = a;
                        hot[n] = b;
                        compile_effects[n] = 100.0 * log(b / a);
                        n += 1;
                    }
                }
                valid = valid && n != 0 && (pairs == 0 || pairs == n);
                if (valid)
                {
                    pairs = n;
                    scores[0] += median(base, n);
                    scores[1] += median(hot, n);
                }
            }
            if (valid)
            {
                base_mean += scores[0];
                hot_mean += scores[1];
                effects[l] = 100.0 * log(scores[1] / scores[0]);
                worse += effects[l] > 0;
            }
            if (compile && valid)
            {
                memcpy(effects, compile_effects, pairs * sizeof(*effects));
            }
        }
        if (valid)
        {
            const unsigned n = compile ? pairs : layouts;
            double mean = 0;
            double sum_sq = 0;
            for (unsigned i = 0; i < n; i += 1)
            {
                mean += effects[i] / n;
            }
            for (unsigned i = 0; i < n; i += 1)
            {
                const double delta = effects[i] - mean;
                sum_sq += delta * delta;
            }
            const double critical = compile ? 2.145 : n == 32 ? 2.040 : 2.037;
            const double half = n > 1 ? critical * sqrt(sum_sq / ((n - 1) * n)) : 0;
            printf("  %-14s %+6.2f%% [%+.2f,%+.2f]  %.0f -> %.0f", metrics[m], mean, mean - half, mean + half, base_mean / layouts, hot_mean / layouts);
            if (!compile)
            {
                printf("  higher %u/%u", worse, layouts);
            }
            printf("  %u paired rounds\n", pairs);
        }
    }
    return valid;
}

int main(int argc, char** argv)
{
    bool good = argc == 3 && load(argv[1], false) && load(argv[2], true);
    for (unsigned i = 0; good && i < CASES; i += 1)
    {
        good = report(i, false);
        if (i == 4 && good)
        {
            good = report(i, true);
        }
    }
    return good ? 0 : 1;
}
