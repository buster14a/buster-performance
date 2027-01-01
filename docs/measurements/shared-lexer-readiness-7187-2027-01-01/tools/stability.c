// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Split the existing trial into all four physical copies per arm.
// The main reader checks the full order, inodes, hashes and rusage receipts.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    BUSTER_PROGRAMS = 7,
    BUSTER_COPIES = 4,
    BUSTER_INPUTS = 220,
    BUSTER_REPS = BUSTER_PROGRAMS * BUSTER_COPIES,
};

typedef struct Samples Samples;
struct Samples
{
    int all[BUSTER_REPS];
    int copies[BUSTER_COPIES][BUSTER_PROGRAMS];
    int median[BUSTER_COPIES];
    int min;
    int max;
};

static void check(bool valid, const char* message)
{
    if (!valid)
    {
        fprintf(stderr, "copy check failed: %s\n", message);
        exit(2);
    }
}

static int order(const void* a, const void* b)
{
    const int x = *(const int*)a;
    const int y = *(const int*)b;
    return (x > y) - (x < y);
}

static double summarize(Samples* s)
{
    s->min = 10000;
    for (int i = 0; i < BUSTER_COPIES; i += 1)
    {
        qsort(s->copies[i], BUSTER_PROGRAMS, sizeof(int), order);
        const int median = s->copies[i][BUSTER_PROGRAMS / 2];
        s->median[i] = median;
        if (median < s->min)
        {
            s->min = median;
        }
        if (median > s->max)
        {
            s->max = median;
        }
    }
    qsort(s->all, BUSTER_REPS, sizeof(int), order);
    return 0.5 * (s->all[BUSTER_REPS / 2 - 1] + s->all[BUSTER_REPS / 2]);
}

static void position(int level, int pad)
{
    Samples observations[2][BUSTER_INPUTS] = { 0 };
    char path[128];
    snprintf(path, sizeof(path), "units/O%d-p%d/units.tsv", level, pad);
    FILE* const file = fopen(path, "r");
    check(file != NULL, path);
    char line[1024];
    for (int k = 0; k < BUSTER_REPS; k += 1)
    {
        for (int j = 0; j < BUSTER_PROGRAMS; j += 1)
        {
            const int arm = (j - k % BUSTER_PROGRAMS + BUSTER_PROGRAMS) % BUSTER_PROGRAMS;
            const int copy = (k / BUSTER_PROGRAMS + k % BUSTER_PROGRAMS) % BUSTER_COPIES;
            const int side = arm - 5;
            check(fgets(line, sizeof(line), file) && !strncmp(line, "# slot ", 7), path);
            if (side >= 0)
            {
                char expected[128];
                snprintf(expected, sizeof(expected), "# slot cycle=%d rot=%d pos=%d copy=%d arm=t4%c\n",
                         k / BUSTER_PROGRAMS, k % BUSTER_PROGRAMS, j, copy, side ? 's' : 'p');
                check(!strcmp(line, expected), line);
            }
            int sum = 0;
            for (int i = 0; i < BUSTER_INPUTS; i += 1)
            {
                check(fgets(line, sizeof(line), file) != NULL, path);
                if (side >= 0)
                {
                    int unit;
                    int minor;
                    int major;
                    int size;
                    check(sscanf(line, "%d%d%d%d", &unit, &minor, &major, &size) == 4, path);
                    check(unit == i + 1 && minor > 0 && minor < 10000 && !major && size > 0, path);
                    Samples* const s = &observations[side][i];
                    s->all[k] = minor;
                    int* const cell = &s->copies[copy][k % BUSTER_PROGRAMS];
                    check(!*cell, path);
                    *cell = minor;
                    sum += minor;
                }
            }
            for (int i = 0; i < 4; i += 1)
            {
                check(fgets(line, sizeof(line), file) != NULL, path);
                if (i == 2 && side >= 0)
                {
                    int total;
                    check(sscanf(line, "RUSAGE self_minflt=%*s self_majflt=%*s child_minflt=%d", &total) == 1 && total == sum, path);
                }
            }
        }
    }
    check(fgetc(file) == EOF && !ferror(file) && !fclose(file), path);
    for (int i = 0; i < BUSTER_INPUTS; i += 1)
    {
        Samples* const a = &observations[0][i];
        Samples* const b = &observations[1][i];
        int more = 0;
        int less = 0;
        for (int k = 0; k < BUSTER_REPS; k += 1)
        {
            more += b->all[k] > a->all[k];
            less += b->all[k] < a->all[k];
        }
        const double left = summarize(a);
        const double right = summarize(b);
        int same_index = 0;
        for (int c = 0; c < BUSTER_COPIES; c += 1)
        {
            same_index += b->median[c] > a->median[c];
        }
        printf("%d\t%d\t%05d.c\t%.1f\t%.1f\t%.1f\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
               level, pad, i + 1, left, right, right - left, less, BUSTER_REPS - more - less, more,
               a->min, a->max, b->min, b->max, same_index, b->min - a->max);
    }
}

int main(void)
{
    puts("level\tpad\tinput\tprivate\tshared\tdelta\tlower\tidentical\thigher\tprivate_min_median\tprivate_max_median\tshared_min_median\tshared_max_median\tcopies_higher\tseparation");
    for (int level = 0; level <= 2; level += 2)
    {
        for (int p = 0; p < 8; p += 1)
        {
            position(level, 528 * p);
        }
    }
    check(!fflush(stdout), "output");
    return 0;
}
