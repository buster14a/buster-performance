// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Adapted from Fable's par/parrun.c: supports an explicit comma-separated CPU list
// so online physical/SMT cores (e.g. 0,1,3,4,5,6,7 vs 0,1,3,4,5,6,7,8,9,11,12,13,14,15)
// can be tested without modifying host sysfs when a single sibling (cpu10) is offline.
// Usage: parrun_list REPS CPULIST CMDFILE...
#define _GNU_SOURCE
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static char** read_args(const char* path, char** dir_out)
{
    FILE* const f = fopen(path, "r");
    char** argv = NULL;
    size_t n = 0u;
    size_t cap = 0u;
    char* line = NULL;
    size_t lcap = 0u;
    *dir_out = NULL;
    if (f != NULL)
    {
        ssize_t r;
        while ((r = getline(&line, &lcap, f)) > 0)
        {
            if (line[r - 1] == '\n') line[r - 1] = '\0';
            if (strncmp(line, "@dir=", 5u) == 0) { *dir_out = strdup(line + 5); continue; }
            if (n + 2u > cap) { cap = cap != 0u ? cap * 2u : 256u; argv = realloc(argv, cap * sizeof(char*)); }
            argv[n++] = strdup(line);
        }
        if (argv != NULL) argv[n] = NULL;
        fclose(f);
    }
    free(line);
    return argv;
}

static int parse_cpus(const char* spec, int* out, int max_n)
{
    int count = 0;
    const char* p = spec;
    while (*p != '\0' && count < max_n)
    {
        char* end = NULL;
        long v = strtol(p, &end, 10);
        if (end == p) break;
        out[count++] = (int)v;
        if (*end == ',') p = end + 1;
        else break;
    }
    return count;
}

static int cmp_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 4)
    {
        const int reps = atoi(argv[1]);
        const char* const thp_env = getenv("PARRUN_THP");
        const int thp_off = thp_env != NULL && strcmp(thp_env, "off") == 0;
        const int n = argc - 3;
        int* const cpus = calloc((size_t)n, sizeof(int));
        const int ncpus = parse_cpus(argv[2], cpus, n);
        if (ncpus != n)
        {
            fprintf(stderr, "parrun_list: expected %d cpus in '%s', got %d\n", n, argv[2], ncpus);
            free(cpus);
            return 2;
        }
        char*** const cmds = calloc((size_t)n, sizeof(char**));
        char** const dirs = calloc((size_t)n, sizeof(char*));
        for (int i = 0; i < n; i += 1) cmds[i] = read_args(argv[3 + i], &dirs[i]);
        uint64_t* const samples = calloc((size_t)reps, sizeof(uint64_t));
        double user_s = 0.0;
        double sys_s = 0.0;
        long rss_sum_kb = 0;
        long rss_max_kb = 0;
        long minflt_sum = 0;
        for (int r = -1; r < reps; r += 1)
        {
            struct timespec t0;
            struct timespec t1;
            struct rusage ru0;
            struct rusage ru1;
            getrusage(RUSAGE_CHILDREN, &ru0);
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (int i = 0; i < n; i += 1)
            {
                const pid_t pid = fork();
                if (pid == 0)
                {
                    cpu_set_t set;
                    CPU_ZERO(&set);
                    CPU_SET(cpus[i], &set);
                    if (sched_setaffinity(0, sizeof(set), &set) != 0) _exit(125);
                    if (thp_off && prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0) != 0) _exit(124);
                    if (dirs[i] != NULL && chdir(dirs[i]) != 0) _exit(126);
                    execv(cmds[i][0], cmds[i]);
                    _exit(127);
                }
            }
            int bad = 0;
            for (int i = 0; i < n; i += 1)
            {
                int st = 0;
                struct rusage cru;
                (void)wait4(-1, &st, 0, &cru);
                if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) bad += 1;
                if (r == 0)
                {
                    rss_sum_kb += cru.ru_maxrss;
                    if (cru.ru_maxrss > rss_max_kb) rss_max_kb = cru.ru_maxrss;
                }
                if (r >= 0) minflt_sum += cru.ru_minflt;
            }
            clock_gettime(CLOCK_MONOTONIC, &t1);
            getrusage(RUSAGE_CHILDREN, &ru1);
            if (bad != 0) { fprintf(stderr, "%d children failed\n", bad); return 1; }
            if (r >= 0)
            {
                samples[r] = (uint64_t)(t1.tv_sec - t0.tv_sec) * 1000000000u + (uint64_t)t1.tv_nsec - (uint64_t)t0.tv_nsec;
                user_s += (double)(ru1.ru_utime.tv_sec - ru0.ru_utime.tv_sec) + (double)(ru1.ru_utime.tv_usec - ru0.ru_utime.tv_usec) / 1e6;
                sys_s += (double)(ru1.ru_stime.tv_sec - ru0.ru_stime.tv_sec) + (double)(ru1.ru_stime.tv_usec - ru0.ru_stime.tv_usec) / 1e6;
            }
        }
        qsort(samples, (size_t)reps, sizeof(uint64_t), cmp_u64);
        printf("children %d | wall median %.3f ms (q1 %.3f q3 %.3f min %.3f max %.3f) | cpu time a rep %.2f ms (u %.2f s %.2f) | peak RSS sum %.1f MB, largest %.1f MB | minflt a rep %.1f\n",
               n,
               (double)samples[reps / 2] / 1e6,
               (double)samples[reps / 4] / 1e6,
               (double)samples[(3 * reps) / 4] / 1e6,
               (double)samples[0] / 1e6,
               (double)samples[reps - 1] / 1e6,
               (user_s + sys_s) * 1e3 / reps,
               user_s * 1e3 / reps,
               sys_s * 1e3 / reps,
               (double)rss_sum_kb / 1024.0,
               (double)rss_max_kb / 1024.0,
               (double)minflt_sum / reps);
        result = 0;
    }
    return result;
}
