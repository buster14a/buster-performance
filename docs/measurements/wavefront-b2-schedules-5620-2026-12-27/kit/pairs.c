// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Buster #5620, one kernel at one placement with two pairs of executable copies.
// Use only inside the 9700X lock with the process pinned to CPU 2. See RUN.md.
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    EVENT_COUNT = 4,
    ROLE_COUNT = 4
};

typedef struct Group Group;
struct Group
{
    const char* key;
    const char* event[EVENT_COUNT];
};

static const Group groups[] = {
    { "core", { "cycles:u", "instructions:u", "branches:u", "branch-misses:u" } },
    { "front", { "cycles:u", "r10000188e:u", "r20000048f:u", "r20000038f:u" } },
    { "data", { "cycles:u", "rff43:u", "rf864:u", "r864:u" } },
};

typedef struct Trial Trial;
struct Trial
{
    const Group* group;
    const char* kernel;
    const char* dump;
    const char* pad;
    unsigned round;
    unsigned slot;
    unsigned role;
    unsigned copy;
};

static int measure(const Trial* t, int iterations, double* value)
{
    const char* const arm = (t->role & 1u) == 0u ? "base" : "test";
    const char* const* const e = t->group->event;
    char cmd[768];
    const int size = snprintf(cmd, sizeof(cmd),
        "LC_ALL=C perf stat --no-big-num --log-fd 1 -x '|' -e '{%s,%s,%s,%s}' -- "
        "./%s-%s-%u --dump %s.wfir --kernel %s --iters %d --quiet",
        e[0], e[1], e[2], e[3], arm, t->pad, t->copy, t->dump, t->kernel, iterations);
    FILE* const file = size > 0 && (size_t)size < sizeof(cmd) ? popen(cmd, "r") : NULL;
    int ok = file != NULL;
    unsigned mask = 0u;
    char line[2048];
    fprintf(stderr, "RUN %u %u %u %s\n", t->round, t->slot, t->role, cmd);
    while (file != NULL && fgets(line, sizeof(line), file) != NULL)
    {
        fputs(line, stderr);
        if (strchr(line, '|') != NULL)
        {
            unsigned long long raw = 0u;
            unsigned long long runtime = 0u;
            char name[96];
            double pct = 0.0;
            const int parsed = sscanf(line, "%llu||%95[^|]|%llu|%lf", &raw, name, &runtime, &pct);
            unsigned i = 0u;
            while (parsed == 4 && i < EVENT_COUNT && strcmp(name, e[i]) != 0)
            {
                i += 1u;
            }
            if (parsed != 4 || i == EVENT_COUNT || (mask & (1u << i)) != 0u ||
                runtime == 0u || !isfinite(pct) || pct < 99.5 || pct > 100.0)
            {
                ok = 0;
            }
            else
            {
                mask |= 1u << i;
                value[i] = (double)raw;
            }
        }
    }
    if (file != NULL)
    {
        const int failed = ferror(file);
        ok = pclose(file) == 0 && !failed && ok;
    }
    return ok && mask == (1u << EVENT_COUNT) - 1u && value[0] > 0.0 && !ferror(stderr);
}

static int pair(const Trial* t, int lo, int hi, int reverse)
{
    double low[EVENT_COUNT] = { 0 };
    double high[EVENT_COUNT] = { 0 };
    int ok = measure(t, reverse ? hi : lo, reverse ? high : low) &&
             measure(t, reverse ? lo : hi, reverse ? low : high);
    if (ok)
    {
        for (unsigned j = 0u; j < EVENT_COUNT; j += 1u)
        {
            const double per = (high[j] - low[j]) / (double)(hi - lo);
            printf("%s\t%s\t%s\t%s\t%u\t%u\t%u\t%u\t%d\t%s\t%d\t%d\t%.0f\t%.0f\t%.9f\n",
                   t->kernel, t->group->key, t->dump, t->pad, t->round, t->slot, t->role, t->copy,
                   reverse, t->group->event[j], lo, hi, low[j], high[j], per);
        }
        ok = fflush(stdout) == 0 && !ferror(stdout);
    }
    return ok;
}

int main(int argc, char** argv)
{
    static const char* const dumps[] = { "raddbg", "sqlite3", "lvm" };
    static const char* const kernels[] = { "live", "match", "all" };
    static const int lo[] = { 5, 10, 100 };
    static const int hi[][3] = { { 45, 70, 1300 }, { 23, 38, 640 }, { 14, 24, 380 } };
    static const unsigned order[ROLE_COUNT][ROLE_COUNT] = {
        { 0, 1, 3, 2 },
        { 1, 2, 0, 3 },
        { 2, 3, 1, 0 },
        { 3, 0, 2, 1 },
    };
    Trial t = { 0 };
    size_t kernel = 0u;
    int ok = argc == 5;
    if (ok)
    {
        while (kernel < 3u && strcmp(argv[1], kernels[kernel]) != 0)
        {
            kernel += 1u;
        }
        for (size_t g = 0u; g < sizeof(groups) / sizeof(groups[0]); g += 1u)
        {
            if (strcmp(argv[2], groups[g].key) == 0)
            {
                t.group = &groups[g];
            }
        }
        t.kernel = argv[1];
        t.pad = argv[3];
        ok = kernel < 3u && t.group != NULL &&
             (strcmp(t.pad, "0") == 0 || strcmp(t.pad, "512") == 0 || strcmp(t.pad, "1024") == 0) &&
             (strcmp(argv[4], "0") == 0 || strcmp(argv[4], "1") == 0);
    }
    if (!ok)
    {
        fprintf(stderr, "usage: pairs live|match|all core|front|data 0|512|1024 0|1\n");
    }
    else
    {
        const unsigned block = (unsigned)(argv[4][0] - '0');
        printf("kernel\tgroup\tcorpus\tpad\tround\tslot\trole\tcopy\treverse\tevent\tlo\thi\tlow\thigh\tper_iter\n");
        for (unsigned r = 0u; ok && r < 4u; r += 1u)
        {
            t.round = r + 4u * block;
            for (unsigned i = 0u; ok && i < 3u; i += 1u)
            {
                const unsigned d = (i + t.round) % 3u;
                t.dump = dumps[d];
                for (unsigned j = 0u; ok && j < ROLE_COUNT; j += 1u)
                {
                    t.slot = j;
                    t.role = order[(r + d) % ROLE_COUNT][j];
                    t.copy = 2u * block + (t.role >> 1);
                    ok = pair(&t, lo[d], hi[kernel][d], (int)((t.round + d + block) & 1u));
                }
            }
        }
    }
    if (!ok)
    {
        fprintf(stderr, "Invalid or incomplete comparison. Discard this block.\n");
    }
    return ok ? 0 : 1;
}
