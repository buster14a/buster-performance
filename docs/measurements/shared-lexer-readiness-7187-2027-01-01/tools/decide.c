// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check a frozen comparison list against the independently replayed tables.
// For sweeps, recompute each ratio and the decision from raw self samples.
// The upstream reader separately validates every slot and the early-stop rule.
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
    BUSTER_PADS = 8,
    BUSTER_CORPORA = 8,
    BUSTER_MODES = 4,
    BUSTER_COPIES = 4,
    BUSTER_ROUNDS = 25,
    BUSTER_MAX = 32,
};

static const char* const names[] = { "sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk" };

typedef struct Trial Trial;
struct Trial
{
    char key[64];
    char base[64];
    char arm[64];
    char level[4];
    uint16_t startup;
    uint64_t sweep;
    unsigned slow;
    unsigned extra;
    unsigned misses;
    unsigned repeats;
    unsigned worst;
    double peak;
};

typedef struct Reading Reading;
struct Reading
{
    uint64_t total[2];
    bool over;
};

static Trial trials[BUSTER_MAX];
static size_t count;

static void check(bool valid, const char* description)
{
    if (!valid)
    {
        fprintf(stderr, "invalid qualification evidence: %s\n", description);
        exit(2);
    }
}

static size_t which(const char* x, const char* const* list, size_t n)
{
    size_t i = 0;
    while (i < n && strcmp(x, list[i]))
    {
        i += 1;
    }
    check(i < n, x);
    return i;
}

static Trial* trial(const char* key)
{
    size_t i = 0;
    while (i < count && strcmp(key, trials[i].key))
    {
        i += 1;
    }
    return i == count ? NULL : trials + i;
}

static FILE* open_file(const char* path)
{
    FILE* const file = fopen(path, "r");
    check(file != NULL, path);
    return file;
}

static void plan(const char* path)
{
    FILE* const file = open_file(path);
    char line[256];
    while (fgets(line, sizeof(line), file))
    {
        check(count < BUSTER_MAX, "too many pairs");
        Trial* const t = trials + count;
        char more;
        check(sscanf(line, "%63s%63s%63s%3s %c", t->key, t->base, t->arm, t->level, &more) == 4, path);
        check(!trial(t->key) && strspn(t->key, "abcdefghijklmnopqrstuvwxyz0123456789-") == strlen(t->key), line);
        check(!strcmp(t->level, "0") || !strcmp(t->level, "2"), line);
        check(strcmp(t->base, t->arm) != 0, line);
        count += 1;
    }
    check(count && !ferror(file) && !fclose(file), path);
}

static int order(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static bool exceeds(uint64_t a, uint64_t b)
{
    return (__uint128_t)100 * b > (__uint128_t)101 * a;
}

static Reading read_cell(const Trial* t, const char* job, unsigned pad, bool again, unsigned rounds)
{
    static const char* const labels[] = { "main", "head", "head-again", "main-again" };
    const unsigned copies = again ? 4 : 2;
    check(rounds >= 13 && rounds <= BUSTER_ROUNDS && rounds % 2, "rounds");
    check(!again || rounds == BUSTER_ROUNDS, "short retest");
    char path[256];
    const int n = snprintf(path, sizeof(path), "sweeps/%s/results/raw/p%u-%s%s.raw", t->key, pad, job, again ? "-again" : "");
    check(n > 0 && (size_t)n < sizeof(path), "path");
    FILE* const file = open_file(path);
    uint64_t series[BUSTER_MODES][BUSTER_COPIES][BUSTER_ROUNDS];
    unsigned used[BUSTER_MODES][BUSTER_COPIES] = { 0 };
    char line[512];
    while (fgets(line, sizeof(line), file))
    {
        if (!strncmp(line, "sample ", 7) && strstr(line, " state=self "))
        {
            unsigned round;
            unsigned copy;
            uint64_t time;
            char label[32];
            const int fields = sscanf(line, "sample round=%u slot=%*u label=%31s prev=%*s state=self wall_ns=%" SCNu64
                                           " faults=%*s rss_kb=%*s copy=%u", &round, label, &time, &copy);
            check(fields == 4 && copy < copies && round > 0 && round <= rounds, path);
            const size_t j = which(label, labels, BUSTER_MODES);
            check(++used[j][copy] == round && time && time <= UINT64_MAX / 8, path);
            series[j][copy][round - 1] = time;
        }
    }
    check(!ferror(file) && !fclose(file), path);
    Reading result = { 0 };
    for (unsigned j = 0; j < BUSTER_MODES; j += 1)
    {
        for (unsigned k = 0; k < copies; k += 1)
        {
            check(used[j][k] == rounds, path);
            qsort(series[j][k], rounds, sizeof(uint64_t), order);
            result.total[j == 1 || j == 2] += series[j][k][rounds / 2];
        }
    }
    result.over = exceeds(result.total[0], result.total[1]);
    return result;
}

static double ratio(Reading r)
{
    return (double)r.total[1] / r.total[0];
}

static int64_t integer(const char* field)
{
    char* end;
    const int64_t x = strtoimax(field, &end, 10);
    check(end != field && *end == 0 && x > INT32_MIN && x < INT32_MAX, field);
    return x;
}

static double number(const char* field)
{
    char* end;
    const double x = strtod(field, &end);
    check(end != field && *end == 0 && isfinite(x), field);
    return x;
}

static void inspect(const char* path, bool full)
{
    FILE* const file = open_file(path);
    char line[1024];
    check(fgets(line, sizeof(line), file) && strstr(line, full ? "\tover\n" : "\tverdict\n"), path);
    while (fgets(line, sizeof(line), file))
    {
        char* f[15];
        size_t used = 0;
        char* state = NULL;
        for (char* p = strtok_r(line, "\n\t", &state); p; p = strtok_r(NULL, "\n\t", &state))
        {
            check(used < 15, "long row");
            f[used++] = p;
        }
        check(used == (full ? 15 : 12), "short row");
        Trial* const t = trial(f[0]);
        if (t)
        {
            check(!strcmp(f[1], t->base) && !strcmp(f[2], t->arm) && !strcmp(f[3], t->level), f[0]);
            const unsigned pad = (unsigned)integer(f[5]);
            check(pad % 528 == 0 && pad / 528 < BUSTER_PADS, f[5]);
            if (full)
            {
                const unsigned id = which(f[4], names, BUSTER_CORPORA) * BUSTER_PADS + pad / 528;
                const uint64_t bit = UINT64_C(1) << id;
                check(!(t->sweep & bit), "duplicate sweep");
                t->sweep |= bit;
                const Reading first = read_cell(t, f[4], pad, false, (unsigned)integer(f[7]));
                check(ratio(first) == number(f[6]) && first.over == integer(f[9]), "first estimate or retest");
                const Reading final = first.over ? read_cell(t, f[4], pad, true, (unsigned)integer(f[13])) : first;
                check(first.over || integer(f[7]) == integer(f[13]), "round count");
                check(ratio(final) == number(f[10]) && final.over == integer(f[14]), "deciding estimate");
                t->repeats += first.over;
                t->misses += final.over;
                if (ratio(final) > t->peak)
                {
                    t->peak = ratio(final);
                    t->worst = id;
                }
            }
            else
            {
                static const char* const jobs[] = { "tiny", "ctest220" };
                const unsigned j = which(f[4], jobs, 2);
                const unsigned bit = 1u << (j * BUSTER_PADS + pad / 528);
                check(!(t->startup & bit), "duplicate startup");
                t->startup |= bit;
                const int64_t attempt = integer(f[6]);
                check((attempt == 1 || attempt == 2) && integer(f[8]) == (j ? 220 : 1) * 8 * attempt, "fault denominator");
                const bool extra = integer(f[7]) > 0;
                const int64_t slow = integer(f[9]);
                check((slow == 0 || slow == 1) && integer(f[10]) == extra, "limit");
                check(!strcmp(f[11], slow || extra ? "FAIL" : "PASS"), "verdict");
                t->slow += slow;
                t->extra += extra;
            }
        }
    }
    check(!ferror(file) && !fclose(file), path);
}

int main(int argc, char** argv)
{
    check(argc == 3 || (argc == 4 && !strcmp(argv[3], "--require-pass")), "usage: decide PLAN TABLES [--require-pass]");
    check(!exceeds(100, 101) && exceeds(1000000000, 1010000001), "boundary");
    plan(argv[1]);
    char path[4096];
    for (unsigned j = 0; j < 2; j += 1)
    {
        const int n = snprintf(path, sizeof(path), "%s/%s.tsv", argv[2], j ? "cells" : "startup");
        check(n > 0 && (size_t)n < sizeof(path), "path");
        FILE* const file = fopen(path, "r");
        if (file)
        {
            check(!fclose(file), "table");
            inspect(path, j);
        }
        else
        {
            check(j && errno == ENOENT, path);
        }
    }
    puts("pair\tbase\tcandidate\tlevel\tstartup_cells\tslow\tfaults_up\tcorpus_cells\tretests\tover\tworst\tcorpus\tpad\tdecision");
    bool pass = true;
    for (size_t k = 0; k < count; k += 1)
    {
        const Trial* const t = trials + k;
        check(!t->startup || t->startup == UINT16_MAX, "incomplete startup");
        check(!t->sweep || t->sweep == UINT64_MAX, "incomplete sweep");
        const bool loss = t->slow || t->extra || t->misses;
        check(!t->sweep || (t->startup && !t->slow && !t->extra), "corpus trial before startup pass");
        const bool pending = !t->startup || !t->sweep;
        pass &= !loss && !pending;
        printf("%s\t%s\t%s\t%s\t%d\t%u\t%u\t%d\t%u\t%u\t", t->key, t->base, t->arm, t->level, t->startup ? 16 : 0,
               t->slow, t->extra, t->sweep ? 64 : 0, t->repeats, t->misses);
        if (t->sweep)
        {
            printf("%.17g\t%s\t%u\t", t->peak, names[t->worst / BUSTER_PADS], t->worst % BUSTER_PADS * 528);
        }
        else
        {
            printf("-\t-\t-\t");
        }
        puts(loss ? "FAIL" : pending ? "PENDING" : "PASS");
    }
    check(!fflush(stdout), "output");
    return argc == 4 && !pass;
}
