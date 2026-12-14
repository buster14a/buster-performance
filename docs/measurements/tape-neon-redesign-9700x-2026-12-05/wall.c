// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Time one compiler invocation from immediately before spawn to wait4, both on the calling CPU.
#define _GNU_SOURCE
#include <errno.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

int main(int argc, char** argv)
{
    struct timespec start, end;
    struct rusage usage;
    int status = 1;
    if (argc < 2 || argv[1][0] != '/')
    {
        fputs("usage: wall /absolute/path/to/compiler [args...]\n", stderr);
    }
    else if (clock_gettime(CLOCK_MONOTONIC_RAW, &start) == 0)
    {
        pid_t pid;
        const int error = posix_spawn(&pid, argv[1], NULL, NULL, argv + 1, environ);
        if (error != 0)
        {
            fprintf(stderr, "spawn: %s\n", strerror(error));
        }
        else
        {
            int child;
            pid_t got;
            do
            {
                got = wait4(pid, &child, 0, &usage);
            } while (got == -1 && errno == EINTR);
            if (got == pid && clock_gettime(CLOCK_MONOTONIC_RAW, &end) == 0 && WIFEXITED(child))
            {
                const long long ns = (end.tv_sec - start.tv_sec) * 1000000000LL + end.tv_nsec - start.tv_nsec;
                const long long user_us = usage.ru_utime.tv_sec * 1000000LL + usage.ru_utime.tv_usec;
                const long long sys_us = usage.ru_stime.tv_sec * 1000000LL + usage.ru_stime.tv_usec;
                status = WEXITSTATUS(child);
                if (ns <= 0 || printf("%lld\t%lld\t%lld\n", ns, user_us, sys_us) < 0 || fflush(stdout) != 0)
                {
                    status = 1;
                }
            }
        }
    }
    return status;
}
