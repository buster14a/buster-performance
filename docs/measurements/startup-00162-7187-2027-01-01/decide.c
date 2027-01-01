// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Offline decision for one complete interleaved comparison block. Adapted
// from f9debacd24. Exit 0 for pass, 1 for a measured loss, 2 for bad data.
#include "screen.h"
#include <limits.h>
#include <stdarg.h>

typedef struct Record Record;
struct Record
{
    FILE* file;
    int arms;
    char line[BUSTER_LINE];
    char dir[BUSTER_PATH];
    char list_hash[BUSTER_HEX];
    char image[BUSTER_ARMS][BUSTER_HEX];
    unsigned long long inode[BUSTER_ARMS * BUSTER_COPIES];
    int samples[BUSTER_SOURCES][BUSTER_ARMS][BUSTER_REPEATS];
};

static void read_line(Record* r)
{
    check(fgets(r->line, sizeof(r->line), r->file) && strchr(r->line, '\n'), "missing or truncated row");
}

static void match(const Record* r, const char* format, ...)
{
    char expected[BUSTER_LINE];
    va_list ap;
    va_start(ap, format);
    int n = vsnprintf(expected, sizeof(expected), format, ap);
    va_end(ap);
    check(n > 0 && n < (int)sizeof(expected) && !strcmp(r->line, expected), format);
}

// All files are live together. Distinct inodes must hold across groups too.
static unsigned long long inodes[BUSTER_GROUPS * BUSTER_ARMS * BUSTER_COPIES];
static int used;

static void copies(Record* r, int block, const Group* group)
{
    digest("lists.sha256", group->list, r->list_hash);
    read_line(r);
    const char* dir = strrchr(r->line, ' ');
    const char base[] = "/dev/shm/wf7187-units.";
    check(dir && !strncmp(dir + 1, base, sizeof(base) - 1) && strlen(dir + 1) == sizeof(base) + 8, "temporary name");
    check(strspn(dir + sizeof(base), "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") == 8, "temporary suffix");
    memcpy(r->dir, dir + 1, sizeof(base) + 7);
    r->dir[sizeof(base) + 7] = '\0';
    match(r, "# block %d O%d pad %d list %s %d %s %s\n", block, group->level, group->pad, group->list, group->count, r->list_hash, r->dir);
    for (int a = 0; a < r->arms; a += 1)
    {
        char key[BUSTER_PATH];
        image_name(key, a, group->pad);
        digest(manifests[a], key, r->image[a]);
        for (int c = 0; c < BUSTER_COPIES; c += 1)
        {
            int k = a * BUSTER_COPIES + c;
            read_line(r);
            unsigned long long ino = 0;
            check(sscanf(r->line, "# copy %*s %*s %20llu", &ino) == 1 && ino > 0 && ino < LLONG_MAX, "inode");
            match(r, "# copy %s %d %llu %s\n", names[a], c, ino, r->image[a]);
            for (int i = 0; i < used; i += 1)
            {
                check(inodes[i] != ino, "reused inode");
            }
            inodes[used] = ino;
            used += 1;
            r->inode[k] = ino;
        }
    }
    for (int i = 0; i < r->arms; i += 1)
    {
        for (int j = 0; j < i; j += 1)
        {
            check(strcmp(r->image[i], r->image[j]), "duplicate image");
        }
    }
}

static void launch(Record* r, int level, const Group* group, int sample, int pos)
{
    // Independent expansion of the 28 rows in PLAN.md. The first 24
    // cover every (copy, position, arm) once. Rotation i+3 reverses i.
    static const char* const order[] = {
        "015243",
        "120354",
        "231405",
        "342510",
        "453021",
        "504132",
    };
    static const char* const slice[] = {
        "0162534",
        "4352610",
        "1203645",
        "5463021",
        "2314056",
        "6504132",
        "3425160",
        "0615243",
        "4536201",
        "1026354",
        "5640312",
        "2130465",
        "6051423",
        "3241506",
    };
    static const char slice_rows[] = "ADEHFGJCILEHNGJKILMBNADKCFMB";
    static const char rotations[] = "0134245150231340451202353401";
    static const char copies_by_row[] = "0123123023013012012312302301";
    int cycle = sample / 4;
    int rotation = sample % 4;
    int copy = copies_by_row[sample] - '0';
    const char* sequence = r->arms == 7 ? slice[slice_rows[sample] - 'A'] : order[rotations[sample] - '0'];
    int a = sequence[pos] - '0';
    read_line(r);
    match(r, "# slot %d %d %d %s %d\n", cycle, rotation, pos, names[a], copy);
    int sum = 0;
    for (int i = 0; i < group->count; i += 1)
    {
        read_line(r);
        int index;
        int minor;
        int major;
        long long size;
        check(sscanf(r->line, "%4d%7d%7d%16lld", &index, &minor, &major, &size) == 4 &&
              index == i + 1 && minor > 0 && minor < 10000 && !major && size > 0, "child result");
        match(r, "%d\t%d\t0\t%lld\n", i + 1, minor, size);
        r->samples[i][a][sample] = minor;
        sum += minor;
    }
    int bytes = level ? 341 : 332;
    read_line(r);
    match(r, "VERIFY_START bin=%s/a%02dc%02d ino=%llu prefix=%s argc=%d stack_ptrs=12 stack_bytes=%d expected_procs=%d list_sha256=%s\n",
          r->dir, a, copy, r->inode[a * BUSTER_COPIES + copy], level ? "E2" : "00", level ? 8 : 7, bytes, group->count, r->list_hash);
    read_line(r);
    match(r, "VERIFY_DONE spawned_processes=%d list_sha256=%s\n", group->count, r->list_hash);
    read_line(r);
    int self;
    check(sscanf(r->line, "RUSAGE self_minflt=%7d", &self) == 1 && self >= 0, "launcher faults");
    double n = group->count;
    match(r, "RUSAGE self_minflt=%d self_majflt=0 child_minflt=%d child_majflt=0 total_minflt=%d total_majflt=0 self_per_file=%.3f child_per_file=%.3f total_per_file=%.3f\n",
          self, sum, self + sum, self / n, sum / n, (self + sum) / n);
}

static int compare(const void* left, const void* right)
{
    int a = *(const int*)left;
    int b = *(const int*)right;
    return (a > b) - (a < b);
}

// Twice the median, so even the half-fault boundary stays exact.
static int median2(const int* counts)
{
    int sorted[BUSTER_REPEATS];
    memcpy(sorted, counts, sizeof(sorted));
    qsort(sorted, BUSTER_REPEATS, sizeof(int), compare);
    return sorted[13] + sorted[14];
}

static bool increased(const int* medians)
{
    bool higher = false;
    for (int i = 0; i < BUSTER_CANDIDATE; i += 1)
    {
        higher |= medians[BUSTER_CANDIDATE] > medians[i];
    }
    return higher;
}

// Keep the absolute win AND compare with both original private programs
// again. The old shared relink is a reference, never a veto.
static bool rejected(const int* medians, bool guard)
{
    int candidate = medians[BUSTER_CANDIDATE];
    bool lost = candidate > 2 * 138 || candidate >= medians[0] || candidate >= medians[2];
    return increased(medians) || (guard && lost);
}

static void test_boundary(void)
{
    int counts[BUSTER_REPEATS];
    for (int i = 0; i < BUSTER_REPEATS; i += 1)
    {
        counts[i] = 100 + i % 2;
    }
    int half = median2(counts);
    counts[1] = 100;
    int tie = median2(counts);
    check(half == 201 && tie == 200, "middle observations");
    int medians[BUSTER_ARMS];
    for (int i = 0; i < BUSTER_ARMS; i += 1)
    {
        medians[i] = half;
    }
    check(!increased(medians), "tie");
    for (int i = 0; i < BUSTER_ARMS; i += 1)
    {
        medians[i] = tie;
        check(increased(medians) == (i < BUSTER_CANDIDATE), "independent half-fault veto");
        medians[i] = half;
    }
}

static bool summarize(const Record* r, int block, const Group* group, int row)
{
    const int (*data)[BUSTER_REPEATS] = r->samples[row];
    int m[BUSTER_ARMS];
    int id = group->inputs[row];
    char source[16] = "int.c";
    if (id)
    {
        snprintf(source, sizeof(source), "%05d.c", id);
    }
    printf("%d\t%d\t%d\t%s", block, group->level, group->pad, source);
    for (int a = 0; a < r->arms; a += 1)
    {
        m[a] = median2(data[a]);
        printf("\t%.1f", m[a] / 2.);
    }
    for (int a = 0; a < BUSTER_CANDIDATE; a += 1)
    {
        printf("\t%.1f", (m[BUSTER_CANDIDATE] - m[a]) / 2.);
    }
    for (int a = 0; a < BUSTER_CANDIDATE; a += 1)
    {
        int lower = 0;
        int higher = 0;
        for (int k = 0; k < BUSTER_REPEATS; k += 1)
        {
            lower += data[BUSTER_CANDIDATE][k] < data[a][k];
            higher += data[BUSTER_CANDIDATE][k] > data[a][k];
        }
        printf("\t%d/%d/%d", lower, BUSTER_REPEATS - lower - higher, higher);
    }
    bool miss = rejected(m, block == 0 && id == 129);
    puts(miss ? "\tSTOP" : "\tPASS");
    return miss;
}

static int evaluate(int block, const Group* group)
{
    Record r = { 0 };
    r.arms = arm_count(block);
    char path[BUSTER_PATH];
    log_name(path, block, group);
    r.file = fopen(path, "r");
    check(r.file != NULL, path);
    copies(&r, block, group);
    for (int k = 0; k < BUSTER_REPEATS; k += 1)
    {
        for (int pos = 0; pos < r.arms; pos += 1)
        {
            launch(&r, group->level, group, k, pos);
        }
    }
    read_line(&r);
    match(&r, "# end %d\n", r.arms * BUSTER_REPEATS * group->count);
    check(fgetc(r.file) == EOF && !ferror(r.file) && !fclose(r.file), "trailing data");
    int failures = 0;
    for (int i = 0; i < group->count; i += 1)
    {
        failures += summarize(&r, block, group, i);
    }
    return failures;
}

int main(int argc, char** argv)
{
    test_boundary();
    check(argc == 2, "usage: decide BLOCK");
    int block = block_id(argv[1]);
    Group batch[BUSTER_GROUPS] = { 0 };
    int count = groups(block, batch);
    int misses = 0;
    printf("block\tlevel\tpad\tinput\tt4p\tt4s\tt5p\tt5s\tt6p\tt7s%s", block ? "" : "\tt6s");
    puts("\td_t4p\td_t4s\td_t5p\td_t5s\td_t6p"
         "\tL_E_H_t4p\tL_E_H_t4s\tL_E_H_t5p\tL_E_H_t5s\tL_E_H_t6p\tverdict");
    for (int i = 0; i < count; i += 1)
    {
        misses += evaluate(block, &batch[i]);
    }
    check(!fflush(stdout), "flush results");
    return misses > 0;
}
