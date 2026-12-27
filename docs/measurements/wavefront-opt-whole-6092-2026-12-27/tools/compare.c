// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare one arm with each other arm in the published whole-report layout table.
// The unit of pairing is the layout. Never give the five Lua scripts five votes
// in the six-program score. Keep the older SQLite + five scripts score separate.
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_ARMS = 12,
    LAYOUTS = 8,
    METRICS = 5,
    SQLITE = 0,
    LUA = 5,
    SIX = 11,
    SQLITE_SCRIPTS,
    SCORES,
};

static const char* const names[SCORES] = {
    "st",
    "bz",
    "zl",
    "rad",
    "link",
    "lua",
    "arithmetic",
    "calls",
    "closures",
    "strings",
    "tables",
    "six",
    "st+5scripts",
};

static double measurements[MAX_ARMS][SIX][LAYOUTS][METRICS];
static int line_no;

static void check(bool valid, const char* what)
{
    if (!valid)
    {
        fprintf(stderr, "line %d, %s\n", line_no, what);
        exit(1);
    }
}

static void read_table(int arms, char** labels)
{
    char line[1024];
    line_no = 1;
    check(fgets(line, sizeof(line), stdin) != NULL &&
          strcmp(line, "arm\tworkload\tlayout\twall_ms\tcycles\tinstructions\tbranches\tmisses\tspeedup\n") == 0,
          "expected whole-report layouts");
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        line_no += 1;
        char arm[64];
        char name[64];
        unsigned layout = 0;
        double v[METRICS];
        double speedup = 0;
        int end = 0;
        const int fields = sscanf(line, "%63s%63s%u%lf%lf%lf%lf%lf%lf %n", arm, name, &layout,
                                  &v[0], &v[1], &v[2], &v[3], &v[4], &speedup, &end);
        check(fields == 9 && layout < LAYOUTS && line[end] == '\0' && strchr(line, '\n') != NULL, "invalid row");
        check(isfinite(speedup) && speedup > 0, "invalid speedup");
        int a = 0;
        int p = 0;
        while (a < arms && strcmp(arm, labels[a]) != 0)
        {
            a += 1;
        }
        while (p < SIX && strcmp(name, names[p]) != 0)
        {
            p += 1;
        }
        check(a < arms && p < SIX, "unknown arm or workload");
        double* const dest = measurements[a][p][layout];
        check(dest[0] == 0, "duplicate layout");
        for (int j = 0; j < METRICS; j += 1)
        {
            check(isfinite(v[j]) && v[j] > 0, "invalid metric");
            dest[j] = v[j];
        }
    }
    check(!ferror(stdin) && line_no == 1 + arms * SIX * LAYOUTS, "incomplete layout data");

    // Wall times are printed to a nanosecond. Counts are integers or half integers.
    for (int a = 0; a < arms; a += 1)
    {
        for (int k = 0; k < LAYOUTS; k += 1)
        {
            for (int j = 0; j < METRICS; j += 1)
            {
                double sum = 0;
                for (int p = LUA + 1; p < SIX; p += 1)
                {
                    sum += measurements[a][p][k][j];
                }
                check(fabs(measurements[a][LUA][k][j] - sum) <= (j == 0 ? 0.0000031 : 0), "Lua sum mismatch");
            }
        }
    }
}

static double log_value(int arm, int score, int layout, int metric)
{
    double value = 0;
    if (score < SIX)
    {
        value = log(measurements[arm][score][layout][metric]);
    }
    else
    {
        int count = 0;
        for (int p = 0; p < SIX; p += 1)
        {
            const bool included = score == SIX ? p <= LUA : (p == SQLITE || p > LUA);
            if (included)
            {
                value += log(measurements[arm][p][layout][metric]);
                count += 1;
            }
        }
        check(count == 6, "score weights");
        value /= count;
    }
    return value;
}

static void report(char** labels, int ref, int score)
{
    double totals[METRICS] = { 0 };
    double arm_wall = 0;
    double ref_wall = 0;
    double low = INFINITY;
    double high = -INFINITY;
    int wins = 0;
    for (int k = 0; k < LAYOUTS; k += 1)
    {
        for (int j = 0; j < METRICS; j += 1)
        {
            const double a = log_value(0, score, k, j);
            const double b = log_value(ref, score, k, j);
            const double delta = a - b;
            totals[j] += delta;
            if (j == 0)
            {
                arm_wall += a;
                ref_wall += b;
                low = fmin(low, delta);
                high = fmax(high, delta);
                wins += delta < 0;
            }
        }
    }
    printf("%s\t%s\t%s\t", labels[0], labels[ref], names[score]);
    if (score < SIX)
    {
        printf("%.6f\t%.6f\t", exp(arm_wall / LAYOUTS), exp(ref_wall / LAYOUTS));
    }
    else
    {
        printf("-\t-\t");
    }
    for (int j = 0; j < METRICS; j += 1)
    {
        printf("%.7f\t", exp(totals[j] / LAYOUTS));
    }
    // Dropping the largest log ratio gives the smallest remaining mean.
    printf("%.7f\t%.7f\t%d\t%.7f\t%.7f\n", exp(low), exp(high), wins,
           exp((totals[0] - high) / (LAYOUTS - 1)), exp((totals[0] - low) / (LAYOUTS - 1)));
}

int main(int argc, char** argv)
{
    const int arms = argc - 1;
    char** const labels = argv + 1;
    check(arms >= 2 && arms <= MAX_ARMS, "usage: compare ARM REF [REF...] < layouts.tsv");
    for (int a = 0; a < arms; a += 1)
    {
        for (int b = 0; b < a; b += 1)
        {
            check(strcmp(labels[a], labels[b]) != 0, "duplicate arm");
        }
    }
    read_table(arms, labels);
    puts("arm\tref\tworkload\tarm_ms\tref_ms\twall_ratio\tcycles_ratio\tinstructions_ratio\tbranches_ratio\tmisses_ratio\twall_low\twall_high\twins_8\tomit_one_low\tomit_one_high");
    for (int ref = 1; ref < arms; ref += 1)
    {
        for (int score = 0; score < SCORES; score += 1)
        {
            report(labels, ref, score);
        }
    }
    check(fflush(stdout) == 0 && !ferror(stdout), "write");
    return 0;
}
