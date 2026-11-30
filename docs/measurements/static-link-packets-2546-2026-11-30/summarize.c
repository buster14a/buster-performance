// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Original summarizer for fresh_link.c's TSV evidence. No measurements are run here.
// Build: cc -std=c17 -O2 -Wall -Wextra -Werror summarize.c -o summarize
// Usage: ./summarize campaign/static-base-001.tsv campaign/static-head-001.tsv ...
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))
#define LINE_BYTES 4096
#define BUILD_ID_BYTES 32
#define KINDS 3
#define VERSIONS 3
#define METRICS 10
#define INVARIANTS 7

typedef enum Column
{
    KIND, RUN, CPU,
    OPEN_NS, OPEN_MINFLT, OPEN_MAJFLT, OPEN_HWM,
    PREPARE_NS, PREPARE_MINFLT, PREPARE_MAJFLT, PREPARE_HWM,
    BIND_NS, BIND_MINFLT, BIND_MAJFLT, BIND_HWM,
    WRITE_NS, WRITE_MINFLT, WRITE_MAJFLT, WRITE_HWM,
    OPEN_BIND_WRITE_NS, ALL_STAGES_NS,
    FILE_BYTES, ATOMS, SYMBOLS, FIXUPS, MEMBERS, SNAPSHOT_BYTES, WRITE_MODE, BUILD_ID,
    COLUMNS,
} Column;

static const char* const columns[COLUMNS] = {
    "kind", "run", "cpu",
    "open_ns", "open_minflt", "open_majflt", "open_hwm_growth_kib",
    "prepare_ns", "prepare_minflt", "prepare_majflt", "prepare_hwm_growth_kib",
    "bind_check_ns", "bind_check_minflt", "bind_check_majflt", "bind_check_hwm_growth_kib",
    "write_ns", "write_minflt", "write_majflt", "write_hwm_growth_kib",
    "open_bind_write_ns", "all_stages_ns",
    "file_bytes", "atoms", "symbols", "fixups", "members", "snapshot_bytes", "write_mode", "build_id",
};
static const char* const kinds[KINDS] = { "static", "static-pie", "dynamic" };
static const char* const versions[VERSIONS] = { "base", "head", "prefault" };
static const Column metrics[METRICS] = {
    OPEN_NS, PREPARE_NS, BIND_NS, WRITE_NS, OPEN_BIND_WRITE_NS, ALL_STAGES_NS,
    OPEN_MINFLT, PREPARE_MINFLT, BIND_MINFLT, WRITE_MINFLT,
};
static const Column invariants[INVARIANTS] = { CPU, FILE_BYTES, ATOMS, SYMBOLS, FIXUPS, MEMBERS, SNAPSHOT_BYTES };
static const Column major_faults[] = { OPEN_MAJFLT, PREPARE_MAJFLT, BIND_MAJFLT, WRITE_MAJFLT };

typedef struct Row Row;
struct Row
{
    uint64_t values[METRICS];
};

typedef struct Samples Samples;
struct Samples
{
    Row* rows;
    size_t count;
    size_t capacity;
};

typedef struct Group Group;
struct Group
{
    Samples samples[2];
    uint64_t invariant[INVARIANTS];
    char build_id[BUILD_ID_BYTES + 1];
    uint64_t rows;
    uint64_t excluded;
    uint64_t major_faults;
};

static bool number(const char* text, uint64_t* value)
{
    char* end = NULL;
    errno = 0;
    const uintmax_t parsed = strtoumax(text, &end, 10);
    const bool valid = text[0] >= '0' && text[0] <= '9' && *end == 0 && errno == 0 && parsed <= UINT64_MAX;
    *value = valid ? (uint64_t)parsed : 0;
    return valid;
}

static int named(const char* text, const char* const* names, size_t count)
{
    int result = -1;
    for (size_t i = 0; i < count; i += 1)
    {
        result = strcmp(text, names[i]) == 0 ? (int)i : result;
    }
    return result;
}

// Version names must be distinct basename tokens; directory names do not identify a build.
static int file_version(const char* path)
{
    const char* slash = strrchr(path, '/');
    const char* at = slash != NULL ? slash + 1 : path;
    int result = -1;
    unsigned matches = 0;
    while (*at != 0)
    {
        const size_t length = strcspn(at, "-_.");
        for (size_t i = 0; i < VERSIONS; i += 1)
        {
            if (length == strlen(versions[i]) && strncmp(at, versions[i], length) == 0)
            {
                result = (int)i;
                matches += 1;
            }
        }
        at += length;
        at += *at != 0 ? 1 : 0;
    }
    return matches == 1 ? result : -1;
}

static bool fields(char* line, char** result)
{
    const size_t length = strlen(line);
    bool valid = length != 0 && line[length - 1] == '\n';
    if (valid)
    {
        line[length - 1] = 0;
        if (length > 1 && line[length - 2] == '\r')
        {
            line[length - 2] = 0;
        }
    }
    size_t count = 1;
    result[0] = line;
    for (char* at = line; valid && *at != 0; at += 1)
    {
        if (*at == '\t')
        {
            *at = 0;
            valid = count < COLUMNS;
            if (valid)
            {
                result[count++] = at + 1;
            }
        }
    }
    return valid && count == COLUMNS;
}

static bool append(Samples* samples, const uint64_t* values)
{
    bool valid = true;
    if (samples->count == samples->capacity)
    {
        const size_t capacity = samples->capacity != 0 ? samples->capacity * 2 : 64;
        valid = capacity > samples->capacity && capacity <= SIZE_MAX / sizeof(Row);
        Row* rows = valid ? realloc(samples->rows, capacity * sizeof(Row)) : NULL;
        valid = rows != NULL;
        if (valid)
        {
            samples->rows = rows;
            samples->capacity = capacity;
        }
    }
    if (valid)
    {
        for (size_t m = 0; m < METRICS; m += 1)
        {
            samples->rows[samples->count].values[m] = values[metrics[m]];
        }
        samples->count += 1;
    }
    return valid;
}

static bool retain(Group* group, const uint64_t* values, const char* build_id, const char* path, uint64_t line)
{
    bool valid = strlen(build_id) == BUILD_ID_BYTES && values[WRITE_MODE] == 1;
    for (size_t b = 0; valid && b < BUILD_ID_BYTES; b += 1)
    {
        valid = (build_id[b] >= '0' && build_id[b] <= '9') || (build_id[b] >= 'a' && build_id[b] <= 'f');
    }
    if (!valid)
    {
        fprintf(stderr, "%s:%" PRIu64 ": invalid build ID or write_mode != 1\n", path, line);
    }
    for (size_t i = 0; valid && i < INVARIANTS; i += 1)
    {
        valid = group->rows == 0 || group->invariant[i] == values[invariants[i]];
        if (!valid)
        {
            fprintf(stderr, "%s:%" PRIu64 ": %s changed within kind/version\n", path, line, columns[invariants[i]]);
        }
        group->invariant[i] = values[invariants[i]];
    }
    if (valid && group->rows != 0 && strcmp(group->build_id, build_id) != 0)
    {
        fprintf(stderr, "%s:%" PRIu64 ": build_id changed within kind/version\n", path, line);
        valid = false;
    }
    uint64_t sum = values[OPEN_NS];
    const Column summed[] = { BIND_NS, WRITE_NS, PREPARE_NS };
    for (size_t i = 0; valid && i < ARRAY_LENGTH(summed); i += 1)
    {
        valid = values[summed[i]] <= UINT64_MAX - sum;
        sum += valid ? values[summed[i]] : 0;
        valid = valid && (i != 1 || sum == values[OPEN_BIND_WRITE_NS]);
    }
    valid = valid && sum == values[ALL_STAGES_NS];
    for (size_t i = 0; valid && i < ARRAY_LENGTH(major_faults); i += 1)
    {
        const uint64_t count = values[major_faults[i]];
        valid = count <= UINT64_MAX - group->major_faults;
        group->major_faults += valid ? count : 0;
    }
    if (valid)
    {
        memcpy(group->build_id, build_id, BUILD_ID_BYTES + 1);
        group->rows += 1;
        group->excluded += values[RUN] == 1 ? 1 : 0;
        valid = values[RUN] == 1 || append(&group->samples[values[RUN] != 0], values);
    }
    return valid;
}

static bool read_file(Group groups[KINDS][VERSIONS], const char* path)
{
    const int version = file_version(path);
    FILE* file = version >= 0 ? fopen(path, "r") : NULL;
    bool valid = file != NULL;
    if (!valid)
    {
        fprintf(stderr, "%s: %s\n", path, version < 0 ? "filename must contain exactly one base/head/prefault token" : strerror(errno));
    }
    char line[LINE_BYTES];
    char* split[COLUMNS];
    uint64_t line_number = 0;
    uint64_t rows = 0;
    int first_kind = -1;
    while (valid && fgets(line, sizeof(line), file) != NULL)
    {
        line_number += 1;
        valid = fields(line, split);
        if (line_number == 1)
        {
            for (size_t c = 0; valid && c < COLUMNS; c += 1)
            {
                valid = strcmp(split[c], columns[c]) == 0;
            }
        }
        else if (valid)
        {
            uint64_t values[COLUMNS] = { 0 };
            const int kind = named(split[KIND], kinds, KINDS);
            first_kind = rows == 0 ? kind : first_kind;
            valid = kind >= 0 && kind == first_kind;
            for (size_t c = RUN; valid && c < BUILD_ID; c += 1)
            {
                valid = number(split[c], &values[c]);
            }
            valid = valid && values[RUN] == rows && rows < 100000;
            valid = valid && retain(&groups[kind][version], values, split[BUILD_ID], path, line_number);
            rows += 1;
        }
        if (!valid)
        {
            fprintf(stderr, "%s:%" PRIu64 ": invalid/inconsistent TSV row, totals, or allocation failure\n", path, line_number);
        }
    }
    if (file != NULL)
    {
        valid = valid && !ferror(file) && rows != 0;
        valid = fclose(file) == 0 && valid;
        if (!valid && rows == 0)
        {
            fprintf(stderr, "%s: no complete measurement rows\n", path);
        }
    }
    return valid;
}

static int compare(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static void report(Group groups[KINDS][VERSIONS], uint64_t* sorted)
{
    puts("# Timings in ns; median is the midpoint; p90 uses nearest rank. Fresh: run 0; warm: run >=2; run 1 excluded.");
    printf("kind\tversion\tprocess\tsamples");
    for (size_t m = 0; m < METRICS; m += 1)
    {
        printf("\t%s_median", columns[metrics[m]]);
        if (m < 6)
        {
            printf("\t%s_p90", columns[metrics[m]]);
        }
    }
    putchar('\n');
    for (size_t k = 0; k < KINDS; k += 1)
    {
        for (size_t v = 0; v < VERSIONS; v += 1)
        {
            for (size_t p = 0; p < 2; p += 1)
            {
                const Samples* samples = &groups[k][v].samples[p];
                if (samples->count != 0)
                {
                    printf("%s\t%s\t%s\t%zu", kinds[k], versions[v], p == 0 ? "fresh" : "warm", samples->count);
                    for (size_t m = 0; m < METRICS; m += 1)
                    {
                        for (size_t i = 0; i < samples->count; i += 1)
                        {
                            sorted[i] = samples->rows[i].values[m];
                        }
                        qsort(sorted, samples->count, sizeof(*sorted), compare);
                        const uint64_t low = sorted[(samples->count - 1) / 2];
                        const uint64_t high = sorted[samples->count / 2];
                        printf("\t%.1Lf", (long double)low + (long double)(high - low) / 2);
                        if (m < 6)
                        {
                            printf("\t%" PRIu64, sorted[samples->count - samples->count / 10 - 1]);
                        }
                    }
                    putchar('\n');
                }
            }
        }
    }
    puts("# Invariants checked across every row, including excluded run 1. fresh_link.c emits only loaded-snapshot rows.");
    printf("kind\tversion\trows\texcluded_run1");
    for (size_t i = 0; i < INVARIANTS; i += 1)
    {
        printf("\t%s", columns[invariants[i]]);
    }
    puts("\twrite_mode\tbuild_id\tmajor_faults\tall_major_faults_zero");
    for (size_t k = 0; k < KINDS; k += 1)
    {
        for (size_t v = 0; v < VERSIONS; v += 1)
        {
            const Group* group = &groups[k][v];
            if (group->rows != 0)
            {
                printf("%s\t%s\t%" PRIu64 "\t%" PRIu64, kinds[k], versions[v], group->rows, group->excluded);
                for (size_t i = 0; i < INVARIANTS; i += 1)
                {
                    printf("\t%" PRIu64, group->invariant[i]);
                }
                printf("\t1\t%s\t%" PRIu64 "\t%s\n", group->build_id, group->major_faults, group->major_faults == 0 ? "yes" : "no");
            }
        }
    }
}

int main(int argc, char** argv)
{
    Group groups[KINDS][VERSIONS] = { 0 };
    bool valid = argc > 1;
    if (!valid)
    {
        fputs("usage: summarize FILE-base-N.tsv FILE-head-N.tsv [FILE-prefault-N.tsv ...]\n", stderr);
    }
    for (int i = 1; valid && i < argc; i += 1)
    {
        valid = read_file(groups, argv[i]);
    }
    size_t largest = 0;
    for (size_t k = 0; k < KINDS; k += 1)
    {
        for (size_t v = 0; v < VERSIONS; v += 1)
        {
            for (size_t p = 0; p < 2; p += 1)
            {
                const size_t count = groups[k][v].samples[p].count;
                largest = count > largest ? count : largest;
            }
        }
    }
    uint64_t* sorted = valid && largest <= SIZE_MAX / sizeof(uint64_t) ? malloc(largest * sizeof(uint64_t)) : NULL;
    valid = valid && sorted != NULL;
    if (valid)
    {
        report(groups, sorted);
        valid = fflush(stdout) == 0;
    }
    free(sorted);
    for (size_t k = 0; k < KINDS; k += 1)
    {
        for (size_t v = 0; v < VERSIONS; v += 1)
        {
            for (size_t p = 0; p < 2; p += 1)
            {
                free(groups[k][v].samples[p].rows);
            }
        }
    }
    return valid ? 0 : 1;
}
