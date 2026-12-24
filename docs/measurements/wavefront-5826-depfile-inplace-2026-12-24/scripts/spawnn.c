#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
extern char** environ;
int main(int argc, char** argv)
{
    if (argc < 3) return 2;
    int n = atoi(argv[1]);
    for (int i = 0; i < n; i++) {
        pid_t pid = 0;
        if (posix_spawn(&pid, argv[2], NULL, NULL, argv + 2, environ) != 0) { perror("posix_spawn"); return 1; }
        int st = 0;
        if (waitpid(pid, &st, 0) < 0 || !WIFEXITED(st) || WEXITSTATUS(st) != 0) { fprintf(stderr, "child failed\n"); return 1; }
    }
    return 0;
}
