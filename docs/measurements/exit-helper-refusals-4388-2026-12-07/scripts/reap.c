// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// buster#4388: runs a command RUNS times as a child subreaper, so that the exit helper a buster process leaves behind
// (lane.c's lane_exit_helper_start, a CLONE_VM process that outlives its caller) is reparented here and can be timed.
//
//   reap [--wait | --next] RUNS -- COMMAND ARGUMENTS...
//
// --wait (default): after each run, waits for the run's orphans before the next run starts, and prints for each run
// the caller's wall, user and system time; when the last orphan ended after the caller; the orphans' user and system
// time, the CPU each last ran on and the CPUs it may run on (read from its zombie's /proc entry before it is reaped);
// and /proc/vmstat's compaction and collapse counters' deltas over the run and its orphans.
// --next: starts the next run as soon as the caller has ended, as time-runs does, and reaps orphans as they end; prints
// each run's caller times and, at the end, the orphans' summed times.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define VM_COUNT 9
static const char* const vm_names[VM_COUNT] = {
    "compact_stall",       "compact_fail",          "compact_success", "pgmigrate_success", "thp_collapse_alloc",
    "thp_collapse_alloc_failed", "thp_file_alloc", "thp_fault_alloc", "thp_fault_fallback",
};

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
}

static uint64_t micros(struct timeval t)
{
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_usec;
}

static size_t read_file(const char* path, char* buffer, size_t size)
{
    size_t length = 0;
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd >= 0)
    {
        ssize_t got = 1;
        while (got > 0 && length + 1 < size)
        {
            got = read(fd, buffer + length, size - 1 - length);
            length += got > 0 ? (size_t)got : 0;
        }
        close(fd);
    }
    buffer[length] = 0;
    return length;
}

static void vm_read(uint64_t* values)
{
    static char text[16384];
    read_file("/proc/vmstat", text, sizeof(text));
    for (int i = 0; i < VM_COUNT; i += 1)
    {
        values[i] = 0;
        const size_t name_length = strlen(vm_names[i]);
        for (const char* line = text; line != 0 && *line != 0;)
        {
            if (strncmp(line, vm_names[i], name_length) == 0 && line[name_length] == ' ')
            {
                values[i] = strtoull(line + name_length + 1, 0, 10);
            }
            const char* end = strchr(line, '\n');
            line = end != 0 ? end + 1 : 0;
        }
    }
}

// A zombie's last CPU (/proc/PID/stat's field 39) and the CPUs it may run on (/proc/PID/status's Cpus_allowed_list).
static void zombie_cpus(pid_t pid, int* cpu, char* allowed, size_t allowed_size)
{
    char path[64];
    char text[4096];
    *cpu = -1;
    snprintf(allowed, allowed_size, "?");
    snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);
    if (read_file(path, text, sizeof(text)) > 0)
    {
        const char* at = strrchr(text, ')');
        int field = 2;
        while (at != 0 && field < 39)
        {
            at = strchr(at + 1, ' ');
            field += 1;
        }
        *cpu = at != 0 ? atoi(at + 1) : -1;
    }
    snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
    if (read_file(path, text, sizeof(text)) > 0)
    {
        const char* line = strstr(text, "Cpus_allowed_list:");
        if (line != 0)
        {
            line += strlen("Cpus_allowed_list:");
            while (*line == ' ' || *line == '\t')
            {
                line += 1;
            }
            const char* end = strchr(line, '\n');
            const size_t length = end != 0 ? (size_t)(end - line) : strlen(line);
            snprintf(allowed, allowed_size, "%.*s", (int)length, line);
        }
    }
}

int main(int argc, char** argv)
{
    int at = 1;
    int wait_mode = 1;
    if (at < argc && strcmp(argv[at], "--wait") == 0)
    {
        at += 1;
    }
    else if (at < argc && strcmp(argv[at], "--next") == 0)
    {
        wait_mode = 0;
        at += 1;
    }
    const long runs = at < argc ? strtol(argv[at], 0, 10) : 0;
    at += 1;
    if (runs <= 0 || at >= argc || strcmp(argv[at], "--") != 0 || at + 1 >= argc)
    {
        fprintf(stderr, "usage: reap [--wait | --next] RUNS -- COMMAND ARGUMENTS...\n");
        return 2;
    }
    char** command = &argv[at + 1];
    if (prctl(PR_SET_CHILD_SUBREAPER, 1) != 0)
    {
        perror("prctl");
        return 1;
    }
    int failures = 0;
    uint64_t orphans = 0;
    uint64_t orphan_user = 0;
    uint64_t orphan_system = 0;
    for (long run = 1; run <= runs; run += 1)
    {
        uint64_t before[VM_COUNT];
        uint64_t after[VM_COUNT];
        if (wait_mode)
        {
            vm_read(before);
        }
        const uint64_t start = now_ns();
        const pid_t child = fork();
        if (child == 0)
        {
            execvp(command[0], command);
            _exit(127);
        }
        int status = 0;
        struct rusage usage;
        memset(&usage, 0, sizeof(usage));
        while (wait4(child, &status, 0, &usage) < 0 && errno == EINTR)
        {
        }
        const uint64_t end = now_ns();
        failures += !(WIFEXITED(status) && WEXITSTATUS(status) == 0);
        printf("run %ld: status %d, wall %.3f ms, user %.3f ms, system %.3f ms", run, WIFEXITED(status) ? WEXITSTATUS(status) : -1,
               (double)(end - start) / 1e6, (double)micros(usage.ru_utime) / 1e3, (double)micros(usage.ru_stime) / 1e3);
        if (wait_mode)
        {
            // Every orphan of this run, each timed as it ends.
            siginfo_t info;
            int count = 0;
            while (true)
            {
                memset(&info, 0, sizeof(info));
                if (waitid(P_ALL, 0, &info, WEXITED | WNOWAIT) != 0)
                {
                    break;
                }
                const uint64_t ended = now_ns();
                int cpu = -1;
                char allowed[256];
                zombie_cpus(info.si_pid, &cpu, allowed, sizeof(allowed));
                struct rusage helper;
                memset(&helper, 0, sizeof(helper));
                int helper_status = 0;
                wait4(info.si_pid, &helper_status, 0, &helper);
                printf("; helper %d: ended %.3f ms after, user %.3f ms, system %.3f ms, last cpu %d, allowed %s", count + 1,
                       (double)(ended - end) / 1e6, (double)micros(helper.ru_utime) / 1e3, (double)micros(helper.ru_stime) / 1e3, cpu, allowed);
                count += 1;
            }
            vm_read(after);
            printf("; helpers %d; vm", count);
            for (int i = 0; i < VM_COUNT; i += 1)
            {
                printf(" %s +%" PRIu64, vm_names[i], after[i] - before[i]);
            }
        }
        else
        {
            struct rusage helper;
            pid_t reaped = 0;
            while ((reaped = wait4(-1, &status, WNOHANG, &helper)) > 0)
            {
                orphans += 1;
                orphan_user += micros(helper.ru_utime);
                orphan_system += micros(helper.ru_stime);
            }
        }
        printf("\n");
        fflush(stdout);
    }
    if (!wait_mode)
    {
        struct rusage helper;
        int status = 0;
        while (wait4(-1, &status, 0, &helper) > 0)
        {
            orphans += 1;
            orphan_user += micros(helper.ru_utime);
            orphan_system += micros(helper.ru_stime);
        }
        printf("orphans %" PRIu64 ", user %.3f ms, system %.3f ms\n", orphans, (double)orphan_user / 1e3, (double)orphan_system / 1e3);
    }
    return failures != 0;
}
