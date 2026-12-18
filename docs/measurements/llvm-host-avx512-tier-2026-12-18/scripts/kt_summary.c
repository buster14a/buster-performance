/* kt_summary OUTDIR ROUNDS [ARM...]: medians per arm and paired per-round ratios between arms,
   from round.sh's perf stat (-x,) and rusage_run files. Round 0 (warm-up) is skipped. */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_ARMS = 8, WORKLOADS = 2, METRICS = 7, MAX_ROUNDS = 64 };
static const char *arm_names[MAX_ARMS] = {"v3", "v4", "v4s"};
static int ARMS = 3;
static const char *const workload_names[WORKLOADS] = {"sqlite", "lld"};
static const char *const metric_names[METRICS] = {"task-clock", "cycles:u", "cycles:k", "instructions:u", "instructions:k", "wall_ms", "maxrss_kib"};

static double values[MAX_ARMS][WORKLOADS][METRICS][MAX_ROUNDS];

static int compare_doubles(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;
    return (x > y) - (x < y);
}

static double median(const double *input, int count)
{
    double sorted[MAX_ROUNDS];
    memcpy(sorted, input, (size_t)count * sizeof(double));
    qsort(sorted, (size_t)count, sizeof(double), compare_doubles);
    return count % 2 != 0 ? sorted[count / 2] : 0.5 * (sorted[count / 2 - 1] + sorted[count / 2]);
}

static void read_round(const char *dir, int round, int arm, int workload)
{
    char path[4096];
    char line[1024];
    snprintf(path, sizeof(path), "%s/r%d-%s-%s.perf", dir, round, arm_names[arm], workload_names[workload]);
    FILE *perf = fopen(path, "r");
    while (perf != NULL && fgets(line, sizeof(line), perf) != NULL)
    {
        /* perf stat -x, fields: value,unit,event,... ; unit is often empty, so no strtok. */
        char *cursor = line;
        char *value = strsep(&cursor, ",");
        char *unit = cursor != NULL ? strsep(&cursor, ",") : NULL;
        char *event = cursor != NULL ? strsep(&cursor, ",") : NULL;
        (void)unit;
        for (int m = 0; event != NULL && value != NULL && m < 5; m += 1)
        {
            if (strcmp(event, metric_names[m]) == 0)
            {
                values[arm][workload][m][round - 1] = atof(value);
            }
        }
    }
    if (perf != NULL)
    {
        fclose(perf);
    }
    snprintf(path, sizeof(path), "%s/r%d-%s-%s.rus", dir, round, arm_names[arm], workload_names[workload]);
    FILE *rus = fopen(path, "r");
    double wall = 0;
    double rss = 0;
    int code = 0;
    if (rus != NULL && fscanf(rus, "%lf %lf %d", &wall, &rss, &code) == 3)
    {
        values[arm][workload][5][round - 1] = wall / 1e6;
        values[arm][workload][6][round - 1] = rss;
    }
    if (rus != NULL)
    {
        fclose(rus);
    }
}

int main(int argc, char **argv)
{
    int result = 1;
    int rounds = argc >= 3 ? atoi(argv[2]) : 0;
    if (argc > 3 && argc - 3 <= MAX_ARMS)
    {
        ARMS = argc - 3;
        for (int a = 0; a < ARMS; a += 1)
        {
            arm_names[a] = argv[3 + a];
        }
    }
    if (rounds > 0 && rounds <= MAX_ROUNDS)
    {
        for (int r = 1; r <= rounds; r += 1)
        {
            for (int a = 0; a < ARMS; a += 1)
            {
                for (int w = 0; w < WORKLOADS; w += 1)
                {
                    read_round(argv[1], r, a, w);
                }
            }
        }
        for (int w = 0; w < WORKLOADS; w += 1)
        {
            printf("== %s: medians over %d rounds\n%-16s", workload_names[w], rounds, "metric");
            for (int a = 0; a < ARMS; a += 1)
            {
                printf("%18s", arm_names[a]);
            }
            printf("\n");
            for (int m = 0; m < METRICS; m += 1)
            {
                printf("%-16s", metric_names[m]);
                for (int a = 0; a < ARMS; a += 1)
                {
                    printf("%18.3f", median(values[a][w][m], rounds));
                }
                printf("\n");
            }
            printf("paired per-round ratios: median [min, max]\n");
            int pairs[MAX_ARMS * MAX_ARMS][2];
            int pair_count = 0;
            for (int i = 1; i < ARMS; i += 1)
            {
                for (int j = 0; j < i; j += 1)
                {
                    pairs[pair_count][0] = i;
                    pairs[pair_count][1] = j;
                    pair_count += 1;
                }
            }
            for (int p = 0; p < pair_count; p += 1)
            {
                for (int m = 1; m < METRICS; m += 1)
                {
                    if (m == 2 || m == 4)
                    {
                        continue;
                    }
                    double ratio[MAX_ROUNDS];
                    for (int r = 0; r < rounds; r += 1)
                    {
                        double base = values[pairs[p][1]][w][m][r];
                        ratio[r] = base != 0 ? values[pairs[p][0]][w][m][r] / base : 0;
                    }
                    double sorted[MAX_ROUNDS];
                    memcpy(sorted, ratio, (size_t)rounds * sizeof(double));
                    qsort(sorted, (size_t)rounds, sizeof(double), compare_doubles);
                    printf("  %-4s/%-3s %-15s %.4f [%.4f, %.4f]\n", arm_names[pairs[p][0]], arm_names[pairs[p][1]], metric_names[m], median(ratio, rounds), sorted[0], sorted[rounds - 1]);
                }
            }
        }
        result = 0;
    }
    return result;
}
