// runlist [-C DIR] [-s STATUS] LIST: runs LIST's commands one after another (one per line, arguments split at spaces),
// each by posix_spawnp and waitpid, in DIR. STATUS gets "index status wall_ns" per command. Prints the total wall time
// and the number of commands that failed.
#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
extern char** environ;
static long long now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000000000LL + t.tv_nsec;
}
int main(int argc, char** argv)
{
    const char* dir = NULL;
    const char* status_path = NULL;
    int i = 1;
    while (i + 1 < argc && argv[i][0] == '-')
    {
        if (strcmp(argv[i], "-C") == 0) dir = argv[i + 1];
        else if (strcmp(argv[i], "-s") == 0) status_path = argv[i + 1];
        i += 2;
    }
    FILE* list = i < argc ? fopen(argv[i], "r") : NULL;
    if (list == NULL || (dir != NULL && chdir(dir) != 0))
    {
        fprintf(stderr, "usage: runlist [-C DIR] [-s STATUS] LIST\n");
        return 2;
    }
    FILE* status = status_path != NULL ? fopen(status_path, "w") : NULL;
    static char line[1 << 16];
    char* args[4096];
    long long total = 0;
    int failed = 0;
    int index = 0;
    while (fgets(line, sizeof line, list) != NULL)
    {
        int n = 0;
        for (char* t = strtok(line, " \n"); t != NULL && n < 4095; t = strtok(NULL, " \n")) args[n++] = t;
        args[n] = NULL;
        if (n == 0) continue;
        long long start = now();
        pid_t pid;
        int st = -1;
        if (posix_spawnp(&pid, args[0], NULL, NULL, args, environ) == 0) waitpid(pid, &st, 0);
        long long wall = now() - start;
        total += wall;
        int code = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + (WIFSIGNALED(st) ? WTERMSIG(st) : 0);
        failed += code != 0;
        if (status != NULL) fprintf(status, "%d %d %lld\n", index, code, wall);
        index += 1;
    }
    if (status != NULL) fclose(status);
    printf("wall_ns %lld failed %d commands %d\n", total, failed, index);
    return 0;
}
