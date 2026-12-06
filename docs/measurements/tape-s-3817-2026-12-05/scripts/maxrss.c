// maxrss ROUNDS COMPILER_A COMPILER_B -- ARGUMENTS...: runs COMPILER_A then COMPILER_B with ARGUMENTS, ROUNDS times,
// each spawned by this small process (its own memory is what a spawned child's peak counts before the exec), and prints
// each child's peak resident memory as wait4 gives it (ru_maxrss, KB). (#3817's step 2: the plain -c's peak at two trees.)
#define _GNU_SOURCE
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>

extern char** environ;

int main(int argc, char** argv)
{
    int status = 0;
    int split = 4;
    if (argc < 5 || strcmp(argv[4], "--") != 0)
    {
        fprintf(stderr, "usage: maxrss ROUNDS COMPILER_A COMPILER_B -- ARGUMENTS...\n");
        status = 2;
    }
    const int rounds = status == 0 ? atoi(argv[1]) : 0;
    for (int round = 1; status == 0 && round <= rounds; round += 1)
    {
        for (int which = 0; status == 0 && which < 2; which += 1)
        {
            argv[split] = argv[2 + which];
            pid_t child = 0;
            int waited = 0;
            struct rusage usage;
            memset(&usage, 0, sizeof(usage));
            const int spawned = posix_spawn(&child, argv[split], NULL, NULL, argv + split, environ);
            const pid_t done = spawned == 0 ? wait4(child, &waited, 0, &usage) : -1;
            const int ok = done == child && WIFEXITED(waited) && WEXITSTATUS(waited) == 0;
            printf("round %d %c maxrss_kb %ld minflt %ld %s\n", round, which == 0 ? 'A' : 'B', usage.ru_maxrss, usage.ru_minflt, ok ? "ok" : "failed");
            status = ok ? 0 : 1;
        }
    }
    return status;
}
