// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char** argv)
{
    struct timespec begin;
    struct timespec end;
    struct rusage ru;
    int status = 0;
    int rc = 1;
    if (argc > 1 && clock_gettime(CLOCK_MONOTONIC_RAW, &begin) == 0)
    {
        pid_t child = fork();
        if (child == 0)
        {
            execv(argv[1], argv + 1);
            _exit(127);
        }
        if (child > 0)
        {
            pid_t done;
            do
            {
                done = wait4(child, &status, 0, &ru);
            } while (done < 0 && errno == EINTR);
            if (done == child && clock_gettime(CLOCK_MONOTONIC_RAW, &end) == 0 &&
                WIFEXITED(status) && WEXITSTATUS(status) == 0)
            {
                const double ms = (end.tv_sec - begin.tv_sec) * 1000.0 + (end.tv_nsec - begin.tv_nsec) / 1e6;
                printf("elapsed_ms %.6f minflt %ld majflt %ld rss_kib %ld\n", ms, ru.ru_minflt, ru.ru_majflt, ru.ru_maxrss);
                rc = 0;
            }
        }
    }
    return rc;
}
