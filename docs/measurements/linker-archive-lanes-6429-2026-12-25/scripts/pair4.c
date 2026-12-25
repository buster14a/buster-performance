// pair4 ROUNDS OUTPUT BASE HEAD CASES: the time of each case's link by two builds, each at the four places BASE/p0 to p3 of its code, on
// their default lanes, every one once a round, in shuffled order (#6429). A round's ratio is that of the geometric means.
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
#define COUNTS 8 // base and head at each place in turn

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
    FILE* file = fopen(argv[5], "r");
    while (argc == 6 && file != NULL && cases < CASES && getline(&line, &room, file) > 0)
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
            int order[COUNTS] = { 0, 1, 2, 3, 4, 5, 6, 7 };
            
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
                int n = 0;
                static char program[4096];
                snprintf(program, sizeof(program), "%s/p%d/buster-ld", argv[3 + order[i] % 2], order[i] / 2);
                command[n++] = program;
                for (int w = 2; w < lengths[c]; w += 1)
                {
                    command[n++] = words[c][w];
                }
                command[n++] = "-o";
                command[n++] = argv[2];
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
                const int started = posix_spawn(&pid, program, &actions, NULL, command, environment);
                waitpid(pid, &status, 0);
                clock_gettime(CLOCK_MONOTONIC, &b);
                posix_spawn_file_actions_destroy(&actions);
                if (started != 0 || status != 0)
                {
                    printf("%s by %s failed: %d, %#x\n", words[c][0], program, started, (unsigned)status);
                    return 1;
                }
                if (r >= 0)
                {
                    times[c][order[i]][r] = 1e3 * (double)(b.tv_sec - a.tv_sec) + 1e-6 * (double)(b.tv_nsec - a.tv_nsec);
                }
            }
        }
    }
    printf("%-16s%10s%10s  head / base [95%% interval]\n", "case, ms", "base", "head");
    for (int c = 0; c < cases; c += 1)
    {
        static double ratio[ROUNDS];
        static double all[2][4 * ROUNDS];
        for (int r = 0; r < rounds; r += 1)
        {
            ratio[r] = __builtin_sqrt(__builtin_sqrt(times[c][1][r] * times[c][3][r] * times[c][5][r] * times[c][7][r] / (times[c][0][r] * times[c][2][r] * times[c][4][r] * times[c][6][r])));
            for (int i = 0; i < COUNTS; i += 1)
            {
                all[i % 2][4 * r + i / 2] = times[c][i][r];
            }
        }
        qsort(ratio, (size_t)rounds, sizeof(double), compare);
        qsort(all[0], 4 * (size_t)rounds, sizeof(double), compare);
        qsort(all[1], 4 * (size_t)rounds, sizeof(double), compare);
        const int half = (int)(0.98 * __builtin_sqrt((double)rounds)) + 1;
        const int low = rounds / 2 - half < 0 ? 0 : rounds / 2 - half;
        const int high = rounds / 2 + half >= rounds ? rounds - 1 : rounds / 2 + half;
        printf("%-16s%10.3f%10.3f  %.3f [%.3f, %.3f]\n", words[c][0], all[0][2 * rounds], all[1][2 * rounds], ratio[rounds / 2], ratio[low], ratio[high]);
    }
    return 0;
}
