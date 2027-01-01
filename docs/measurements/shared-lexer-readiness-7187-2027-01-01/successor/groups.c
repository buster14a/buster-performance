// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read one rotated wait4 screen from stdin. Infer no hashes from a
// filename. Validate shape and observations before calculating differences.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    BUSTER_PADS = 8,
    BUSTER_ARMS = 24,
    BUSTER_REPS = 11,
    BUSTER_SOURCES = 220,
    BUSTER_COLUMNS = 1024,
};

typedef struct Measure Measure;
struct Measure
{
    int samples[BUSTER_REPS];
    int median;
    int sum;
};

typedef struct Change Change;
struct Change
{
    int input[BUSTER_SOURCES];
    int before;
    int after;
    int first;
    int second;
    int positive;
    int extra;
    int peak;
    int count;
};

static Measure data[BUSTER_PADS][BUSTER_ARMS][2][BUSTER_SOURCES];
static int sizes[2][BUSTER_SOURCES];
static char lists[2][65];
static int shapes[2];
static int rounds;
static const char* const jobs[] = { "ctest220", "int32" };
static const int counts[] = { 220, 32 };

static void check(bool valid, const char* message)
{
    if (!valid)
    {
        fprintf(stderr, "screen error: %s\n", message);
        exit(2);
    }
}

static char* row(void)
{
    static char line[BUSTER_COLUMNS];
    check(fgets(line, sizeof(line), stdin) && strchr(line, '\n'), "truncated input");
    return line;
}

static int order(const void* a, const void* b)
{
    const int x = *(const int*)a;
    const int y = *(const int*)b;
    return (x > y) - (x < y);
}

static void block(int level, int p, int r, int a, const char* arm, int job)
{
    char expected[BUSTER_COLUMNS];
    snprintf(expected, sizeof(expected), "# BLOCK pad=%d rep=%d arm=%s job=%s\n", 528 * p, r, arm, jobs[job]);
    check(!strcmp(row(), expected), expected);
    int total = 0;
    for (int i = 0; i < counts[job]; i += 1)
    {
        int unit;
        int minor;
        int major;
        int size;
        check(sscanf(row(), "%d%d%d%d", &unit, &minor, &major, &size) == 4, "format");
        check(unit == i + 1 && minor > 0 && minor < 10000 && !major && size > 0, "child");
        check((!job || size == 1024) && (!sizes[job][i] || sizes[job][i] == size), "object size");
        sizes[job][i] = size;
        total += minor;
        Measure* const m = &data[p][a][job][i];
        m->samples[r] = minor;
        m->sum += minor;
        if (r + 1 == rounds)
        {
            qsort(m->samples, rounds, sizeof(int), order);
            m->median = m->samples[rounds / 2];
        }
    }
    char bin[288];
    char prefix[3];
    char list[65];
    int argc;
    int pointers;
    int length;
    int n;
    check(sscanf(row(), "VERIFY_START bin=%287s ino=%*s prefix=%2s argc=%d stack_ptrs=%d stack_bytes=%d expected_procs=%d list_sha256=%64[0-9a-f]",
                 bin, prefix, &argc, &pointers, &length, &n, list) == 7, "receipt");
    snprintf(expected, sizeof(expected), "/a%02d", a);
    check(strrchr(bin, '/') && !strcmp(strrchr(bin, '/'), expected), "slot");
    check(!strcmp(prefix, level ? "E2" : "00") && argc == (level ? 8 : 7) && pointers == 12, "flags");
    check(length > 0 && (!shapes[job] || shapes[job] == length), "stack shape");
    shapes[job] = length;
    check(n == counts[job] && strlen(list) == 64 && (!lists[job][0] || !strcmp(lists[job], list)), "list");
    check(job || !strcmp(list, "6b0906ac094f8ce78b85963a9b6dd2677f02f9aba7ccbc71c29ae8159433a568"), "ctest list");
    strcpy(lists[job], list);
    snprintf(expected, sizeof(expected), "VERIFY_DONE spawned_processes=%d list_sha256=%s\n", n, list);
    check(!strcmp(row(), expected), "completion");
    int count;
    int faults;
    check(sscanf(row(), "RUSAGE self_minflt=%*s self_majflt=%*s child_minflt=%d child_majflt=%d", &count, &faults) == 2, "rusage");
    check(total == count && !faults, "child sum");
}

static void change(Change* c, const Measure* left, const Measure* right, int source)
{
    const int delta = right->median - left->median;
    c->before += left->median;
    c->after += right->median;
    c->first += left->sum;
    c->second += right->sum;
    c->positive += delta > 0;
    c->input[source] += delta > 0;
    c->count += 1;
    if (delta > c->peak)
    {
        c->peak = delta;
    }
}

static void display(const Change* c, const char* tag, int level, int job, const char* a, const char* b, int pad)
{
    int frequent = 0;
    int always = 0;
    for (int i = 0; i < counts[job]; i += 1)
    {
        frequent += c->input[i] >= 5;
        always += c->input[i] == BUSTER_PADS;
    }
    const double n = c->count;
    printf("%s\t%d\t%s\t%s\t%s\t", tag, level, jobs[job], a, b);
    if (pad < 0)
    {
        printf("all\t");
    }
    else
    {
        printf("%d\t", pad * 528);
    }
    printf("%.8f\t%.8f\t%.8f\t%.8f\t%d\t%d\t%d\t", c->before / n, c->after / n, (c->after - c->before) / n,
           (c->second - c->first) / (n * rounds), c->extra, c->positive, c->peak);
    if (pad < 0)
    {
        printf("%d\t%d\n", frequent, always);
    }
    else
    {
        printf("-\t-\n");
    }
}

static void pair(const char* tag, char** arms, int level, int a, int b, int job)
{
    Change all = { 0 };
    for (int p = 0; p < BUSTER_PADS; p += 1)
    {
        Change x = { 0 };
        for (int i = 0; i < counts[job]; i += 1)
        {
            const Measure* const left = &data[p][a][job][i];
            const Measure* const right = &data[p][b][job][i];
            change(&x, left, right, i);
            change(&all, left, right, i);
        }
        x.extra = x.after > x.before;
        all.extra += x.extra;
        display(&x, tag, level, job, arms[a], arms[b], p);
    }
    display(&all, tag, level, job, arms[a], arms[b], -1);
}

int main(int argc, char** argv)
{
    check(argc >= 9, "usage: groups TAG LEVEL REPS t4p t4s isolated PRIVATE SHARED ...");
    const char* const tag = argv[1];
    const int level = atoi(argv[2]);
    rounds = atoi(argv[3]);
    const int n = argc - 4;
    char** const arms = argv + 4;
    check((level == 0 || level == 2) && rounds > 0 && rounds <= BUSTER_REPS && rounds % 2, "mode or repeats");
    check(n <= BUSTER_ARMS && n % 2 && !strcmp(arms[0], "t4p") && !strcmp(arms[1], "t4s") && !strcmp(arms[2], "isolated"), "roles");
    for (int p = 0; p < BUSTER_PADS; p += 1)
    {
        for (int r = 0; r < rounds; r += 1)
        {
            for (int pos = 0; pos < n; pos += 1)
            {
                const int a = (pos + r) % n;
                block(level, p, r, a, arms[a], 0);
                block(level, p, r, a, arms[a], 1);
            }
        }
    }
    check(fgetc(stdin) == EOF && !ferror(stdin), "trailing data");
    for (int j = 0; j < 2; j += 1)
    {
        pair(tag, arms, level, 0, 1, j);
        pair(tag, arms, level, 2, 1, j);
        for (int k = 3; k < n; k += 2)
        {
            pair(tag, arms, level, k, k + 1, j);
            pair(tag, arms, level, 1, k + 1, j);
            pair(tag, arms, level, 2, k, j);
            pair(tag, arms, level, 0, k + 1, j);
        }
    }
    check(!fflush(stdout), "output");
    return 0;
}
