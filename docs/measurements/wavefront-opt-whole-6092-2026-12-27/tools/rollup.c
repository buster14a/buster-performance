// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check watch.c receipts. Build medians are taken AFTER summing all the
// processes in a round. A Lua run is the sum of the five script medians in
// that layout. Binary inputs are verified separately before and after timing.
#define _POSIX_C_SOURCE 200809L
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
    OBJECTS,
    STATIC,
    RUNTIME,
    STUDIES,
    PROGRAMS = 6,
    STATIC_PROGRAMS = 4,
    ARMS = 8,
    NON_FTLC = 6,
    ORDERS = 3,
    MAX_ROUNDS = 15,
    MATCHED = 5,
    TRIALS = 8,
    STAGES = 34,
    FIELDS = 7,
    ROWS = 10,
    LINE_SIZE = 2048,
};

static const char* const kinds[] = {
    "objects", "static", "run",
};
static const char* const programs[] = {
    "st", "lua", "bz", "zl", "rad", "link",
};
static const char* const runs[] = {
    "st", "lua", "bz", "zl", "arithmetic", "calls", "closures", "strings", "tables", "all4",
};
static const char* const names[] = {
    "main", "o0", "clang2", "gcc2", "clang3", "gcc3", "f0", "f3",
};
static const int object_counts[] = {
    2, 33, 8, 16, 1, 1,
};
static const char* const columns = "wall_ms\tcycles_u\tinstructions_u\tbranches_u\tmisses_u\tuser_ms\tsystem_ms";

typedef struct Sample
{
    double v[FIELDS];
} Sample;

typedef struct Series
{
    Sample sample[MAX_ROUNDS];
    uint32_t mask;
} Series;

typedef struct Unit
{
    char name[64];
    Series runs;
} Unit;

typedef struct Build
{
    int count;
    Unit stage[STAGES];
} Build;

static Build builds[2][ARMS][PROGRAMS];
static Series runtime[ARMS][ROWS][ORDERS];
static Sample cell[ARMS][ROWS][ORDERS];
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

static void print_sample(Sample value)
{
    for (int j = 0; j < FIELDS; ++j)
    {
        printf("\t%.6f", value.v[j]);
    }
    putchar('\n');
}

static void add(Sample* sum, Sample value)
{
    for (int j = 0; j < FIELDS; ++j)
    {
        sum->v[j] += value.v[j];
    }
}

static int repeats(int a)
{
    return a < 2 || a >= NON_FTLC ? MAX_ROUNDS : MATCHED;
}

static Build* identify(char** part, int* arm)
{
    const int kind = id(part[0], kinds, 2);
    const int p = id(part[1], programs, kind == STATIC ? STATIC_PROGRAMS : PROGRAMS);
    *arm = id(part[2], names, kind == STATIC ? ARMS : NON_FTLC);
    return &builds[kind][*arm][p];
}

static void read_plan(const char* name)
{
    FILE* const file = fopen(name, "r");
    check(file != NULL, name);
    char* part[4];
    while (read_row(file, part, 4))
    {
        int a;
        Build* const b = identify(part, &a);
        const size_t size = strlen(part[3]);
        check(b->count < STAGES && size < sizeof(b->stage[0].name), "too many steps or long unit");
        for (int i = 0; i < b->count; ++i)
        {
            check(strcmp(part[3], b->stage[i].name), "duplicate step in plan");
        }
        memcpy(b->stage[b->count++].name, part[3], size + 1);
    }
    check(fclose(file) == 0, "plan");
    line_no = 0;
}

static void build_summary(const char* plan)
{
    read_plan(plan);
    char* part[22];
    while (read_row(stdin, part, 22))
    {
        int a;
        Build* const b = identify(part, &a);
        int i = 0;
        while (i < b->count && strcmp(b->stage[i].name, part[4]))
        {
            ++i;
        }
        check(i < b->count, "unplanned step");
        record(&b->stage[i].runs, part[3], part + 5, repeats(a));
    }
    printf("kind\tprogram\tarm\tstep\tn\t%s\n", columns);
    for (int k = 0; k < 2; ++k)
    {
        for (int p = 0; p < (k ? STATIC_PROGRAMS : PROGRAMS); ++p)
        {
            for (int a = 0; a < (k ? ARMS : NON_FTLC); ++a)
            {
                const Build* const b = &builds[k][a][p];
                const int n = repeats(a);
                const int expected = a >= NON_FTLC ? 1 : object_counts[p] + k;
                check(b->count == expected, "wrong build size");
                Series total = { 0 };
                for (int i = 0; i < expected; ++i)
                {
                    const Unit* const unit = b->stage + i;
                    printf("%s\t%s\t%s\t%s\t%d", kinds[k], programs[p], names[a], unit->name, n);
                    print_sample(median(&unit->runs, n));
                    for (int r = 0; r < n; ++r)
                    {
                        add(&total.sample[r], unit->runs.sample[r]);
                        total.mask |= 1u << r;
                    }
                }
                printf("%s\t%s\t%s\ttotal\t%d", kinds[k], programs[p], names[a], n);
                print_sample(median(&total, n));
                printf("%s\t%s\t%s\tmatched\t%d", kinds[k], programs[p], names[a], MATCHED);
                print_sample(median(&total, MATCHED));
                for (int r = 0; r < n; ++r)
                {
                    printf("%s\t%s\t%s\tround\t%d", kinds[k], programs[p], names[a], r);
                    print_sample(total.sample[r]);
                }
            }
        }
    }
}

static void run_summary(void)
{
    char* part[21];
    while (read_row(stdin, part, 21))
    {
        const int a = id(part[0], names, ARMS);
        const int p = id(part[1], runs, ROWS - 1);
        const uint64_t k = number(part[2]);
        check(p != 1 && k < (p == 0 ? 2 : ORDERS), "unknown workload or order");
        record(&runtime[a][p][k], part[3], part + 4, TRIALS);
    }
    printf("arm\tprogram\torder\t%s\n", columns);
    for (int a = 0; a < ARMS; ++a)
    {
        for (int p = ROWS - 2; p >= 0; --p)
        {
            const int orders = p == 0 ? 2 : ORDERS;
            for (int k = 0; k < orders; ++k)
            {
                Sample* const value = &cell[a][p][k];
                if (p == 1)
                {
                    for (int script = STATIC_PROGRAMS; script < ROWS - 1; ++script)
                    {
                        add(value, cell[a][script][k]);
                    }
                }
                else
                {
                    *value = median(&runtime[a][p][k], TRIALS);
                }
                printf("%s\t%s\t%d", names[a], runs[p], k);
                print_sample(*value);
            }
        }
        Sample means[STATIC_PROGRAMS];
        for (int p = 0; p < ROWS; ++p)
        {
            Sample avg = { 0 };
            const bool all = p == ROWS - 1;
            const int n = all ? STATIC_PROGRAMS : p == 0 ? 2 : ORDERS;
            for (int j = 0; j < FIELDS; ++j)
            {
                bool zero = false;
                for (int k = 0; k < n; ++k)
                {
                    const double v = all ? means[k].v[j] : cell[a][p][k].v[j];
                    if (v == 0)
                    {
                        zero = true;
                    }
                    else
                    {
                        avg.v[j] += log(v);
                    }
                }
                avg.v[j] = zero ? 0 : exp(avg.v[j] / n);
            }
            if (p < STATIC_PROGRAMS)
            {
                means[p] = avg;
            }
            printf("%s\t%s\tgeo", names[a], runs[p]);
            print_sample(avg);
        }
    }
}

int main(int argc, char** argv)
{
    if (argc == 3 && !strcmp(argv[1], "build"))
    {
        build_summary(argv[2]);
    }
    else
    {
        check(argc == 2 && !strcmp(argv[1], "run"), "usage: rollup build PLAN | rollup run");
        run_summary();
    }
    return ferror(stdout) || fflush(stdout) ? 1 : 0;
}
