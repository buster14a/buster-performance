// runset LIST COMPILER ROUNDS: runs every line of LIST (a directory, then the compiler's arguments, separated by tabs)
// with COMPILER in its directory, one after the other, ROUNDS times; exits 1 if any run fails. Prints the time the
// runs took (elapsed_ns) to stderr.
#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>

extern char** environ;

int main(int argc, char** argv)
{
    int status = argc == 4 ? 0 : 2;
    static char text[1 << 22];
    static char* lines[8192][128];
    static char* dirs[8192];
    int count = 0;
    FILE* file = status == 0 ? fopen(argv[1], "r") : NULL;
    size_t length = file != NULL ? fread(text, 1, sizeof(text) - 1, file) : 0;
    text[length] = 0;
    for (char* line = strtok(text, "\n"); line != NULL && count < 8192; line = strtok(NULL, "\n"))
    {
        lines[count][0] = argv[2];
        int n = 1;
        char* save = NULL;
        dirs[count] = strtok_r(line, "\t", &save);
        for (char* word = strtok_r(NULL, "\t", &save); word != NULL && n < 127; word = strtok_r(NULL, "\t", &save))
        {
            lines[count][n] = word;
            n += 1;
        }
        lines[count][n] = NULL;
        count += 1;
    }
    const int rounds = status == 0 ? atoi(argv[3]) : 0;
    struct timespec start;
    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int r = 0; r < rounds; r += 1)
    {
        for (int i = 0; i < count; i += 1)
        {
            posix_spawn_file_actions_t actions;
            posix_spawn_file_actions_init(&actions);
            posix_spawn_file_actions_addchdir_np(&actions, dirs[i]);
            posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", 1, 0);
            posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", 1, 0);
            pid_t pid = 0;
            int got = posix_spawn(&pid, argv[2], &actions, NULL, lines[i], environ);
            int child = 0;
            if (got != 0 || waitpid(pid, &child, 0) != pid || !WIFEXITED(child) || WEXITSTATUS(child) != 0)
            {
                status = 1;
            }
            posix_spawn_file_actions_destroy(&actions);
        }
    }
    struct timespec end;
    clock_gettime(CLOCK_MONOTONIC, &end);
    fprintf(stderr, "elapsed_ns %lld\n", (long long)(end.tv_sec - start.tv_sec) * 1000000000LL + (end.tv_nsec - start.tv_nsec));
    if (file != NULL)
    {
        fclose(file);
    }
    return status;
}
