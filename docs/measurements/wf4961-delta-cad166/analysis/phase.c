// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See Buster's licensing terms.
// Decompose each child with its own ratio of elapsed time to TSC ticks.
// The elapsed timer lives inside the diagnostic compiler. Launch and
// delivery of the report are outside that timer and inside cold2's.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

enum
{
    LABELS = 7,
    ROWS = 129,
    STAGES = 20,
    TOTALS = 6,
    RESULTS = TOTALS + STAGES,
    ARMS = 4,
    LIMIT = LABELS * ROWS * ARMS
};
static const char* const names[] = { "sqlite3", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
static const unsigned units[] = { 1, 33, 1336, 220, 1, 1, 1 };
static const char* const labels[RESULTS] = {
    "native_ms", "probe_ms", "inside_ms", "outside_ms", "switches", "overhead_pct",
    "read", "lex", "intern", "pp", "structure", "file", "body", "encode", "elf",
    "options", "prebuf", "first_page", "settings", "input", "prepare", "other",
    "write_glue", "include", "alloc", "stop"
};

typedef struct
{
    unsigned corpus;
    unsigned side;
    unsigned round;
    double ms;
    double values[RESULTS];
} Sample;
static Sample rows[LIMIT];
static Sample* matrix[LABELS][ARMS][ROWS];

static void check(bool valid)
{
    if (!valid)
    {
        fputs("invalid sample stream\n", stderr);
        exit(1);
    }
}

static void record(Sample* s, const char* line)
{
    uint64_t fields[44];
    const char* p = line + 5;
    for (unsigned i = 0; i < 44; i += 1)
    {
        char* end;
        fields[i] = strtoull(p, &end, 10);
        check(end > p);
        p = end;
    }
    check((*p == '\n' || *p == 0) && fields[41] == 19 && fields[43] > 0);
    uint64_t ticks = 0;
    uint64_t calls = 0;
    for (unsigned j = 0; j < STAGES; j += 1)
    {
        ticks += fields[j];
        calls += fields[STAGES + j];
    }
    check(ticks > 0 && calls > 0 && fields[19] == 0 && fields[39] == 0);
    const double ms = (double)fields[43] * 1.0e-6;
    s->values[2] += ms;
    s->values[4] += (double)calls;
    for (unsigned j = 0; j < STAGES; j += 1)
    {
        s->values[TOTALS + j] += ms * ((double)fields[j] / (double)ticks);
    }
}

static int order(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    check(argc == 2);
    FILE* f = fopen(argv[1], "r");
    check(f != NULL);
    char line[4096];
    check(fgets(line, sizeof(line), f) && strncmp(line, "corpus\t", 7) == 0);
    unsigned n = 0;
    unsigned rounds = 0;
    unsigned next = 0;
    unsigned current = 0;
    bool children = false;
    while (fgets(line, sizeof(line), f))
    {
        if (strncmp(line, "child\t", 6) == 0)
        {
            children = true;
            while (next < n && (rows[next].side & 1u) == 0u)
            {
                next += 1;
            }
            check(next < n);
            Sample* const s = &rows[next];
            record(s, line);
            current += 1;
            if (current == units[s->corpus])
            {
                const Sample* const native = matrix[s->corpus][s->side - 1][s->round];
                check(native && native->ms > 0 && s->ms >= s->values[2]);
                s->values[0] = native->ms;
                s->values[1] = s->ms;
                s->values[3] = s->ms - s->values[2];
                s->values[5] = 100.0 * (s->ms / native->ms - 1.0);
                current = 0;
                next += 1;
            }
        }
        else
        {
            char name[64];
            unsigned count;
            double ns;
            check(!children && n < LIMIT);
            Sample* const s = &rows[n++];
            check(sscanf(line, "%63s time %u %u %u %*u %lf", name, &s->round, &s->side, &count, &ns) == 5);
            while (s->corpus < LABELS && strcmp(name, names[s->corpus]))
            {
                s->corpus += 1;
            }
            check(s->corpus < LABELS && count == units[s->corpus] && s->side < ARMS && s->round < ROWS);
            check(!matrix[s->corpus][s->side][s->round]);
            matrix[s->corpus][s->side][s->round] = s;
            s->ms = ns * 1.0e-6;
            if (s->round > rounds)
            {
                rounds = s->round;
            }
        }
    }
    check(!ferror(f) && fclose(f) == 0 && rounds > 0 && current == 0);
    check(n == LABELS * ARMS * (rounds + 1));
    while (next < n && (rows[next].side & 1u) == 0u)
    {
        next += 1;
    }
    check(next == n);
    printf("corpus\tbuild");
    for (unsigned j = 0; j < RESULTS; j += 1)
    {
        printf("\t%s", labels[j]);
    }
    puts("");
    for (unsigned i = 0; i < LABELS; i += 1)
    {
        for (unsigned a = 1; a < ARMS; a += 2)
        {
            printf("%s\t%s", names[i], a == 1 ? "main" : "harbor2");
            for (unsigned j = 0; j < RESULTS; j += 1)
            {
                double series[ROWS];
                for (unsigned r = 1; r <= rounds; r += 1)
                {
                    series[r - 1] = matrix[i][a][r]->values[j];
                }
                qsort(series, rounds, sizeof(double), order);
                printf("\t%.6f", 0.5 * (series[rounds / 2] + series[(rounds - 1) / 2]));
            }
            puts("");
        }
    }
    return 0;
}
