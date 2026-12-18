/* rusage_run OUT -- CMD...: run CMD, append "wall_ns maxrss_kib exit_status" to OUT. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static long long now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000000000LL + t.tv_nsec;
}

int main(int argc, char **argv)
{
    int result = 2;
    if (argc >= 4)
    {
        long long start = now_ns();
        pid_t child = fork();
        if (child == 0)
        {
            execvp(argv[3], argv + 3);
            _exit(127);
        }
        int status = 0;
        struct rusage usage;
        wait4(child, &status, 0, &usage);
        long long wall = now_ns() - start;
        int code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        FILE *out = fopen(argv[1], "a");
        if (out != NULL)
        {
            fprintf(out, "%lld %ld %d\n", wall, usage.ru_maxrss, code);
            fclose(out);
        }
        result = code;
    }
    return result;
}
