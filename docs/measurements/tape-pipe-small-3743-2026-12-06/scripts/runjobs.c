// runjobs -j N [-C DIR] [-s STATUS] LIST: runs LIST's commands (one per line, arguments split at spaces), N at once,
// each by posix_spawnp, in DIR, as make -j N runs independent recipes. STATUS gets "index status" per command, in the
// order they end. Prints the whole wall time, from the first spawn to the last exit, and the commands that failed, in
// runlist's format (compiler-comparison-2026-11-30's runlist.c, one at a time).
#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

#define RUNJOBS_COMMANDS_MAX 65536
#define RUNJOBS_ARGUMENTS_MAX 4096

static long long now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000000000LL + t.tv_nsec;
}

static char* commands[RUNJOBS_COMMANDS_MAX];
static pid_t pids[RUNJOBS_COMMANDS_MAX];

int main(int argc, char** argv)
{
    const char* dir = NULL;
    const char* status_path = NULL;
    int jobs = 1;
    int i = 1;
    while (i + 1 < argc && argv[i][0] == '-')
    {
        if (strcmp(argv[i], "-C") == 0)
        {
            dir = argv[i + 1];
        }
        else if (strcmp(argv[i], "-s") == 0)
        {
            status_path = argv[i + 1];
        }
        else if (strcmp(argv[i], "-j") == 0)
        {
            jobs = atoi(argv[i + 1]);
        }
        i += 2;
    }
    FILE* list = i < argc ? fopen(argv[i], "r") : NULL;
    int result = 0;
    if (list == NULL || jobs < 1 || (dir != NULL && chdir(dir) != 0))
    {
        fprintf(stderr, "usage: runjobs -j N [-C DIR] [-s STATUS] LIST\n");
        result = 2;
    }
    else
    {
        static char line[1 << 16];
        int count = 0;
        while (count < RUNJOBS_COMMANDS_MAX && fgets(line, sizeof line, list) != NULL)
        {
            if (line[0] != '\n' && line[0] != '\0')
            {
                commands[count] = strdup(line);
                count += 1;
            }
        }
        fclose(list);
        FILE* status = status_path != NULL ? fopen(status_path, "w") : NULL;
        int next = 0;
        int running = 0;
        int failed = 0;
        const long long start = now();
        while (next < count || running > 0)
        {
            while (running < jobs && next < count)
            {
                char* args[RUNJOBS_ARGUMENTS_MAX];
                int n = 0;
                for (char* t = strtok(commands[next], " \n"); t != NULL && n < RUNJOBS_ARGUMENTS_MAX - 1; t = strtok(NULL, " \n"))
                {
                    args[n] = t;
                    n += 1;
                }
                args[n] = NULL;
                pid_t pid = -1;
                if (n == 0 || posix_spawnp(&pid, args[0], NULL, NULL, args, environ) != 0)
                {
                    failed += 1;
                    pid = -1;
                }
                else
                {
                    running += 1;
                }
                pids[next] = pid;
                next += 1;
            }
            if (running > 0)
            {
                int st = -1;
                const pid_t pid = waitpid(-1, &st, 0);
                if (pid > 0)
                {
                    running -= 1;
                    int index = 0;
                    while (index < next && pids[index] != pid)
                    {
                        index += 1;
                    }
                    const int code = WIFEXITED(st) ? WEXITSTATUS(st) : 128 + (WIFSIGNALED(st) ? WTERMSIG(st) : 0);
                    failed += code != 0;
                    if (status != NULL)
                    {
                        fprintf(status, "%d %d\n", index, code);
                    }
                }
            }
        }
        const long long total = now() - start;
        if (status != NULL)
        {
            fclose(status);
        }
        printf("wall_ns %lld failed %d commands %d\n", total, failed, count);
    }
    return result;
}
