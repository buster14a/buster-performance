#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: run_n REPS CMD [ARGS...]\n");
        return 2;
    }
    const long reps = strtol(argv[1], NULL, 10);
    if (reps <= 0)
    {
        return 2;
    }
    for (long i = 0; i < reps; i += 1)
    {
        pid_t pid = 0;
        const int rc = posix_spawn(&pid, argv[2], NULL, NULL, argv + 2, environ);
        if (rc != 0)
        {
            errno = rc;
            perror("posix_spawn");
            return 127;
        }
        int st = 0;
        while (waitpid(pid, &st, 0) < 0)
        {
            if (errno != EINTR)
            {
                perror("waitpid");
                return 126;
            }
        }
        if (!WIFEXITED(st) || WEXITSTATUS(st) != 0)
        {
            fprintf(stderr, "run_n: child failed on rep %ld (status=0x%x)\n", i, st);
            return 1;
        }
    }
    return 0;
}
