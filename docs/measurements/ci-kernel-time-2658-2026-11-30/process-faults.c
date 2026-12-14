// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Runs COMMAND... with its output discarded and samples /proc/PID/stat every 50 ms until it exits (buster#2658):
// prints its wall time and, from the last sample before it ended, the process's own minor faults, user and system
// seconds, and those of the children it waited for. For a test whose compiles run in its own process, this separates
// them from the oracle processes it starts.
//
//   cc -std=c17 -O2 -Wall -Wextra -Werror process-faults.c -o process-faults && ./process-faults COMMAND...
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

int main(int argc, char** argv)
{
    int status = 2;
    if (argc >= 2)
    {
        const double start = now();
        const pid_t child = fork();
        if (child == 0)
        {
            const int null = open("/dev/null", O_WRONLY);
            dup2(null, 1);
            dup2(null, 2);
            execvp(argv[1], argv + 1);
            _exit(127);
        }
        unsigned long long minflt = 0, cminflt = 0, utime = 0, stime = 0, cutime = 0, cstime = 0;
        const long ticks = sysconf(_SC_CLK_TCK);
        int waited = 0;
        while (child > 0 && waitpid(child, &waited, WNOHANG) == 0)
        {
            char path[64];
            char line[4096];
            snprintf(path, sizeof(path), "/proc/%d/stat", (int)child);
            FILE* file = fopen(path, "r");
            const size_t length = file != NULL ? fread(line, 1, sizeof(line) - 1, file) : 0;
            if (file != NULL)
            {
                fclose(file);
            }
            line[length] = 0;
            // The fields after the command's name, which ends at the last ')': state is field 3, minflt 10, cminflt 11,
            // utime 14, stime 15, cutime 16, cstime 17.
            const char* rest = strrchr(line, ')');
            unsigned long long values[6];
            if (rest != NULL && sscanf(rest + 2, "%*c %*d %*d %*d %*d %*d %*u %llu %llu %*u %*u %llu %llu %llu %llu", &values[0], &values[1], &values[2], &values[3],
                                       &values[4], &values[5]) == 6)
            {
                minflt = values[0], cminflt = values[1], utime = values[2], stime = values[3], cutime = values[4], cstime = values[5];
            }
            struct timespec pause = { .tv_sec = 0, .tv_nsec = 50000000 };
            nanosleep(&pause, NULL);
        }
        printf("wall %.1f s; process: %llu minor faults, %.2f s user, %.2f s system; children: %llu minor faults, %.2f s user, %.2f s system; exit %d\n",
               now() - start, minflt, (double)utime / (double)ticks, (double)stime / (double)ticks, cminflt, (double)cutime / (double)ticks,
               (double)cstime / (double)ticks, WIFEXITED(waited) ? WEXITSTATUS(waited) : -1);
        status = 0;
    }
    return status;
}
