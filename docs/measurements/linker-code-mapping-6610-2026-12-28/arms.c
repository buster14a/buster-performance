// arms.c: times builds of buster-ld against each other. arms SECONDS BINDIR OUT ARM... -- LINK-ARGUMENTS (@OUT@ in them is OUT).
// A round runs every arm at four places (BINDIR/ARM-pN) in a random order. Prints each run's wall time and context switches.
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec;
}

int main(int argc, char** argv)
{
    const double seconds = atof(argv[1]);
    int split = 4;
    while (split < argc && strcmp(argv[split], "--") != 0)
    {
        split += 1;
    }
    const int arms = split - 4;
    static char* line[8192];
    int count = 1;
    for (int i = split + 1; i < argc; i += 1)
    {
        line[count++] = strcmp(argv[i], "@OUT@") == 0 ? argv[3] : argv[i];
    }
    char* const environment[] = { "PATH=/usr/bin", "HOME=/nonexistent", 0 };
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
    srandom((unsigned)getpid());
    int failed = 0;
    const double end = now() + seconds;
    for (int round = 0; !failed && now() < end; round += 1)
    {
        int order[64];
        const int runs = arms * 4;
        for (int i = 0; i < runs; i += 1)
        {
            const int j = (int)(random() % (i + 1));
            order[i] = order[j];
            order[j] = i;
        }
        for (int i = 0; !failed && i < runs; i += 1)
        {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s-p%d", argv[2], argv[4 + order[i] / 4], order[i] % 4);
            line[0] = path;
            pid_t child = 0;
            int status = 1;
            struct rusage usage;
            const double start = now();
            failed = posix_spawn(&child, path, &actions, 0, line, environment) != 0 || wait4(child, &status, 0, &usage) != child || status != 0;
            const double stop = now();
            if (failed)
            {
                fprintf(stderr, "arms: %s failed, status %d\n", path, status);
            }
            else
            {
                printf("%d %s %d %.1f %ld %ld\n", round, argv[4 + order[i] / 4], order[i] % 4, 1e6 * (stop - start), usage.ru_nvcsw, usage.ru_minflt);
            }
        }
    }
    return failed;
}
