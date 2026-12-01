/* Time one fresh compiler process. perf stat counts this small wrapper and its child. */
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    struct timespec begin, end;
    int status;
    if (argc < 3 || clock_gettime(CLOCK_MONOTONIC, &begin) != 0)
        return 2;
    pid_t pid = fork();
    if (pid == 0) {
        execv(argv[2], argv + 2);
        _exit(127);
    }
    if (pid < 0 || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) ||
        clock_gettime(CLOCK_MONOTONIC, &end) != 0)
        return 2;
    FILE *timing = fopen(argv[1], "w");
    if (timing == NULL)
        return 2;
    fprintf(timing, "%lld\n", (long long)(end.tv_sec - begin.tv_sec) * 1000000000 + end.tv_nsec - begin.tv_nsec);
    return fclose(timing) == 0 ? WEXITSTATUS(status) : 2;
}
