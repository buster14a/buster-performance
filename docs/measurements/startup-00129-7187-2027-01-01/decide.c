// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read a whole block without executing either compiler. Return 0 for no
// increase, 1 for a measured rejection, and 2 for incomplete or invalid data.
#include "screen.h"
#include <limits.h>
#include <stdarg.h>

typedef struct Record Record;
struct Record
{
    FILE* file;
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
    match(r, "# block %d O%d pad %d list %s %d %s %s\n", block, level_for(block), group->pad, group->list, group->count, r->list_hash, r->dir);
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        char key[BUSTER_PATH];
        image_name(key, a, group->pad);
        digest(image_digest_file(a), key, r->image[a]);
        for (int c = 0; c < BUSTER_COPIES; c += 1)
        {
            int k = a * BUSTER_COPIES + c;
            read_line(r);
            unsigned long long ino = 0;
            check(sscanf(r->line, "# copy %*s %*s %20llu", &ino) == 1 && ino > 0 && ino < LLONG_MAX, "inode");
            match(r, "# copy %s %d %llu %s\n", names[a], c, ino, r->image[a]);
            for (int i = 0; i < k; i += 1)
            {
                check(r->inode[i] != ino, "reused inode");
            }
            r->inode[k] = ino;
        }
    }
    for (int i = 0; i < BUSTER_ARMS; i += 1)
    {
        for (int j = 0; j < i; j += 1)
        {
            check(strcmp(r->image[i], r->image[j]), "duplicate image");
        }
    }
}

static void launch(Record* r, int level, const Group* group, int sample, int pos)
{
    // Reconstruct the four orders independently of the capture loop.
    static const char* const order[] = { "01324", "12034", "23104", "30214" };
    int cycle = sample / 4;
    int rotation = sample % 4;
    int copy = (cycle + rotation) % 4;
    int a = order[rotation][pos] - '0';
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
    if (group->first == 0)
    {
        bytes -= (int)(sizeof("/wavefront-inputs/c-testsuite/tests/single-exec/00001.c") - sizeof("/int.c"));
    }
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

static bool increased(int candidate, int matched, int frozen)
{
    return candidate > matched || candidate > frozen;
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
    check(half == 201 && tie == 200 && increased(half, tie, half) && increased(half, half, tie) &&
          !increased(tie, tie, tie) && !increased(tie, half, half), "median veto boundary");
}

static bool summarize(const Record* r, int block, const Group* group, int row)
{
    const int (*data)[BUSTER_REPEATS] = r->samples[row];
    int m[BUSTER_ARMS];
    for (int a = 0; a < BUSTER_ARMS; a += 1)
    {
        m[a] = median2(data[a]);
    }
    int control = 2;
    int better = 0;
    int worse = 0;
    int original = 0;
    for (int k = 0; k < BUSTER_REPEATS; k += 1)
    {
        better += data[3][k] < data[control][k];
        worse += data[3][k] > data[control][k];
        original += data[1][k] > data[0][k];
    }
    int input = group->first + row;
    if (group->count == 2 && row == 1)
    {
        input = group->last;
    }
    char source[16] = "int.c";
    if (input)
    {
        snprintf(source, sizeof(source), "%05d.c", input);
    }
    bool miss = increased(m[3], m[control], m[0]) || increased(m[3], m[4], m[1]);
    printf("%d\t%d\t%d\t%s\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f\t%s\t%.1f\t%.1f\t%.1f\t%.1f\t%d\t%d\t%d\t%d\t%s\n",
           block, level_for(block), group->pad, source, m[0] / 2., m[1] / 2., m[2] / 2., m[4] / 2., m[3] / 2., names[control],
           (m[3] - m[control]) / 2., (m[3] - m[0]) / 2., (m[3] - m[1]) / 2., (m[3] - m[4]) / 2.,
           better, BUSTER_REPEATS - better - worse, worse, original, miss ? "STOP" : "PASS");
    return miss;
}

static int evaluate(int block, const Group* group)
{
    Record r = { 0 };
    char path[BUSTER_PATH];
    log_name(path, block, group);
    r.file = fopen(path, "r");
    check(r.file != NULL, path);
    copies(&r, block, group);
    for (int k = 0; k < BUSTER_REPEATS; k += 1)
    {
        for (int pos = 0; pos < BUSTER_ARMS; pos += 1)
        {
            launch(&r, level_for(block), group, k, pos);
        }
    }
    read_line(&r);
    match(&r, "# end %d\n", BUSTER_ARMS * BUSTER_REPEATS * group->count);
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
    Group batch[3];
    int count = groups(block, batch);
    int misses = 0;
    puts("block\tlevel\tpad\tinput\tt4p\tt4s\tt5p\tt5s\tt6s\tmatched\tdelta_matched\tdelta_t4p\tdelta_t4s\tdelta_t5s\tlower\tequal\thigher\tt4s_higher_than_t4p\tverdict");
    for (int i = 0; i < count; i += 1)
    {
        misses += evaluate(block, &batch[i]);
    }
    check(!fflush(stdout), "flush results");
    return misses > 0;
}
