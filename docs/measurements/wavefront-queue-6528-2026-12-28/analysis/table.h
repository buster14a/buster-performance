// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Strict tables for this record. Signed nanoseconds throughout. Negative times denote missing data only.
#pragma once
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int64_t Tick;
#define BUSTER_S INT64_C(1000000000)
#define BUSTER_MS INT64_C(1000000)
#define BUSTER_CELLS 128
#define BUSTER_TURNS 128
#define BUSTER_CHECK(x) check((x), #x, __FILE__, __LINE__)

typedef struct Table Table;
struct Table
{
    char line[8192];
    char* f[160];
    int n;
    int row;
};

static const char* source;
static int row_number;

static void check(bool valid, const char* test, const char* file, int line)
{
    if (!valid)
    {
        fprintf(stderr, "%s:%d: %s (%s row %d)\n", file, line, test, source ? source : "-", row_number);
        exit(2);
    }
}

static bool same(const char* x, const char* y)
{
    return strcmp(x, y) == 0;
}

static FILE* open_table(Table* t, const char* path)
{
    source = path;
    row_number = 0;
    *t = (Table){ 0 };
    FILE* file = fopen(path, "r");
    if (!file)
    {
        perror(path);
        exit(2);
    }
    return file;
}

// Read through EOF. The final call closes the stream, even on an empty input.
static bool next_row(Table* t, FILE* file)
{
    const bool present = fgets(t->line, sizeof(t->line), file) != NULL;
    if (present)
    {
        t->row++;
        row_number = t->row;
        char* start = t->line;
        t->n = 0;
        char delim;
        do
        {
            char* end = strpbrk(start, "\t\n");
            BUSTER_CHECK(end && end > start && t->n < (int)(sizeof(t->f) / sizeof(*t->f)));
            delim = *end;
            *end = 0;
            t->f[t->n++] = start;
            start = end + 1;
        } while (delim == '\t');
        BUSTER_CHECK(!*start);
    }
    else
    {
        const bool valid = feof(file) && !ferror(file) && t->row;
        BUSTER_CHECK(fclose(file) == 0 && valid);
    }
    return present;
}

static Tick number(const char* s)
{
    BUSTER_CHECK(*s && strspn(s, "0123456789") == strlen(s));
    errno = 0;
    const Tick t = strtoll(s, NULL, 10);
    BUSTER_CHECK(!errno && t >= 0 && t <= INT64_C(10000000000000000));
    return t;
}

static int count(const char* s, int maximum)
{
    const Tick n = number(s);
    BUSTER_CHECK(n <= maximum);
    return (int)n;
}

static bool hex_id(const char* s, size_t width)
{
    return strlen(s) == width && strspn(s, "0123456789abcdef") == width;
}

static inline double seconds(Tick value)
{
    return (double)value / BUSTER_S;
}

static inline Tick smaller(Tick a, Tick b)
{
    return a < b ? a : b;
}

static inline Tick larger(Tick a, Tick b)
{
    return a > b ? a : b;
}
