// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check child counts against RUSAGE_CHILDREN and match command shapes in
// each layout pair. This is a fault screen. It does not measure wall time.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Observation Observation;
struct Observation
{
    int sum;
    int stack;
};

static void check(int ok, const char* path)
{
    if (!ok)
    {
        fprintf(stderr, "bad diagnostic stream: %s\n", path);
        exit(2);
    }
}

static void digest(const char* path, char text[65])
{
    FILE* const file = fopen(path, "r");
    check(file && fscanf(file, "%64[0-9a-f]", text) == 1 && strlen(text) == 64 && fclose(file) == 0, path);
}

static Observation block(FILE* file, const char* name, int level, int pad, char layout, char side, int count, const char* hash)
{
    char line[1024];
    char expected[1024];
    const char* const job = count == 32 ? "tiny" : "ctest220";
    snprintf(expected, sizeof(expected), "# %d %s %d %c%c\n", level, job, pad, layout, side);
    check(fgets(line, sizeof(line), file) && !strcmp(line, expected), expected);
    Observation obs = { 0 };
    for (int i = 1; i <= count; i += 1)
    {
        int unit;
        int minor;
        int major;
        int size;
        check(fgets(line, sizeof(line), file) != NULL, name);
        check(sscanf(line, "%d%d%d%d", &unit, &minor, &major, &size) == 4, name);
        check(unit == i && minor > 0 && minor < 10000 && !major && size > 0 && (count != 32 || size == 1024), name);
        obs.sum += minor;
    }
    snprintf(expected, sizeof(expected), "VERIFY_START bin=<STAGE>/%s/bins/%c%c/p%d/buster-cc ino=", name, layout, side, pad);
    check(fgets(line, sizeof(line), file) && !strncmp(line, expected, strlen(expected)), name);
    const char* const flags = level ? " prefix=E2 argc=8 stack_ptrs=12 " : " prefix=00 argc=7 stack_ptrs=12 ";
    const char* const stack = strstr(line, flags);
    check(stack && sscanf(stack + strlen(flags), "stack_bytes=%d", &obs.stack) == 1 && obs.stack > 0, name);
    snprintf(expected, sizeof(expected), " expected_procs=%d list_sha256=%s\n", count, hash);
    check(strstr(line, expected) != NULL, name);
    snprintf(expected, sizeof(expected), "VERIFY_DONE spawned_processes=%d list_sha256=%s\n", count, hash);
    check(fgets(line, sizeof(line), file) && !strcmp(line, expected), name);
    snprintf(expected, sizeof(expected), " child_minflt=%d child_majflt=0 ", obs.sum);
    check(fgets(line, sizeof(line), file) && strstr(line, expected), name);
    return obs;
}

static void screen(const char* name, const char* layouts, int level)
{
    char path[128];
    char hashes[2][65];
    digest("small/list.sha256", hashes[0]);
    snprintf(path, sizeof(path), "screen/%s/int-list.sha256", name);
    digest(path, hashes[1]);
    snprintf(path, sizeof(path), "screen/%s/O%d.tsv", name, level);
    FILE* const file = fopen(path, "r");
    check(file != NULL, path);
    for (int p = 0; p < 8; p += 1)
    {
        for (const char* l = layouts; *l; l += 1)
        {
            Observation results[2][2];
            for (int a = 0; a < 2; a += 1)
            {
                for (int j = 0; j < 2; j += 1)
                {
                    results[a][j] = block(file, name, level, p * 528, *l, a ? 's' : 'p', j ? 32 : 220, hashes[j]);
                }
            }
            for (int j = 0; j < 2; j += 1)
            {
                const int before = results[0][j].sum;
                const int after = results[1][j].sum;
                const int count = j ? 32 : 220;
                check(results[0][j].stack == results[1][j].stack, name);
                printf("%s\t%c\t%d\t%s\t%d\t%d\t%d\t%d\t%.9f\n", name, *l, level, j ? "tiny" : "ctest220",
                       p * 528, count, before, after, (double)(after - before) / count);
            }
        }
    }
    check(fgetc(file) == EOF && !ferror(file) && fclose(file) == 0, path);
}

int main(void)
{
    puts("series\tlayout\tlevel\tworkload\tpad\tfiles\tprivate_faults\tshared_faults\tdelta_per_file");
    for (int level = 0; level <= 2; level += 2)
    {
        screen("pools", "gabcdef", level);
        screen("tables", "ghijklmnopqrs", level);
        screen("joint", "tuvwxyz", level);
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? 0 : 2;
}
