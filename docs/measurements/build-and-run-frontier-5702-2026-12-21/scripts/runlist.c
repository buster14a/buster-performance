// Runs the commands of a list one after another, so that one `perf stat` counts a whole build or test run.
// Each line: CWD \t STDIN \t STDOUT \t ARG0 \t ARG1 ... (an empty CWD keeps the directory, an empty STDIN is
// /dev/null, an empty STDOUT is /dev/null). A command that does not exit with status 0 stops the run with status 1.
// The time from before the first command to after the last goes to stderr as `runlist_ns N`.
// Build: clang -O2 -Wall -Wextra -Werror runlist.c -o runlist
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

static int run_line(char* line, unsigned long number)
{
    int result = 0;
    char* fields[4096];
    unsigned count = 0;
    char* cursor = line;
    while (cursor != NULL && count < 4095u)
    {
        fields[count++] = cursor;
        char* const tab = strchr(cursor, '\t');
        if (tab != NULL)
        {
            *tab = '\0';
            cursor = tab + 1;
        }
        else
        {
            cursor = NULL;
        }
    }
    if (count < 4u)
    {
        fprintf(stderr, "runlist: line %lu has %u fields\n", number, count);
        result = 1;
    }
    else
    {
        fields[count] = NULL;
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        if (fields[0][0] != '\0')
        {
            posix_spawn_file_actions_addchdir_np(&actions, fields[0]);
        }
        posix_spawn_file_actions_addopen(&actions, 0, fields[1][0] != '\0' ? fields[1] : "/dev/null", O_RDONLY, 0);
        posix_spawn_file_actions_addopen(&actions, 1, fields[2][0] != '\0' ? fields[2] : "/dev/null", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        pid_t pid;
        const int error = posix_spawn(&pid, fields[3], &actions, NULL, &fields[3], environ);
        posix_spawn_file_actions_destroy(&actions);
        if (error != 0)
        {
            fprintf(stderr, "runlist: line %lu: %s: %s\n", number, fields[3], strerror(error));
            result = 1;
        }
        else
        {
            int status = 0;
            if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
            {
                fprintf(stderr, "runlist: line %lu: %s: wait status 0x%x\n", number, fields[3], (unsigned)status);
                result = 1;
            }
        }
    }
    return result;
}

int main(int argc, char** argv)
{
    int result = 0;
    FILE* const file = argc == 2 ? fopen(argv[1], "r") : NULL;
    if (file == NULL)
    {
        fprintf(stderr, "usage: runlist LIST\n");
        result = 2;
    }
    else
    {
        struct timespec start;
        struct timespec end;
        clock_gettime(CLOCK_MONOTONIC, &start);
        char* line = NULL;
        size_t capacity = 0;
        unsigned long number = 0;
        ssize_t length;
        while (result == 0 && (length = getline(&line, &capacity, file)) > 0)
        {
            number += 1;
            if (line[length - 1] == '\n')
            {
                line[length - 1] = '\0';
            }
            if (line[0] != '\0' || length > 1)
            {
                result = run_line(line, number);
            }
        }
        clock_gettime(CLOCK_MONOTONIC, &end);
        fprintf(stderr, "runlist_ns %lld\n", (long long)(end.tv_sec - start.tv_sec) * 1000000000ll + (end.tv_nsec - start.tv_nsec));
        free(line);
        fclose(file);
    }
    return result;
}
