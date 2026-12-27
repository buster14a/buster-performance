// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Consume the unmodified #6292 kit/whole TSV format. Check every position,
// arm and counter, including the crossover order within each pair.
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    NAMES = 8,
    METRICS = 5,
    PAIRS = 25,
    SEEDS = 12,
};

static const char* const names[] = {
    "st",
    "arithmetic",
    "calls",
    "closures",
    "strings",
    "tables",
    "rad",
    "link",
    "lua-all",
};
static const char* const metrics[] = {
    "ms",
    "cycles",
    "instructions",
    "branches",
    "misses",
};

static double samples[NAMES][METRICS][SEEDS][2][PAIRS];

static void check(bool valid, const char* message, int row)
{
    if (!valid)
    {
        fprintf(stderr, "%s at row %d\n", message, row);
        exit(1);
    }
}

static int order(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static double estimate(int b, int e, int p, int a, int pairs, bool seeded)
{
    const int first = b == NAMES ? 1 : b;
    const int last = b == NAMES ? 5 : b;
    double sum = 0;
    for (int j = first; j <= last; j += 1)
    {
        double* const s = samples[j][e][p][a];
        if (seeded)
        {
            for (int r = 0; r < pairs; r += 1)
            {
                sum += s[r] / pairs;
            }
        }
        else
        {
            qsort(s, pairs, sizeof(*s), order);
            sum += s[pairs / 2];
        }
    }
    return sum;
}

static void read_samples(int layouts, int pairs, int programs, bool seeded)
{
    int n = 0;
    char line[1024];
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        char arm[16];
        char name[32];
        int pad;
        int round;
        unsigned long t[17];
        char junk;
        const int fields = sscanf(line, "%15s %31s %d %d %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %lu %c",
                                  arm, name, &pad, &round, &t[0], &t[1], &t[2], &t[3], &t[4], &t[5], &t[6], &t[7], &t[8], &t[9],
                                  &t[10], &t[11], &t[12], &t[13], &t[14], &t[15], &t[16], &junk);
        check(fields == 21 && strchr(line, '\n') != NULL, "malformed record", n + 1);
        const int p = n / (2 * programs * pairs);
        const int r = n / (2 * programs) % pairs;
        const int b = n / 2 % programs;
        check(p < layouts && pad == (seeded ? p + 1 : p * 3) && round == r && strcmp(name, names[b]) == 0,
              "wrong placement, round or program", n + 1);
        const int a = (pad + b + r / 2 + r % 2 + n % 2) % 2;
        check(strcmp(arm, a == 0 ? "base" : "head") == 0, "wrong interleave", n + 1);
        check(t[0] != 0 && t[0] < 10000000000ul, "bad time", n + 1);
        samples[b][0][p][a][r] = (double)t[0] / 1e6;
        for (int k = 0; k < 4; k += 1)
        {
            const unsigned long* const v = &t[5 + 3 * k];
            check(v[0] > 0 && v[1] > 0 && v[1] < 60000000000ul && v[2] <= v[1] && v[2] * 1000 >= v[1] * 995,
                  "bad coverage", n + 1);
            samples[b][k + 1][p][a][r] = (double)v[0];
        }
        n += 1;
    }
    check(!ferror(stdin) && n == 2 * layouts * pairs * programs, "incomplete set", n + 1);
}

int main(int argc, char** argv)
{
    check(argc == 2, "usage: runtime guard|seven|seeds", 0);
    const bool seeded = strcmp(argv[1], "seeds") == 0;
    const bool seven = strcmp(argv[1], "seven") == 0;
    check(seeded || seven || strcmp(argv[1], "guard") == 0, "unknown mode", 0);
    const int pairs = seeded ? 6 : PAIRS;
    const int layouts = seeded ? SEEDS : 3;
    const int programs = seven ? 7 : NAMES;
    read_samples(layouts, pairs, programs, seeded);
    puts("program\tmetric\tlayout\tbase\thead\thead/base\tratio_se\tlimit\tresult");
    int failures = 0;
    for (int b = 0; b < programs + (int)seeded; b += 1)
    {
        const double limit = b >= 1 && b <= 5 ? 1.02 : 1.01;
        for (int e = 0; e < METRICS; e += 1)
        {
            double ratios[SEEDS];
            double base = 0;
            double head = 0;
            double total = 0;
            for (int p = 0; p < layouts; p += 1)
            {
                const double x = estimate(b, e, p, 0, pairs, seeded);
                const double y = estimate(b, e, p, 1, pairs, seeded);
                ratios[p] = y / x;
                base += x / layouts;
                head += y / layouts;
                total += seeded ? ratios[p] : log(ratios[p]);
                printf("%s\t%s\t%d\t%.6f\t%.6f\t%.8f\t-", names[b], metrics[e], seeded ? p + 1 : p * 3, x, y, ratios[p]);
                if (!seeded && e == 0)
                {
                    failures += ratios[p] > limit;
                    printf("\t%.2f\t%s\n", limit, ratios[p] <= limit ? "pass" : "over");
                }
                else
                {
                    puts("\t-\t-");
                }
            }
            if (seeded)
            {
                const double mean = total / layouts;
                double sum_sq = 0;
                for (int p = 0; p < layouts; p += 1)
                {
                    const double diff = ratios[p] - mean;
                    sum_sq += diff * diff;
                }
                printf("%s\t%s\tmean\t%.6f\t%.6f\t%.8f\t%.8f", names[b], metrics[e], base, head, mean,
                       sqrt(sum_sq / (layouts * (layouts - 1))));
                if (e == 1)
                {
                    failures += mean > limit;
                    printf("\t%.2f\t%s\n", limit, mean <= limit ? "pass" : "over");
                }
                else
                {
                    puts("\t-\t-");
                }
            }
            else
            {
                printf("%s\t%s\tgeomean\t-\t-\t%.8f\t-\t-\t-\n", names[b], metrics[e], exp(total / layouts));
            }
        }
    }
    return failures == 0 ? 0 : 2;
}
