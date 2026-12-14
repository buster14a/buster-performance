// PMU nesting probe for buster14a/buster#1432: a parent opens OUTER inherited hardware counters on a child (as
// profile_time_one does: disabled, enable_on_exec, inherit, user only, total time enabled and running); the child execs
// itself, opens INNER counters on itself (as c_lexer_benchmark.c's open_counter does) and spins in user code for MS
// milliseconds. The parent then reports, per outer counter, whether it ran the whole time it was enabled.
//
//   pmu_nest OUTER INNER MS
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

static int open_outer(pid_t child, uint64_t config)
{
    struct perf_event_attr a;
    memset(&a, 0, sizeof(a));
    a.size = sizeof(a);
    a.type = PERF_TYPE_HARDWARE;
    a.config = config;
    a.disabled = 1;
    a.enable_on_exec = 1;
    a.inherit = 1;
    a.exclude_kernel = 1;
    a.exclude_hv = 1;
    a.read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
    return (int)syscall(SYS_perf_event_open, &a, child, -1, -1, PERF_FLAG_FD_CLOEXEC);
}

static int open_inner(uint64_t config)
{
    struct perf_event_attr a;
    memset(&a, 0, sizeof(a));
    a.size = sizeof(a);
    a.type = PERF_TYPE_HARDWARE;
    a.config = config;
    a.exclude_kernel = 1;
    a.exclude_hv = 1;
    return (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, PERF_FLAG_FD_CLOEXEC);
}

static int inner(int count, int ms)
{
    int fds[8];
    int opened = 0;
    for (int i = 0; i < count && i < 8; i += 1)
    {
        fds[i] = open_inner((i & 1) == 0 ? PERF_COUNT_HW_CPU_CYCLES : PERF_COUNT_HW_INSTRUCTIONS);
        opened += fds[i] >= 0;
    }
    const uint64_t end = now_ns() + (uint64_t)ms * 1000000ull;
    volatile uint64_t sink = 0;
    while (now_ns() < end)
    {
        for (int i = 0; i < 1000; i += 1)
        {
            sink += (uint64_t)i * 2654435761u;
        }
    }
    printf("inner: opened %d of %d self counters (sink %llu)\n", opened, count, (unsigned long long)(sink & 1));
    return 0;
}

int main(int argc, char** argv)
{
    int result = 2;
    if (argc == 4 && strcmp(argv[1], "inner") == 0)
    {
        result = inner(atoi(argv[2]), atoi(argv[3]));
    }
    else if (argc == 4)
    {
        const int outer = atoi(argv[1]);
        int release[2];
        if (outer >= 0 && outer <= 8 && pipe(release) == 0)
        {
            fflush(stdout);
            const pid_t child = fork();
            if (child == 0)
            {
                char byte;
                close(release[1]);
                if (read(release[0], &byte, 1) == 1)
                {
                    char* inner_argv[] = { "/proc/self/exe", "inner", argv[2], argv[3], NULL };
                    execv("/proc/self/exe", inner_argv);
                }
                _exit(127);
            }
            close(release[0]);
            int fds[8];
            for (int i = 0; i < outer; i += 1)
            {
                fds[i] = open_outer(child, (i & 1) == 0 ? PERF_COUNT_HW_CPU_CYCLES : PERF_COUNT_HW_INSTRUCTIONS);
            }
            if (write(release[1], "x", 1) != 1)
            {
                kill(child, 9);
            }
            close(release[1]);
            int status = 0;
            waitpid(child, &status, 0);
            int counted = 1;
            for (int i = 0; i < outer; i += 1)
            {
                uint64_t v[3] = { 0, 0, 0 };
                const int ok = fds[i] >= 0 && read(fds[i], v, sizeof(v)) == (ssize_t)sizeof(v);
                const int whole = ok && v[1] == v[2];
                counted = counted && whole;
                printf("outer %d (%s): open=%d value=%llu enabled=%llu running=%llu %s\n", i, (i & 1) == 0 ? "cycles" : "instructions", fds[i] >= 0,
                       (unsigned long long)v[0], (unsigned long long)v[1], (unsigned long long)v[2], whole ? "whole" : "MULTIPLEXED");
            }
            printf("outer=%d inner=%s ms=%s: child status %d, %s\n", outer, argv[2], argv[3], WIFEXITED(status) ? WEXITSTATUS(status) : -1,
                   counted ? "counted" : "NOT counted");
            result = counted ? 0 : 1;
        }
    }
    else
    {
        fprintf(stderr, "usage: pmu_nest OUTER INNER MS\n");
    }
    return result;
}
