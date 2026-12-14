// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// rusage OUT -- COMMAND...: runs COMMAND, appends one line to OUT: its status, wall ns, user us, system us, peak RSS KB,
// minor faults, voluntary and involuntary switches, and the TLB shootdown and function-call interrupts every CPU took
// while it ran (/proc/interrupts' TLB and CAL rows, system-wide).
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void interrupts(uint64_t* tlb, uint64_t* cal)
{
    *tlb = 0;
    *cal = 0;
    FILE* file = fopen("/proc/interrupts", "r");
    char line[8192];
    while (file != NULL && fgets(line, sizeof(line), file) != NULL)
    {
        char* p = line;
        while (*p == ' ')
        {
            p += 1;
        }
        uint64_t* sum = strncmp(p, "TLB:", 4) == 0 ? tlb : strncmp(p, "CAL:", 4) == 0 ? cal : NULL;
        if (sum != NULL)
        {
            p += 4;
            char* end = p;
            for (;;)
            {
                const unsigned long long value = strtoull(p, &end, 10);
                if (end == p)
                {
                    break;
                }
                *sum += value;
                p = end;
            }
        }
    }
    if (file != NULL)
    {
        fclose(file);
    }
}

static uint64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

int main(int argc, char** argv)
{
    int result = 2;
    if (argc >= 4 && strcmp(argv[2], "--") == 0)
    {
        uint64_t tlb0, cal0, tlb1, cal1;
        interrupts(&tlb0, &cal0);
        const uint64_t start = now();
        const pid_t pid = fork();
        if (pid == 0)
        {
            execvp(argv[3], argv + 3);
            _exit(127);
        }
        int status = 0;
        struct rusage usage = { 0 };
        const pid_t waited = pid > 0 ? wait4(pid, &status, 0, &usage) : -1;
        const uint64_t wall = now() - start;
        interrupts(&tlb1, &cal1);
        FILE* out = fopen(argv[1], "a");
        if (out != NULL && waited == pid)
        {
            const int code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
            fprintf(out, "%d\t%llu\t%llu\t%llu\t%ld\t%ld\t%ld\t%ld\t%llu\t%llu\n", code, (unsigned long long)wall,
                    (unsigned long long)usage.ru_utime.tv_sec * 1000000ull + (unsigned long long)usage.ru_utime.tv_usec,
                    (unsigned long long)usage.ru_stime.tv_sec * 1000000ull + (unsigned long long)usage.ru_stime.tv_usec, usage.ru_maxrss,
                    usage.ru_minflt, usage.ru_nvcsw, usage.ru_nivcsw, (unsigned long long)(tlb1 - tlb0), (unsigned long long)(cal1 - cal0));
            fclose(out);
            result = code;
        }
    }
    return result;
}
