// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Decode the three fresh processes per build and corpus, and keep routine sums.
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RUNS = 3, MAX_FUNCTIONS = 4096 };
static const char* const corpus[] = { "ctest220", "musl1336", "lua33", "sqlite3", "shell", "raddbg", "radbin", "lnk" };
static const char* const arms[] = { "base", "head" };

typedef struct Counts Counts;
struct Counts
{
    uint64_t v[4];
};

static char names[MAX_FUNCTIONS][256];
static Counts sums[MAX_FUNCTIONS];

static void require(bool ok, const char* where)
{
    if (!ok)
    {
        fprintf(stderr, "check failed in %s\n", where);
        exit(2);
    }
}

static void append(Counts* total, Counts row)
{
    for (unsigned j = 0u; j < 4u; j += 1u)
    {
        total->v[j] += row.v[j];
    }
}

static void emit(FILE* out, Counts row)
{
    fprintf(out, "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", row.v[0], row.v[1], row.v[2], row.v[3]);
}

static unsigned functions(const char* dir)
{
    char path[4096];
    require((size_t)snprintf(path, sizeof(path), "%s/names", dir) < sizeof(path), dir);
    FILE* const map = fopen(path, "r");
    require(map != NULL, path);
    unsigned n = 0u;
    unsigned seen = 0u;
    char line[1024];
    while (fgets(line, sizeof(line), map))
    {
        if (strstr(line, " functions, "))
        {
            require(sscanf(line, "%u", &seen) == 1, path);
            break;
        }
        require(n < MAX_FUNCTIONS && sscanf(line, "%255s", names[n]) == 1, path);
        n += 1u;
    }
    require(n == seen && n != 0u && !ferror(map) && fclose(map) == 0, path);
    return n;
}

static Counts read_pass(const char* dir, unsigned pass, const char* key, unsigned n)
{
    char path[4096];
    require((size_t)snprintf(path, sizeof(path), "%s/run%u/%s.log", dir, pass, key) < sizeof(path), dir);
    FILE* const file = fopen(path, "rb");
    require(file != NULL, path);
    Counts total = { 0 };
    for (unsigned i = 0u; i < n; i += 1u)
    {
        Counts row;
        require(fread(&row, sizeof(row), 1u, file) == 1u, path);
        require(row.v[3] <= row.v[2] && row.v[2] <= row.v[1], path);
        append(&total, row);
        append(&sums[i], row);
    }
    require(total.v[3] != 0u && fgetc(file) == EOF && !ferror(file) && fclose(file) == 0, path);
    return total;
}

int main(int argc, char** argv)
{
    require(argc == 4, "usage: decode BASE HEAD FIRST_RUN > cache/runs.tsv");
    const unsigned start = (unsigned)atoi(argv[3]);
    FILE* const report = fopen("cache/changes.tsv", "w");
    require(report != NULL, "report");
    puts("corpus\tarm\trun\tevents\tline_visits\tl1_fills\tl2_fills");
    fputs("corpus\tmetric\tbase_mean\thead_mean\tchange_percent\n", report);
    const char* const metric[] = { "events", "line_visits", "l1_fills", "l2_fills" };
    for (unsigned c = 0u; c < sizeof(corpus) / sizeof(*corpus); c += 1u)
    {
        const char* const key = corpus[c];
        char path[1024];
        snprintf(path, sizeof(path), "cache/%s.tsv", key);
        FILE* const table = fopen(path, "w");
        require(table != NULL, path);
        fputs("arm\tfunction\tevents\tline_visits\tl1_fills\tl2_fills\n", table);
        Counts pair[2] = { 0 };
        for (unsigned arm = 0u; arm < 2u; arm += 1u)
        {
            const char* const dir = argv[1u + arm];
            const unsigned n = functions(dir);
            memset(sums, 0, sizeof(sums));
            for (unsigned pass = 0u; pass < RUNS; pass += 1u)
            {
                const Counts result = read_pass(dir, start + pass, key, n);
                append(&pair[arm], result);
                printf("%s\t%s\t%u", key, arms[arm], pass + 1u);
                emit(stdout, result);
            }
            for (unsigned i = 0u; i < n; i += 1u)
            {
                if (sums[i].v[0] != 0u)
                {
                    fprintf(table, "%s\t%s", arms[arm], names[i]);
                    emit(table, sums[i]);
                }
            }
        }
        for (unsigned i = 0u; i < 4u; i += 1u)
        {
            const double base = (double)pair[0].v[i];
            const double head = (double)pair[1].v[i];
            require(base != 0.0, key);
            fprintf(report, "%s\t%s\t%.2f\t%.2f\t%+.4f\n", key, metric[i], base / RUNS, head / RUNS, 100.0 * (head / base - 1.0));
        }
        require(!ferror(table) && fclose(table) == 0, path);
    }
    require(!ferror(report) && fclose(report) == 0, "report");
    return ferror(stdout) ? 1 : 0;
}
