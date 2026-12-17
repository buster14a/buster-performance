#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
int main(int argc, char** argv)
{
    if (argc < 4) { fprintf(stderr, "usage: spawn_n <N> <chdir> <prog> [args...]\n"); return 2; }
    int n = atoi(argv[1]);
    if (chdir(argv[2]) != 0) { perror("chdir"); return 1; }
    for (int i = 0; i < n; i++) {
        pid_t pid = 0;
        int rc = posix_spawn(&pid, argv[3], NULL, NULL, argv + 3, environ);
        if (rc != 0) { fprintf(stderr, "posix_spawn rc=%d\n", rc); return 1; }
        int st = 0;
        if (waitpid(pid, &st, 0) < 0 || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
            fprintf(stderr, "child failed iter %d st=%d\n", i, st);
            return 1;
        }
    }
    return 0;
}
