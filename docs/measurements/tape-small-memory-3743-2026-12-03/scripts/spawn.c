// spawn.c: runs a command N times as fresh processes (posix_spawn, then wait4), one after another, and prints each run's
// wall time from the parent's side in microseconds, then the median. Usage: spawn N COMMAND [ARGUMENT...]
#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
extern char** environ;
static int cmp(const void* a, const void* b)
{
    const double x = *(const double*)a, y = *(const double*)b;
    return x < y ? -1 : x > y;
}
int main(int argc, char** argv)
{
    int n = atoi(argv[1]);
    double* t = calloc((size_t)n, sizeof(double));
    int failed = 0;
    for (int i = 0; i < n; i += 1)
    {
        struct timespec a, b;
        pid_t pid;
        clock_gettime(CLOCK_MONOTONIC, &a);
        if (posix_spawn(&pid, argv[2], NULL, NULL, argv + 2, environ) != 0) { return 2; }
        int status = 0;
        waitpid(pid, &status, 0);
        clock_gettime(CLOCK_MONOTONIC, &b);
        failed += !(WIFEXITED(status) && WEXITSTATUS(status) == 0);
        t[i] = (double)(b.tv_sec - a.tv_sec) * 1e6 + (double)(b.tv_nsec - a.tv_nsec) / 1e3;
    }
    qsort(t, (size_t)n, sizeof(double), cmp);
    printf("median %.1f us  p10 %.1f  p90 %.1f  min %.1f  failed %d\n", t[n / 2], t[n / 10], t[n * 9 / 10], t[0], failed);
    return 0;
}
