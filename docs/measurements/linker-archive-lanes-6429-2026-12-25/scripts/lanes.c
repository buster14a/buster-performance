// lanes ROUNDS OUTPUT LD CASES: the time of each case's link on 1 to 8 lanes, medians over shuffled rounds (#6429). A case is
// a line `NAME FOLDER ARGUMENT...`, linked in FOLDER with `--lanes N -o OUTPUT`.
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CASES 64
#define ROUNDS 512
#define WORDS 4096
static const int counts[] = { 1, 2, 3, 4, 6, 8, 0 };
#define COUNTS 7

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return (x > y) - (x < y);
}

int main(int argc, char** argv)
{
    static char* words[CASES][WORDS];
    static int lengths[CASES];
    static double times[CASES][COUNTS][ROUNDS];
    const int rounds = atoi(argv[1]);
    char* line = NULL;
    size_t room = 0;
    int cases = 0;
    FILE* file = fopen(argv[4], "r");
    while (argc == 5 && file != NULL && cases < CASES && getline(&line, &room, file) > 0)
    {
        char* rest = NULL;
        for (char* w = strtok_r(strdup(line), " \n", &rest); w != NULL; w = strtok_r(NULL, " \n", &rest))
        {
            words[cases][lengths[cases]++] = w;
        }
        cases += lengths[cases] > 1;
    }
    srandom(1);
    // No core dumps: the kernel hands none to a program for a limit of 1.
    setrlimit(RLIMIT_CORE, &(struct rlimit){ 1, 1 });
    for (int r = -1; r < rounds; r += 1)
    {
        for (int c = 0; c < cases; c += 1)
        {
            int order[COUNTS] = { 0, 1, 2, 3, 4, 5, 6 };
            for (int i = COUNTS - 1; i > 0; i -= 1)
            {
                const int j = (int)(random() % (i + 1));
                const int t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
            for (int i = 0; i < COUNTS; i += 1)
            {
                static char* command[WORDS + 8];
                char lanes[16];
                int n = 0;
                command[n++] = argv[3];
                for (int w = 2; w < lengths[c]; w += 1)
                {
                    command[n++] = words[c][w];
                }
                command[n++] = "-o";
                command[n++] = argv[2];
                snprintf(lanes, sizeof(lanes), "%d", counts[order[i]]);
                if (counts[order[i]] != 0)
                {
                    command[n++] = "--lanes";
                    command[n++] = lanes;
                }
                command[n] = NULL;
                char* environment[] = { "PATH=/usr/bin:/bin", NULL };
                posix_spawn_file_actions_t actions;
                posix_spawn_file_actions_init(&actions);
                posix_spawn_file_actions_addchdir_np(&actions, words[c][1]);
                posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
                usleep(2000);
                struct timespec a;
                struct timespec b;
                pid_t pid = -1;
                int status = 1;
                clock_gettime(CLOCK_MONOTONIC, &a);
                const int started = posix_spawn(&pid, argv[3], &actions, NULL, command, environment);
                waitpid(pid, &status, 0);
                clock_gettime(CLOCK_MONOTONIC, &b);
                posix_spawn_file_actions_destroy(&actions);
                if (started != 0 || status != 0)
                {
                    printf("%s on %d lanes failed: %d, %#x\n", words[c][0], counts[order[i]], started, (unsigned)status);
                    return 1;
                }
                if (r >= 0)
                {
                    times[c][order[i]][r] = 1e3 * (double)(b.tv_sec - a.tv_sec) + 1e-6 * (double)(b.tv_nsec - a.tv_nsec);
                }
            }
        }
    }
    printf("%-16s", "case, ms");
    for (int i = 0; i < COUNTS; i += 1)
    {
        printf(counts[i] != 0 ? "%9d" : "  default", counts[i]);
    }
    printf("\n");
    // Each round's time against its time on one lane: the median, with the 95% interval of the order statistics.
    for (int c = 0; c < cases && rounds >= 100; c += 1)
    {
        printf("%-16s", words[c][0]);
        for (int i = 0; i < COUNTS; i += 1)
        {
            static double ratio[ROUNDS];
            for (int r = 0; r < rounds; r += 1)
            {
                ratio[r] = times[c][i][r] / times[c][0][r];
            }
            qsort(ratio, (size_t)rounds, sizeof(double), compare);
            const int half = (int)(0.98 * __builtin_sqrt((double)rounds)) + 1;
            printf("  %.3f [%.3f, %.3f]", ratio[rounds / 2], ratio[rounds / 2 - half], ratio[rounds / 2 + half]);
        }
        printf("\n");
    }
    for (int c = 0; c < cases; c += 1)
    {
        printf("%-16s", words[c][0]);
        for (int i = 0; i < COUNTS; i += 1)
        {
            qsort(times[c][i], (size_t)rounds, sizeof(double), compare);
            printf("%9.3f", times[c][i][rounds / 2]);
        }
        printf("\n");
    }
    return 0;
}
