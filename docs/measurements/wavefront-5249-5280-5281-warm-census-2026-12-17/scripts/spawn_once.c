#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: spawn_once CPUS REPS CMD [ARGS...]\n");
        return 2;
    }
    cpu_set_t set;
    CPU_ZERO(&set);
    const char* p = argv[1];
    while (*p)
    {
        char* end = NULL;
        long a = strtol(p, &end, 10);
        if (end == p) break;
        if (*end == '-')
        {
            long b = strtol(end + 1, &end, 10);
            for (long c = a; c <= b; c++) CPU_SET((int)c, &set);
        }
        else CPU_SET((int)a, &set);
        p = (*end == ',') ? (end + 1) : end;
    }
    sched_setaffinity(0, sizeof(set), &set);
    int reps = atoi(argv[2]);
    char** cmd = argv + 3;
    for (int r = 0; r < reps; r++)
    {
        uint64_t t0 = now_ns();
        pid_t pid = -1;
        int rc = posix_spawn(&pid, cmd[0], NULL, NULL, cmd, environ);
        if (rc != 0) { fprintf(stderr, "posix_spawn %s: %s\n", cmd[0], strerror(rc)); return 1; }
        int st = 0;
        while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
        uint64_t dt = now_ns() - t0;
        if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
        {
            fprintf(stderr, "child %s failed st=0x%x\n", cmd[0], st);
            return 1;
        }
        printf("SPAWN_MS\tr=%d\twall_ms=%.4f\n", r, (double)dt * 1e-6);
    }
    return 0;
}
