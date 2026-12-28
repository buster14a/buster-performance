// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read 25 interleaved pairs per layout from kit/whole. Require every pair and verify the arm order.
// head and ctrl use Lua on extra layouts. unit uses the two RAD programs. ctrl has no other workloads.
// The numeric and watch readers follow tools/rollup.c in the December 27 #6092 comparison.
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MAX_ROUNDS = 25,
    LAYOUTS = 8,
    WORKLOADS = 10,
    FIELDS = 7,
    LINE_SIZE = 2048,
};

static const char* const programs[] = {
    "st", "arithmetic", "calls", "closures", "strings", "tables", "bz", "zl", "rad", "link", "lua",
};

static const char* const metrics[] = {
    "wall_ms", "cycles_u", "instructions_u", "branches_u", "misses_u", "user_ms", "system_ms",
};

typedef struct Sample
{
    double v[FIELDS];
} Sample;

typedef struct Series
{
    Sample sample[MAX_ROUNDS];
    uint32_t mask;
} Series;

static Series runs[LAYOUTS][WORKLOADS][2];
static int line_no;

static void check(bool valid, const char* reason)
{
    if (!valid)
    {
        fprintf(stderr, "line %d: %s\n", line_no, reason);
        exit(1);
    }
}

static int id(char* value, const char* const* list, int limit)
{
    int i = 0;
    while (i < limit && strcmp(value, list[i]) != 0)
    {
        ++i;
    }
    check(i < limit, value);
    return i;
}

static uint64_t number(const char* word)
{
    errno = 0;
    char* end = NULL;
    const unsigned long long n = strtoull(word, &end, 10);
    check(*word >= '0' && *word <= '9' && *end == 0 && !errno && n < (1ull << 53), "invalid integer");
    return n;
}

static bool read_row(FILE* file, char** part, int fields)
{
    static char line[LINE_SIZE];
    const bool present = fgets(line, sizeof(line), file) != NULL;
    check(!ferror(file), "read");
    if (present)
    {
        line_no++;
        char* const nl = strchr(line, '\n');
        check(nl && nl[1] == 0, "truncated record");
        *nl = 0;
        char* cursor = line;
        for (int i = 0; i < fields; ++i)
        {
            part[i] = cursor;
            char* const tab = strchr(cursor, '\t');
            check((tab != NULL) == (i + 1 < fields), "column count");
            if (tab)
            {
                *tab = 0;
                cursor = tab + 1;
            }
            check(*part[i] != 0, "empty field");
        }
    }
    return present;
}

static void record(Series* s, const char* index, char** input, int rounds)
{
    const uint64_t r = number(index);
    check(r < (uint64_t)rounds && !(s->mask & (1u << r)), "extra or duplicate observation");
    uint64_t v[17];
    for (int i = 0; i < 17; ++i)
    {
        v[i] = number(input[i]);
    }
    Sample* const m = s->sample + r;
    s->mask |= 1u << r;
    check(v[0] > 0, "empty time");
    // watch writes elapsed time in ns and wait4 CPU time in microseconds.
    m->v[0] = (double)v[0] / 1e6;
    m->v[5] = (double)v[1] / 1e3;
    m->v[6] = (double)v[2] / 1e3;
    for (int i = 0; i < 4; ++i)
    {
        const int j = 5 + 3 * i;
        check(v[j] && v[j + 1] && v[j + 2] <= v[j + 1] &&
              v[j + 2] * 1000 >= 995 * v[j + 1], "counter coverage");
        m->v[i + 1] = (double)v[j];
    }
}

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

static Sample median(const Series* series, int n)
{
    const unsigned bits = (1u << n) - 1;
    check((series->mask & bits) == bits, "missing observation");
    Sample value;
    for (int j = 0; j < FIELDS; ++j)
    {
        double seq[MAX_ROUNDS];
        for (int k = 0; k < n; ++k)
        {
            seq[k] = series->sample[k].v[j];
        }
        qsort(seq, (size_t)n, sizeof(*seq), compare);
        value.v[j] = 0.5 * (seq[(n - 1) / 2] + seq[n / 2]);
    }
    return value;
}

static void add(Sample* sum, Sample value)
{
    for (int j = 0; j < FIELDS; ++j)
    {
        sum->v[j] += value.v[j];
    }
}

static bool have(int k, int p, bool control, bool rad)
{
    return (!control && k % 3 == 0) || (rad ? p >= 8 : p >= 1 && p <= 5);
}

static void report(const char* variant, const char* program, int k, Sample base, Sample head, const Series* data)
{
    for (int j = 0; j < FIELDS; j += 1)
    {
        const double b = base.v[j];
        const double h = head.v[j];
        printf("%s\t%s\t%d\t%s\t%.6f\t%.6f", variant, program, k, metrics[j], b, h);
        if (b > 0)
        {
            printf("\t%.9f", h / b);
        }
        else
        {
            printf("\t-");
        }
        // The script sum is a sum of medians. A ratio for a single pair is only defined within a workload.
        if (data != NULL && j < 5)
        {
            double ratio[MAX_ROUNDS];
            int lower = 0;
            for (int r = 0; r < MAX_ROUNDS; r += 1)
            {
                ratio[r] = data[1].sample[r].v[j] / data[0].sample[r].v[j];
                lower += ratio[r] < 1;
            }
            qsort(ratio, MAX_ROUNDS, sizeof(double), compare);
            printf("\t%.9f\t%.9f\t%.9f\t%d\n", ratio[12], ratio[7], ratio[17], lower);
        }
        else
        {
            puts("\t-\t-\t-\t-");
        }
    }
}

int main(int argc, char** argv)
{
    check(argc == 2, "usage: pairs ARM <samples.tsv");
    const char* const arm = argv[1];
    const bool control = strcmp(arm, "ctrl") == 0;
    const bool rad = strcmp(arm, "unit") == 0;
    check(control || rad || strcmp(arm, "head") == 0, "unknown arm");
    const char* const arms[] = { "base", arm };
    char* part[21];
    int row = 0;
    int k = -1;
    while (read_row(stdin, part, 21))
    {
        const int a = id(part[0], arms, 2);
        const int p = id(part[1], programs, WORKLOADS);
        const uint64_t layout = number(part[2]);
        check(layout < LAYOUTS, "layout");
        if (row == 0)
        {
            k = (int)layout;
        }
        const int first = have(k, 0, control, rad) ? 0 : (rad ? 8 : 1);
        const int n = first == 0 ? WORKLOADS : (rad ? 2 : 5);
        const int pair = row / 2;
        const int r = pair / n;
        const int i = row % 2;
        const int idx = (k + pair % n + r / 2 + (r % 2 ? 1 - i : i)) % 2;
        check(layout == (uint64_t)k && p == first + pair % n && number(part[3]) == (uint64_t)r && a == idx, "wrong order");
        record(&runs[k][p][a], part[3], part + 4, MAX_ROUNDS);
        row = (row + 1) % (2 * MAX_ROUNDS * n);
    }
    check(row == 0, "partial layout");
    puts("arm\tprogram\tlayout\tmetric\tbase\tother\tratio\tpaired_median\tpaired_8th\tpaired_18th\tfaster_pairs");
    for (k = 0; k < LAYOUTS; k += 1)
    {
        Sample sums[2] = { 0 };
        for (int p = 0; p < WORKLOADS; p += 1)
        {
            if (have(k, p, control, rad))
            {
                const Series* const data = runs[k][p];
                const Sample b = median(data, MAX_ROUNDS);
                const Sample h = median(data + 1, MAX_ROUNDS);
                report(arm, programs[p], k, b, h, data);
                if (p >= 1 && p <= 5)
                {
                    add(sums, b);
                    add(sums + 1, h);
                }
            }
        }
        if (have(k, 1, control, rad))
        {
            report(arm, programs[WORKLOADS], k, sums[0], sums[1], NULL);
        }
    }
    check(fflush(stdout) == 0 && !ferror(stdout), "write");
    return 0;
}
