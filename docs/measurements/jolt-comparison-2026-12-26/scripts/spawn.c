// Times fresh processes: spawn.c ROUNDS -- CMD... [-- CMD...]...  Interleaves the commands round by round, pinned to this
// process's CPU, and prints each one's median and fastest wall time from vfork to exit, with user and system time.
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
extern char** environ;
static int by_value(const void* a, const void* b)
{
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}
static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}
int main(int argc, char** argv)
{
    int rounds = argc > 2 ? atoi(argv[1]) : 0;
    char** commands[16];
    int count = 0;
    for (int i = 2; i < argc && count < 16; i += 1)
    {
        if (strcmp(argv[i], "--") == 0)
        {
            argv[i] = NULL;
            commands[count++] = argv + i + 1;
        }
    }
    double* times = calloc((size_t)(count * rounds), sizeof *times);
    double user[16] = {0}, kernel[16] = {0};
    long faults[16] = {0}, peak[16] = {0};
    posix_spawn_file_actions_t quiet;
    posix_spawn_file_actions_init(&quiet);
    posix_spawn_file_actions_addopen(&quiet, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addopen(&quiet, 2, "/dev/null", O_WRONLY, 0);
    for (int r = 0; r < rounds; r += 1)
    {
        for (int k = 0; k < count; k += 1)
        {
            int c = (k + r) % count;
            pid_t pid;
            int status;
            struct rusage use;
            double start = now();
            if (posix_spawn(&pid, commands[c][0], &quiet, NULL, commands[c], environ) || wait4(pid, &status, 0, &use) != pid)
            {
                perror(commands[c][0]);
                return 1;
            }
            times[c * rounds + r] = now() - start;
            if (status)
            {
                fprintf(stderr, "%s: status %d\n", commands[c][0], status);
                return 1;
            }
            user[c] += (double)use.ru_utime.tv_sec * 1e3 + (double)use.ru_utime.tv_usec / 1e3;
            kernel[c] += (double)use.ru_stime.tv_sec * 1e3 + (double)use.ru_stime.tv_usec / 1e3;
            faults[c] += use.ru_minflt;
            peak[c] = use.ru_maxrss > peak[c] ? use.ru_maxrss : peak[c];
        }
    }
    printf("%10s %10s %10s %10s %8s %9s  %s\n", "median ms", "fastest", "user ms", "kernel ms", "faults", "peak KiB", "command");
    for (int c = 0; c < count; c += 1)
    {
        qsort(times + c * rounds, (size_t)rounds, sizeof *times, by_value);
        printf("%10.3f %10.3f %10.3f %10.3f %8ld %9ld  %s", times[c * rounds + rounds / 2], times[c * rounds], user[c] / rounds, kernel[c] / rounds, faults[c] / rounds, peak[c], commands[c][0]);
        for (char** a = commands[c] + 1; *a; a += 1)
        {
            printf(" %s", *a);
        }
        printf("\n");
    }
    return 0;
}
