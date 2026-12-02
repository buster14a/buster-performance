// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare perf stat medians by link order. Run from the measurement directory.
#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_EVENTS 5
#define MAX_ROUNDS 15
#define MAX_ORDERS 33

struct PerfStat
{
    double counts[MAX_EVENTS];
    char events[MAX_EVENTS][128];
    size_t count;
};

static void fail(const char *message, const char *path)
{
    fprintf(stderr, "%s: %s\n", message, path);
    exit(EXIT_FAILURE);
}

static struct PerfStat read_stat(const char *path)
{
    FILE *file = fopen(path, "r");
    if (!file)
    {
        fail(strerror(errno), path);
    }
    struct PerfStat stat = {0};
    char line[1024];
    while (fgets(line, sizeof(line), file))
    {
        if (line[0] == '#' || line[0] == '\n')
        {
            continue;
        }
        char *rest = line;
        const char *value = strsep(&rest, ";");
        (void)strsep(&rest, ";");  // unit
        const char *event = strsep(&rest, ";");
        (void)strsep(&rest, ";");  // running time
        const char *running = strsep(&rest, ";");
        char *end = NULL;
        const double count = strtod(value, &end);
        if (!event || !running || end == value || *end != '\0' || count < 0 || !isfinite(count))
        {
            fail("Missing counter", path);
        }
        if (strtod(running, NULL) < 99.99)
        {
            fail("Counter was multiplexed", path);
        }
        const size_t index = stat.count;
        if (index == MAX_EVENTS || strlen(event) >= sizeof(stat.events[index]))
        {
            fail("Unexpected counter list", path);
        }
        stat.count += 1;
        stat.counts[index] = count;
        strcpy(stat.events[index], event);
    }
    if (ferror(file) || fclose(file) != 0 || stat.count == 0)
    {
        fail("Unreadable or empty perf stat file", path);
    }
    return stat;
}

static int compare_counts(const void *left, const void *right)
{
    const double a = *(const double *)left;
    const double b = *(const double *)right;
    return (a > b) - (a < b);
}

static struct PerfStat order_median(const char *bundle, const char *workload, const char *variant, int order, int rounds)
{
    char path[512];
    struct PerfStat median = {0};
    double counts[MAX_EVENTS][MAX_ROUNDS];
    for (int round = 0; round < rounds; round++)
    {
        const int length = snprintf(path, sizeof(path), "runs/%s/%s/r%d/%d-%s.perf", bundle, workload, round, order, variant);
        if (length < 0 || (size_t)length >= sizeof(path))
        {
            fail("Path is too long", variant);
        }
        const struct PerfStat stat = read_stat(path);
        if (round == 0)
        {
            median = stat;
        }
        if (stat.count != median.count || memcmp(stat.events, median.events, sizeof(stat.events)) != 0)
        {
            fail("Counters differ between rounds", path);
        }
        for (size_t event = 0; event < stat.count; event++)
        {
            counts[event][round] = stat.counts[event];
        }
    }
    for (size_t event = 0; event < median.count; event++)
    {
        qsort(counts[event], (size_t)rounds, sizeof(double), compare_counts);
        median.counts[event] = (counts[event][rounds / 2] + counts[event][(rounds - 1) / 2]) / 2;
    }
    return median;
}

int main(int argc, char **argv)
{
    if (argc < 7)
    {
        fail("usage", "analyze BUNDLE WORKLOAD ORDERS ROUNDS REFERENCE VARIANT... [--pairs]");
    }
    const char *bundle = argv[1];
    const char *workload = argv[2];
    const int orders = atoi(argv[3]);
    const int rounds = atoi(argv[4]);
    const char *reference = argv[5];
    const bool pairs = strcmp(argv[argc - 1], "--pairs") == 0;
    if ((orders != 32 && orders != MAX_ORDERS) || rounds < 1 || rounds > MAX_ROUNDS || argc - pairs < 7)
    {
        fail("Invalid arguments", "expected 32 or 33 orders, 1–15 rounds, and at least one variant");
    }
    struct PerfStat base[MAX_ORDERS];
    for (int order = 0; order < orders; order++)
    {
        base[order] = order_median(bundle, workload, reference, order, rounds);
    }
    if (pairs)
    {
        puts("order\treference\tvariant\tevent\treference_count\tvariant_count");
    }
    else
    {
        puts("variant\tevent\tbase_mean\tvariant_mean\tlog_delta_pct\t95pct_half_width\thigher/orders");
    }
    for (int variant = 6; variant < argc - pairs; variant++)
    {
        double base_sum[MAX_EVENTS] = {0};
        double head_sum[MAX_EVENTS] = {0};
        double log_sum[MAX_EVENTS] = {0};
        double log_squares[MAX_EVENTS] = {0};
        int valid[MAX_EVENTS] = {0};
        int higher[MAX_EVENTS] = {0};
        for (int order = 0; order < orders; order++)
        {
            const struct PerfStat stat = order_median(bundle, workload, argv[variant], order, rounds);
            if (stat.count != base[order].count || memcmp(stat.events, base[order].events, sizeof(stat.events)) != 0)
            {
                fail("Counters differ between variants", argv[variant]);
            }
            for (size_t event = 0; event < stat.count; event++)
            {
                const double a = base[order].counts[event];
                const double b = stat.counts[event];
                base_sum[event] += a;
                head_sum[event] += b;
                higher[event] += b > a;
                if (a > 0 && b > 0)
                {
                    const double ratio = 100 * log(b / a);
                    log_sum[event] += ratio;
                    log_squares[event] += ratio * ratio;
                    valid[event] += 1;
                }
                if (pairs)
                {
                    printf("%d\t%s\t%s\t%s\t%.1f\t%.1f\n", order, reference, argv[variant], stat.events[event], a, b);
                }
            }
        }
        for (size_t event = 0; !pairs && event < base[0].count; event++)
        {
            printf("%s\t%s\t%.1f\t%.1f\t", argv[variant], base[0].events[event], base_sum[event] / orders, head_sum[event] / orders);
            if (valid[event] == orders)
            {
                const double mean = log_sum[event] / orders;
                const double variance = fmax(0.0, log_squares[event] - mean * log_sum[event]) / (orders - 1);
                const double t95 = orders == 33 ? 2.037 : 2.040;
                printf("%+.3f\t%.3f\t", mean, t95 * sqrt(variance / orders));
            }
            else
            {
                printf("NA\tNA\t");
            }
            printf("%d/%d\n", higher[event], orders);
        }
    }
    return EXIT_SUCCESS;
}
