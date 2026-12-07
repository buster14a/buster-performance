// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// buster#4388: the wall times of a time-runs capture (its "run R list L ROLE placement P copy C: X ms wall" lines),
// or of reap's runs ("run R: status S, wall X ms"): count, median, p90, p99, max, p90/median and max/median, and the
// runs over twice the median.
//   walls FILE...
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static double rank(const double* values, size_t count, double fraction)
{
    size_t at = (size_t)(fraction * (double)(count - 1) + 0.5);
    return values[at < count ? at : count - 1];
}

int main(int argc, char** argv)
{
    static double walls[1 << 20];
    printf("%-36s %6s %9s %9s %9s %9s %8s %8s %6s\n", "file", "runs", "median", "p90", "p99", "max", "p90/med", "max/med", ">2x");
    for (int f = 1; f < argc; f += 1)
    {
        FILE* file = fopen(argv[f], "r");
        size_t count = 0;
        char line[4096];
        while (file != 0 && fgets(line, sizeof(line), file) != 0 && count < sizeof(walls) / sizeof(walls[0]))
        {
            const char* wall = strstr(line, " ms wall");
            const char* reaped = strstr(line, ", wall ");
            if (strncmp(line, "run ", 4) == 0 && wall != 0)
            {
                const char* colon = strchr(line, ':');
                walls[count] = colon != 0 && colon < wall ? strtod(colon + 1, 0) : 0;
                count += 1;
            }
            else if (strncmp(line, "run ", 4) == 0 && reaped != 0)
            {
                walls[count] = strtod(reaped + strlen(", wall "), 0);
                count += 1;
            }
        }
        if (file != 0)
        {
            fclose(file);
        }
        if (count != 0)
        {
            qsort(walls, count, sizeof(walls[0]), compare);
            const double median = rank(walls, count, 0.5);
            size_t over = 0;
            for (size_t i = 0; i < count; i += 1)
            {
                over += walls[i] > 2 * median ? 1 : 0;
            }
            printf("%-36s %6zu %9.3f %9.3f %9.3f %9.3f %8.3f %8.2f %6zu\n", argv[f], count, median, rank(walls, count, 0.9), rank(walls, count, 0.99),
                   walls[count - 1], rank(walls, count, 0.9) / median, walls[count - 1] / median, over);
        }
    }
    return 0;
}
