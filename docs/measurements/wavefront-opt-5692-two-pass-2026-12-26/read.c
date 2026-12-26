// Read the unrounded perf stat captures emitted by measure.c.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static double median(const double* v, int n)
{
    double values[6];
    memcpy(values, v, sizeof(double) * (size_t)n);
    qsort(values, (size_t)n, sizeof(double), compare);
    return 0.5 * (values[n / 2] + values[(n - 1) / 2]);
}

static int index_of(const char* item, const char* const* names)
{
    int i = 0;
    while (i < 3 && strcmp(item, names[i]) != 0)
    {
        i += 1;
    }
    return i;
}

int main(int argc, char** argv)
{
    const char* const data[] = { "raddbg", "sqlite3", "lvm" };
    const char* const counters[] = { "cycles:u", "instructions:u", "branch-misses:u" };
    const char* const arms[] = { "base", argc > 1 ? argv[1] : "head", "control" };
    double values[3][3][3][3][6] = { 0 };
    int counts[3][3][3][3][6] = { 0 };
    int iterations[3][3][3][3][6] = { 0 };
    int r = -1;
    int a = -1;
    int d = -1;
    int p = -1;
    int n = 0;
    int rounds = 0;
    int ok = 1;
    char line[4096];
    while (ok && fgets(line, sizeof(line), stdin))
    {
        char dump[64];
        char arm[64];
        char event[64];
        int pad;
        double counter;
        double scaled;
        int round;
        if (sscanf(line, "RUN %d %63s %d %63s %d", &r, dump, &pad, arm, &n) == 5)
        {
            d = index_of(dump, data);
            p = pad / 512;
            a = index_of(arm, arms);
            ok = d < 3 && a < 3 && p >= 0 && p < 3 && r >= 0 && r < 6 && n > 0;
        }
        else if (sscanf(line, "ROUND %d elapsed", &round) == 1)
        {
            rounds = round + 1;
        }
        else if (sscanf(line, "%lf,,%63[^,],%*[^,],%lf", &counter, event, &scaled) == 3)
        {
            const int c = index_of(event, counters);
            ok = c < 3 && scaled >= 99.99 && a >= 0;
            if (ok)
            {
                const int sign = counts[d][c][p][a][r]++ == 0 ? -1 : 1;
                values[d][c][p][a][r] += sign * counter;
                iterations[d][c][p][a][r] += sign * n;
            }
        }
        if (!ok)
        {
            fprintf(stderr, "Bad line %s", line);
        }
    }
    ok = ok && rounds > 0 && rounds <= 6;
    printf("%d rounds. Gain is the paired base minus candidate, spread is the absolute paired base minus control.\n", rounds);
    printf("%-8s %-16s %4s %12s %12s %12s %12s %10s\n", "dump", "event", "pad", "base", arms[1], "control", "gain", "spread");
    for (d = 0; d < 3 && ok; d += 1)
    {
        for (int c = 0; c < 3 && ok; c += 1)
        {
            double pads[5][3] = { 0 };
            for (p = 0; p < 3 && ok; p += 1)
            {
                double series[5][6] = { 0 };
                for (r = 0; r < rounds && ok; r += 1)
                {
                    for (a = 0; a < 3 && ok; a += 1)
                    {
                        const int delta = iterations[d][c][p][a][r];
                        ok = counts[d][c][p][a][r] == 2 && delta != 0;
                        if (ok)
                        {
                            series[a][r] = values[d][c][p][a][r] / delta;
                        }
                    }
                    series[3][r] = series[0][r] - series[1][r];
                    series[4][r] = fabs(series[0][r] - series[2][r]);
                }
                if (ok)
                {
                    for (int i = 0; i < 5; i += 1)
                    {
                        pads[i][p] = median(series[i], rounds);
                    }
                    printf("%-8s %-16s %4d %12.1f %12.1f %12.1f %12.1f %10.1f\n", data[d], counters[c], 512 * p, pads[0][p], pads[1][p], pads[2][p], pads[3][p], pads[4][p]);
                }
            }
            if (ok)
            {
                printf("%-8s %-16s  med %12.1f %12.1f %12.1f %12.1f %10.1f\n", data[d], counters[c], median(pads[0], 3), median(pads[1], 3), median(pads[2], 3), median(pads[3], 3), median(pads[4], 3));
            }
        }
    }
    if (!ok)
    {
        fprintf(stderr, "Missing or unexpected perf samples\n");
    }
    return ok ? 0 : 1;
}
