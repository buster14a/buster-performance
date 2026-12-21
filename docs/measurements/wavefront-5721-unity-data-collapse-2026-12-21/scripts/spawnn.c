// Starts a program N times, one after another, with posix_spawn and waits for each (buster#5673).
// usage: spawnn [-s] [-d PREFIX] N PROGRAM [ARGS...]
//   -s         "@@" in an argument becomes the run's number, so each run can write a new file
//   -d PREFIX  each run starts in a new directory PREFIX<number>
// perf stat around it counts the launcher and its children; perf stat -a -C CPU also counts each child's exit.
// build: clang -O2 -Wall -Wextra -Werror spawnn.c -o spawnn
#define _GNU_SOURCE
#include <spawn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

int main(int argc, char** argv)
{
    int result = 0;
    bool substitute = false;
    const char* directory_prefix = NULL;
    int at = 1;
    while (at < argc && argv[at][0] == '-' && argv[at][1] != '\0' && argv[at][2] == '\0' && (argv[at][1] == 's' || argv[at][1] == 'd'))
    {
        if (argv[at][1] == 's')
        {
            substitute = true;
            at += 1;
        }
        else
        {
            directory_prefix = at + 1 < argc ? argv[at + 1] : NULL;
            at += 2;
        }
    }
    if (argc - at < 2)
    {
        fprintf(stderr, "usage: spawnn [-s] [-d PREFIX] N PROGRAM [ARGS...]\n");
        result = 2;
    }
    else
    {
        const long n = strtol(argv[at], NULL, 10);
        char** const program = argv + at + 1;
        const int count = argc - at - 1;
        char** const arguments = calloc((size_t)count + 1, sizeof(char*));
        char* const texts = malloc((size_t)count * 4096);
        for (long i = 0; i < n && result == 0; i += 1)
        {
            for (int a = 0; a < count; a += 1)
            {
                const char* const mark = substitute ? strstr(program[a], "@@") : NULL;
                if (mark != NULL)
                {
                    arguments[a] = texts + (size_t)a * 4096;
                    snprintf(arguments[a], 4096, "%.*s%ld%s", (int)(mark - program[a]), program[a], i, mark + 2);
                }
                else
                {
                    arguments[a] = program[a];
                }
            }
            if (directory_prefix != NULL)
            {
                char directory[4096];
                snprintf(directory, sizeof(directory), "%s%ld", directory_prefix, i);
                if (mkdir(directory, 0755) != 0 || chdir(directory) != 0)
                {
                    perror(directory);
                    result = 1;
                }
            }
            pid_t pid = 0;
            int status = 0;
            if (result == 0 && (posix_spawn(&pid, program[0], NULL, NULL, arguments, environ) != 0 || waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0))
            {
                fprintf(stderr, "spawnn: run %ld failed\n", i);
                result = 1;
            }
        }
    }
    return result;
}
