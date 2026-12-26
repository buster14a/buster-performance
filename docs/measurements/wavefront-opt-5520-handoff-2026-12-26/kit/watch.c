// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read each user event on the invoked program. Count from exec and include any descendants.
#define _GNU_SOURCE
#include <linux/perf_event.h>
#include <sched.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void check(bool valid, const char* text)
{
    if (!valid)
    {
        perror(text);
        exit(1);
    }
}

static long now(void)
{
    struct timespec t;
    check(clock_gettime(CLOCK_MONOTONIC_RAW, &t) == 0, "clock");
    return t.tv_sec * 1000000000L + t.tv_nsec;
}

int main(int argc, char** argv)
{
    static const unsigned counters[] = {
        PERF_COUNT_HW_CPU_CYCLES,
        PERF_COUNT_HW_INSTRUCTIONS,
        PERF_COUNT_HW_BRANCH_INSTRUCTIONS,
        PERF_COUNT_HW_BRANCH_MISSES,
    };
    cpu_set_t set;
    check(sched_getaffinity(0, sizeof(set), &set) == 0 && CPU_COUNT(&set) == 1 && CPU_ISSET(2, &set), "affinity");
    check(argc >= 3, "usage: watch RESULT BINARY [ARG...]");
    int sync[2];
    check(pipe(sync) == 0, "pipe");
    const pid_t pid = fork();
    check(pid != -1, "fork");
    if (pid == 0)
    {
        close(sync[1]);
        char byte;
        check(read(sync[0], &byte, 1) == 1, "go");
        close(sync[0]);
        execv(argv[2], argv + 2);
        check(false, "execv");
    }
    close(sync[0]);
    enum { N = sizeof(counters) / sizeof(*counters) };
    int events[N];
    for (unsigned i = 0; i < N; ++i)
    {
        struct perf_event_attr attr = {
            .type = PERF_TYPE_HARDWARE,
            .size = sizeof(attr),
            .config = counters[i],
            .read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING,
            .disabled = 1,
            .inherit = 1,
            .exclude_kernel = 1,
            .exclude_hv = 1,
            .enable_on_exec = 1,
        };
        events[i] = (int)syscall(SYS_perf_event_open, &attr, pid, -1, -1, PERF_FLAG_FD_CLOEXEC);
        check(events[i] >= 0, "perf_event_open");
    }
    struct rusage usage;
    int status;
    const long start = now();
    check(write(sync[1], "x", 1) == 1, "write");
    check(wait4(pid, &status, 0, &usage) == pid, "wait4");
    const long elapsed = now() - start;
    check(WIFEXITED(status) && WEXITSTATUS(status) == 0, "exit status");
    FILE* const file = fopen(argv[1], "w");
    check(file != NULL, "fopen");
    fprintf(file, "%ld\t%ld\t%ld\t%ld\t%ld", elapsed, usage.ru_utime.tv_sec * 1000000L + usage.ru_utime.tv_usec,
            usage.ru_stime.tv_sec * 1000000L + usage.ru_stime.tv_usec, usage.ru_nvcsw, usage.ru_nivcsw);
    for (unsigned i = 0; i < N; ++i)
    {
        unsigned long event[3];
        check(read(events[i], event, sizeof(event)) == sizeof(event), "read");
        check(event[0] && event[1] && event[2] * 1000 >= event[1] * 995, "event coverage");
        fprintf(file, "\t%lu\t%lu\t%lu", event[0], event[1], event[2]);
    }
    fputs("\n", file);
    check(fclose(file) == 0, "fclose");
    return 0;
}
