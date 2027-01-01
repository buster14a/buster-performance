// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Independently check the two startup verdicts in the #7187 reader. The
// original reader validates the complete protocol and both intervals. Here
// use the repeated samples directly and compare integers before rounding.
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    BUSTER_ROUNDS = 25,
    BUSTER_SETS = 4,
    BUSTER_COPIES = 4 * BUSTER_SETS,
    BUSTER_FIELDS = 27,
};

typedef struct Product Product;
struct Product
{
    // One factor per file and order, at most 16 factors of at most 64 bits.
    uint64_t word[BUSTER_COPIES];
};

typedef struct Sample Sample;
struct Sample
{
    uint64_t time[BUSTER_ROUNDS];
    uint64_t faults[BUSTER_ROUNDS];
    unsigned count;
};

typedef struct Decision Decision;
struct Decision
{
    bool over;
    long double ratio;
    int64_t delta;
    unsigned copies;
};

static void check(bool valid, const char* message)
{
    if (!valid)
    {
        fprintf(stderr, "invalid startup record: %s\n", message);
        exit(2);
    }
}

static void multiply(Product* p, uint64_t n)
{
    __uint128_t carry = 0;
    for (unsigned j = 0; j < BUSTER_COPIES; j += 1)
    {
        const __uint128_t v = (__uint128_t)p->word[j] * n + carry;
        p->word[j] = (uint64_t)v;
        carry = v >> 64;
    }
    check(!carry, "product overflow");
}

static bool greater(const Product* x, const Product* y)
{
    int j = BUSTER_COPIES - 1;
    while (j > 0 && x->word[j] == y->word[j])
    {
        j -= 1;
    }
    return x->word[j] > y->word[j];
}

static int order(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static uint64_t median(uint64_t* values)
{
    qsort(values, BUSTER_ROUNDS, sizeof(*values), order);
    return values[BUSTER_ROUNDS / 2];
}

static Decision decide(const char* pair, const char* job, const char* pad, unsigned attempt)
{
    char path[512];
    const unsigned sets = 2 * attempt;
    const int n = snprintf(path, sizeof(path), "small/runs/%s/%s/p%s/attempt-%u-n%u/raw.txt", pair, job, pad, attempt, sets);
    check(n > 0 && (size_t)n < sizeof(path), "path");
    FILE* const file = fopen(path, "r");
    check(file != NULL, path);
    Sample samples[2][BUSTER_COPIES] = { 0 };
    char line[1024];
    while (fgets(line, sizeof(line), file))
    {
        if (strncmp(line, "sample ", 7) == 0 && strstr(line, " state=self "))
        {
            unsigned round_n;
            unsigned set;
            unsigned slot;
            unsigned copy;
            char direction;
            char side;
            const int fields = sscanf(line, "sample round=%u order=%c set=%u slot=%u arm=%c%u ", &round_n, &direction, &set, &slot, &side, &copy);
            check(fields == 6 && (direction == 'F' || direction == 'R') && set < sets, path);
            check((side == 'A' || side == 'B') && (copy == 1 || copy == 2) && slot % 2, path);
            const unsigned id = set * 4 + 2 * (direction == 'R') + copy - 1;
            Sample* const s = &samples[side == 'B'][id];
            check(s->count < BUSTER_ROUNDS && round_n == s->count + 1, path);
            const char* const values = strstr(line, " wall_ns=");
            check(values != NULL && sscanf(values, " wall_ns=%" SCNu64 " faults=%" SCNu64, &s->time[s->count], &s->faults[s->count]) == 2, path);
            check(s->time[s->count] && s->time[s->count] <= UINT64_MAX / 101 && s->faults[s->count] <= UINT32_MAX, path);
            s->count += 1;
        }
    }
    check(!ferror(file) && fclose(file) == 0, path);

    Product a = { .word = { 1 } };
    Product b = { .word = { 1 } };
    long double log_ratio = 0;
    Decision d = { .copies = sets * 4 };
    for (unsigned i = 0; i < d.copies; i += 1)
    {
        check(samples[0][i].count == BUSTER_ROUNDS && samples[1][i].count == BUSTER_ROUNDS, path);
        const uint64_t before = median(samples[0][i].time);
        const uint64_t after = median(samples[1][i].time);
        multiply(&a, before * 101);
        multiply(&b, after * 100);
        log_ratio += logl((long double)after / before);
        d.delta += (int64_t)median(samples[1][i].faults) - (int64_t)median(samples[0][i].faults);
    }
    d.over = greater(&b, &a);
    d.ratio = expl(log_ratio / d.copies);
    return d;
}

static double number(const char* field)
{
    char* end;
    const double x = strtod(field, &end);
    check(end != field && *end == 0 && isfinite(x), field);
    return x;
}

static void cell(char* row)
{
    char* column[BUSTER_FIELDS];
    char* state = NULL;
    unsigned count = 0;
    for (char* f = strtok_r(row, "\t\n", &state); f != NULL; f = strtok_r(NULL, "\t\n", &state))
    {
        check(count < BUSTER_FIELDS, "long row");
        column[count++] = f;
    }
    check(count == BUSTER_FIELDS, "short row");
    const char* const pair = column[0];
    const char* const job = column[4];
    const char* const pad = column[5];
    const bool tiny = strcmp(job, "tiny") == 0;
    check(tiny || strcmp(job, "ctest220") == 0, job);
    const Decision first = decide(pair, job, pad, 1);
    check(fabsl(first.ratio - number(column[6])) < 1e-12L && number(column[7]) == (int)first.over, "first or retest");
    const Decision d = first.over ? decide(pair, job, pad, 2) : first;
    const unsigned launches = tiny ? 1 : 220;
    const unsigned denominator = launches * d.copies;
    check(fabsl(d.ratio - number(column[8])) < 1e-12L, "deciding ratio");
    check(fabs(number(column[26]) - (double)d.delta / denominator) < 1e-14, "page fault delta");
    printf("%s\t%s\t%s\t%s\t%s\t%s\t%u\t%" PRId64 "\t%u\t%d\t%d\t%s\n",
           pair, column[1], column[2], column[3], job, pad, 1 + first.over, d.delta, denominator, d.over, d.delta > 0,
           d.over || d.delta > 0 ? "FAIL" : "PASS");
}

int main(void)
{
    Product x = { .word = { 1 } };
    Product y = { .word = { 1 } };
    for (int i = 0; i < BUSTER_COPIES; i += 1)
    {
        multiply(&x, UINT64_C(1010000000) * 100);
        multiply(&y, UINT64_C(1000000000) * 101);
    }
    check(!greater(&x, &y) && !greater(&y, &x), "1.01 is allowed");
    x.word[0] += 1;
    check(greater(&x, &y) && !greater(&y, &x), "one unit over");
    char line[4096];
    check(fgets(line, sizeof(line), stdin) && strstr(line, "\tdelta_per_file\n"), "missing table header");
    puts("pair\tbase\tcandidate\tlevel\tworkload\tpad\tattempt\tfault_num\tfault_den\ttime_fail\tfault_fail\tverdict");
    int n = 0;
    while (fgets(line, sizeof(line), stdin))
    {
        cell(line);
        n += 1;
    }
    check(n >= 32 && n % 16 == 0 && !ferror(stdin) && fflush(stdout) == 0, "table length or stream error");
    return 0;
}
