// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Diagnose changes within one pad, in two distinct sets of untimed
// wait4 runs. Separate the per-launch mean from per-source medians.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    BUSTER_PADS = 8,
    BUSTER_PROGRAMS = 6,
    BUSTER_JOBS = 2,
    BUSTER_REPS = 5,
    BUSTER_UNITS = 220,
};

typedef struct Record Record;
struct Record
{
    int sum;
    int faults[BUSTER_UNITS][BUSTER_REPS];
};

static Record data[BUSTER_PADS][BUSTER_PROGRAMS][BUSTER_JOBS];
static int sizes[BUSTER_JOBS][BUSTER_UNITS];
static const int counts[] = { 220, 32 };
static const char* const jobs[] = { "ctest220", "tiny" };

static void check(bool valid, const char* field)
{
    if (!valid)
    {
        fprintf(stderr, "invalid outlier screen: %s\n", field);
        exit(2);
    }
}

static void block(FILE* file, const char* arm, int level, int rep, int pad, int job, int* shape, Record* r)
{
    char line[1024];
    char expected[256];
    const int count = counts[job];
    snprintf(expected, sizeof(expected), "# O%d rep=%d pad=%d arm=%s job=%s\n", level, rep + 1, pad, arm, jobs[job]);
    check(fgets(line, sizeof(line), file) && !strcmp(line, expected), expected);

    char name[256];
    char prefix[3];
    char list[65];
    int argc;
    int pointers;
    int length;
    int children;
    check(fgets(line, sizeof(line), file) != NULL, expected);
    check(sscanf(line, "VERIFY_START bin=%255s ino=%*s prefix=%2s argc=%d stack_ptrs=%d stack_bytes=%d expected_procs=%d list_sha256=%64[0-9a-f]",
                 name, prefix, &argc, &pointers, &length, &children, list) == 7, expected);
    snprintf(expected, sizeof(expected), "/b_%s", arm);
    check(strrchr(name, '/') && !strcmp(strrchr(name, '/'), expected), name);
    check(!strcmp(prefix, level ? "E2" : "00") && argc == (level ? 8 : 7) && pointers == 12, name);
    check(length > 0 && (*shape == 0 || *shape == length), name);
    *shape = length;
    check(children == count && strlen(list) == 64, name);
    const char* const hash = job ? "37bca41a9922c1bc0e19b1fc6514a807225884b51e9df19c43cb6f4ea247469b"
                                 : "6b0906ac094f8ce78b85963a9b6dd2677f02f9aba7ccbc71c29ae8159433a568";
    check(!strcmp(list, hash), name);
    snprintf(expected, sizeof(expected), "VERIFY_DONE spawned_processes=%d list_sha256=%s\n", count, hash);
    check(fgets(line, sizeof(line), file) && !strcmp(line, expected), expected);
    int total;
    int major;
    check(fgets(line, sizeof(line), file) != NULL, name);
    check(sscanf(line, "RUSAGE self_minflt=%*s self_majflt=%*s child_minflt=%d child_majflt=%d", &total, &major) == 2, name);
    check(!major, name);
    int sum = 0;
    for (int j = 0; j < count; j += 1)
    {
        int unit;
        int minor;
        int bytes;
        check(fgets(line, sizeof(line), file) != NULL, name);
        check(sscanf(line, "%d%d%d%d", &unit, &minor, &major, &bytes) == 4, name);
        check(unit == j + 1 && minor > 0 && minor < 10000 && !major && bytes > 0, name);
        check(!sizes[job][j] || sizes[job][j] == bytes, "object size");
        check(!job || bytes == 1024, "int object");
        sizes[job][j] = bytes;
        sum += minor;
        r->faults[j][rep] = minor;
    }
    check(sum == total, "rusage");
    r->sum += sum;
}

static int median(const int* v, int n)
{
    int a[BUSTER_REPS];
    for (int i = 0; i < n; i += 1)
    {
        int j = i;
        while (j && v[i] < a[j - 1])
        {
            a[j] = a[j - 1];
            j -= 1;
        }
        a[j] = v[i];
    }
    return a[n / 2];
}

static void compare(const char* const* arms, int level, int n, int a, int b, int job)
{
    const int count = counts[job];
    int positives[BUSTER_UNITS] = { 0 };
    int total = 0;
    int higher = 0;
    int more = 0;
    int before = 0;
    int after = 0;
    for (int p = 0; p < BUSTER_PADS; p += 1)
    {
        const Record* const left = &data[p][a][job];
        const Record* const right = &data[p][b][job];
        before += left->sum;
        after += right->sum;
        int greater = 0;
        for (int j = 0; j < count; j += 1)
        {
            const int d = median(right->faults[j], n) - median(left->faults[j], n);
            positives[j] += d > 0;
            greater += d > 0;
        }
        const int difference = right->sum - left->sum;
        const double den = count * n;
        printf("%d\t%d\t%s\t%s\t%s\t%d\t%.8f\t%.8f\t%.8f\t%d\t%d\t-\t-\n", n, level, jobs[job], arms[a], arms[b],
               p * 528, left->sum / den, right->sum / den, difference / den, difference > 0, greater);
        total += greater;
        higher += difference > 0;
    }
    int all = 0;
    for (int j = 0; j < count; j += 1)
    {
        more += positives[j] >= 6;
        all += positives[j] == BUSTER_PADS;
    }
    const double den = count * n * BUSTER_PADS;
    printf("%d\t%d\t%s\t%s\t%s\tall\t%.8f\t%.8f\t%.8f\t%d\t%d\t%d\t%d\n", n, level, jobs[job], arms[a], arms[b],
           before / den, after / den, (after - before) / den, higher, total, more, all);
}

static void series(int level, int reps, const char* const* arms, int m)
{
    char path[128];
    snprintf(path, sizeof(path), "outliers/raw/%sscreen-O%d.tsv", reps == 5 ? "d5-" : "", level);
    FILE* const file = fopen(path, "r");
    check(file != NULL, path);
    int shape[BUSTER_JOBS] = { 0 };
    memset(data, 0, sizeof(data));
    memset(sizes, 0, sizeof(sizes));
    for (int p = 0; p < BUSTER_PADS; p += 1)
    {
        for (int r = 0; r < reps; r += 1)
        {
            for (int a = 0; a < m; a += 1)
            {
                for (int j = 0; j < BUSTER_JOBS; j += 1)
                {
                    block(file, arms[a], level, r, p * 528, j, &shape[j], &data[p][a][j]);
                }
            }
        }
    }
    check(fgetc(file) == EOF && !ferror(file) && !fclose(file), path);
    for (int job = 0; job < BUSTER_JOBS; job += 1)
    {
        for (int i = 0; i < m; i += 2)
        {
            compare(arms, level, reps, i, i + 1, job);
            if (i)
            {
                compare(arms, level, reps, 1, i + 1, job);
                compare(arms, level, reps, 0, i, job);
            }
        }
    }
}

int main(void)
{
    const char* const first[] = { "t4p", "t4s", "d1p", "d1s", "d2p", "d2s" };
    const char* const next[] = { "t4p", "t4s", "d5p", "d5s" };
    puts("reps\tlevel\tjob\tref\ttrial\tpad\tbefore\tafter\tdelta\tpads_up\tpositive_medians\tunits_up_6plus\tunits_up_all");
    for (int level = 0; level <= 2; level += 2)
    {
        series(level, 3, first, 6);
        series(level, 5, next, 4);
    }
    check(!fflush(stdout), "output");
    return 0;
}
