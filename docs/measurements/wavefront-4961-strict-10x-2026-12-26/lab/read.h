// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Shared reader for tabular data from the producer at this revision.
#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "events.h"

static void insist(bool ok, const char* text)
{
    if (!ok)
    {
        fprintf(stderr, "evidence check failed: %s\n", text);
        exit(1);
    }
}

static FILE* file_at(const char* mode, const char* fmt, ...)
{
    char path[2048];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(path, sizeof(path), fmt, ap);
    va_end(ap);
    insist(n > 0 && n < (int)sizeof(path), "file name");
    FILE* f = fopen(path, mode);
    insist(f != NULL, path);
    return f;
}

static int fields(FILE* f, char* buf, char** word, int max)
{
    int n = 0;
    if (fgets(buf, 8192, f))
    {
        char* state = NULL;
        for (char* p = strtok_r(buf, "\t\r\n", &state); p; p = strtok_r(NULL, "\t\r\n", &state))
        {
            insist(n < max, "row too long");
            word[n++] = p;
        }
    }
    else
    {
        insist(feof(f), "read");
    }
    return n;
}

static uint64_t number(const char* p)
{
    char* end = NULL;
    errno = 0;
    const uint64_t x = strtoull(p, &end, 10);
    insist(end > p && *end == 0 && errno == 0, "integer");
    return x;
}

static int compare_doubles(const void* p, const void* q)
{
    const double a = *(const double*)p;
    const double b = *(const double*)q;
    return (a > b) - (a < b);
}

// R type 7, interpolating adjacent observations at q*(n-1).
static double quantile(double* x, int n, double q)
{
    insist(n > 0 && n <= 100000 && q >= 0. && q <= 1., "quantile");
    qsort(x, n, sizeof(double), compare_doubles);
    const double i = (n - 1) * q;
    const int low = (int)i;
    const int high = low == n - 1 ? low : low + 1;
    return x[low] + (i - low) * (x[high] - x[low]);
}

static const char* const suite[] = { "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };
static const int units[] = { 1, 1, 33, 1336, 220, 1, 1, 1 };
enum { Projects = 8, Groups = BUSTER_GROUP_COUNT + 1, Values = 4, Reps = 512 };
enum { Time, Core, Cost, Fetch, Fill, Mem, L2, Pipe, Stall, Sys };

static int project(const char* s)
{
    int n = 0;
    while (n < Projects && strcmp(suite[n], s))
    {
        ++n;
    }
    insist(n < Projects, s);
    return n;
}

typedef struct Series Series;
struct Series
{
    double x[Values][Reps];
    double mid[Values];
    int n;
};

static inline void add_observation(Series* s, int k, const char** col)
{
    insist(k == s->n && k < Reps, "missing or out-of-order round");
    for (int i = 0; i < Values; ++i)
    {
        s->x[i][k] = col[i] ? (double)number(col[i]) : 0.;
    }
    ++s->n;
}

static inline void midpoints(Series* s)
{
    for (int i = 0; i < Values; ++i)
    {
        s->mid[i] = quantile(s->x[i], s->n, 0.5);
    }
}

static inline int group_index(char** v, int n)
{
    insist(n == 16 && !strcmp(v[0], "sample"), "malformed sample");
    int g = Time;
    if (strcmp(v[5], "time"))
    {
        g = 1;
        while (g < Groups && strcmp(events[g - 1].name, v[5]))
        {
            ++g;
        }
        insist(g < Groups && number(v[11]) > 0u && number(v[11]) == number(v[12]), "PMU group was multiplexed");
    }
    return g;
}

static inline void consume(Series* s, char** v, int g)
{
    const int k = (int)number(v[4]);
    const char* cols[Values];
    for (int i = 0; i < Values; ++i)
    {
        cols[i] = g == Time ? (i == Values - 1 ? NULL : v[13 + i]) : v[7 + i];
    }
    add_observation(s, k, cols);
}
