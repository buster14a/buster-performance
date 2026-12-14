#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    struct timespec begin, end;
    int status = 0;
    int result = 1;
    if (argc > 1 && clock_gettime(CLOCK_MONOTONIC, &begin) == 0)
    {
        pid_t child = fork();
        if (child == 0)
        {
            execv(argv[1], argv + 1);
            _exit(127);
        }
        pid_t waited = -1;
        if (child > 0)
        {
            do
            {
                waited = waitpid(child, &status, 0);
            } while (waited < 0 && errno == EINTR);
        }
        if (waited > 0 && WIFEXITED(status) && clock_gettime(CLOCK_MONOTONIC, &end) == 0)
        {
            double ms = (end.tv_sec - begin.tv_sec) * 1000.0 + (end.tv_nsec - begin.tv_nsec) / 1000000.0;
            fprintf(stderr, "wall-ms %.6f\n", ms);
            result = WEXITSTATUS(status);
        }
    }
    return result;
}
