// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Lane sweep of link-foreign (buster#5847).
//   sweep run ROUNDS SEED LINKER OUTDIR ARGS-FILE VARIANT:LANES...   a line a link: round, variant, lanes asked (0: the
//       default), process wall ns (posix_spawn to waitpid), --time's ms, the lanes it ran on. Arms are shuffled anew
//       every round, each writes over its own last output, and two untimed rounds come first.
//       An arm VARIANT:LANES:TAG runs LINKER-TAG and prints its variant as VARIANT-TAG.
//   sweep gate FILE...    the same, every VARIANT-head against its VARIANT-main in the same round.
//   sweep table FILE...   by input variant: medians, and the paired ratio to the default's with a 95% bootstrap interval.
#define _GNU_SOURCE
#include <fcntl.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

#define MOST_ARMS 64
#define MOST_ROUNDS 65536
#define MOST_ARGS 512

static uint64_t random_state = 1;

static uint32_t random_below(uint32_t n)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 7;
    random_state ^= random_state << 17;
    return (uint32_t)((random_state >> 32) % n);
}

static uint64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

static void die(const char* what)
{
    fprintf(stderr, "sweep: %s\n", what);
    exit(1);
}

static char* replace(const char* text, const char* from, const char* to)
{
    char* result = malloc(strlen(text) * 2 + strlen(to) * 4 + 1);
    char* at = result;
    for (const char* hit = strstr(text, from); hit != 0; hit = strstr(text, from))
    {
        at = mempcpy(at, text, (size_t)(hit - text));
        at = mempcpy(at, to, strlen(to));
        text = hit + strlen(from);
    }
    strcpy(at, text);
    return result;
}

static int run(int argc, char** argv)
{
    if (argc < 8 || argc - 7 > MOST_ARMS)
    {
        die("run ROUNDS SEED LINKER OUTDIR ARGS-FILE VARIANT:LANES...");
    }
    const uint32_t rounds = (uint32_t)atoi(argv[2]);
    random_state = strtoull(argv[3], 0, 0) * 0x9e3779b97f4a7c15ull + 1;
    static char* lines[MOST_ARGS];
    uint32_t line_count = 0;
    FILE* file = fopen(argv[6], "r");
    char* line = 0;
    size_t room = 0;
    for (ssize_t got; file != 0 && (got = getline(&line, &room, file)) > 0;)
    {
        line[got - 1] = 0;
        lines[line_count++] = strdup(line);
        if (line_count == MOST_ARGS)
        {
            die("too many arguments");
        }
    }
    static char* args[MOST_ARMS][MOST_ARGS + 8];
    static char variants[MOST_ARMS][32];
    static int lanes[MOST_ARMS];
    const uint32_t arms = (uint32_t)argc - 7;
    for (uint32_t a = 0; a < arms; a += 1)
    {
        char tag[16] = { 0 };
        if (sscanf(argv[7 + a], "%15[^:]:%d:%15s", variants[a], &lanes[a], tag) < 2)
        {
            die("an arm is VARIANT:LANES[:TAG]");
        }
        uint32_t n = 0;
        args[a][n++] = argv[4];
        char variant[32];
        strcpy(variant, variants[a]);
        if (tag[0] != 0)
        {
            asprintf(&args[a][0], "%s-%s", argv[4], tag);
            strcat(strcat(variants[a], "-"), tag);
        }
        args[a][n++] = "link-foreign";
        args[a][n++] = "--time";
        if (lanes[a] != 0)
        {
            args[a][n++] = "--lanes";
            asprintf(&args[a][n++], "%d", lanes[a]);
        }
        char* output;
        const char* base = strrchr(argv[6], '/') ? strrchr(argv[6], '/') + 1 : argv[6];
        asprintf(&output, "%s/%s-%s-%d.out", argv[5], base, variants[a], lanes[a]);
        for (uint32_t i = 0; i < line_count; i += 1)
        {
            args[a][n++] = replace(replace(lines[i], "VARIANT", variant), "OUTPUT", output);
        }
    }
    char report[256];
    snprintf(report, sizeof(report), "%s/report.txt", argv[5]);
    const int fd = open(report, O_RDWR | O_CREAT | O_TRUNC, 0600);
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, fd, 1);
    posix_spawn_file_actions_adddup2(&actions, fd, 2);
    uint32_t order[MOST_ARMS];
    for (uint32_t a = 0; a < arms; a += 1)
    {
        order[a] = a;
    }
    for (uint32_t round = 0; round < rounds + 2; round += 1)
    {
        for (uint32_t i = arms; i > 1; i -= 1)
        {
            const uint32_t j = random_below(i);
            const uint32_t t = order[i - 1];
            order[i - 1] = order[j];
            order[j] = t;
        }
        for (uint32_t i = 0; i < arms; i += 1)
        {
            const uint32_t a = order[i];
            ftruncate(fd, 0);
            lseek(fd, 0, SEEK_SET);
            pid_t child;
            int status = -1;
            const uint64_t begin = now();
            if (posix_spawn(&child, args[a][0], &actions, 0, args[a], environ) != 0 || waitpid(child, &status, 0) != child)
            {
                die("spawn");
            }
            const uint64_t taken = now() - begin;
            char text[4096] = { 0 };
            pread(fd, text, sizeof(text) - 1, 0);
            double inside = 0;
            unsigned ran = 0;
            const char* said = strstr(text, "link-foreign: ");
            if (status != 0 || said == 0 || sscanf(said, "link-foreign: %lf ms on %u lane", &inside, &ran) != 2)
            {
                fprintf(stderr, "%s", text);
                die("a link failed");
            }
            if (round >= 2)
            {
                printf("%u\t%s\t%d\t%lu\t%.3f\t%u\n", round - 2, variants[a], lanes[a], taken, inside, ran);
            }
        }
    }
    return 0;
}

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return x < y ? -1 : x > y;
}

static double median(const double* values, uint32_t n)
{
    static double sorted[MOST_ROUNDS];
    memcpy(sorted, values, n * sizeof(double));
    qsort(sorted, n, sizeof(double), compare);
    return n % 2 ? sorted[n / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2;
}

static int table(int argc, char** argv, bool gate)
{
    // value[measure][arm][round]: measure 0 the process's wall ms, 1 --time's.
    static double value[2][MOST_ARMS][MOST_ROUNDS];
    static uint32_t counts[MOST_ARMS];
    static unsigned ran[MOST_ARMS];
    static char variants[MOST_ARMS][32];
    static int lanes[MOST_ARMS];
    uint32_t arms = 0;
    uint32_t base_round = 0;
    for (int f = 2; f < argc; f += 1)
    {
        FILE* file = fopen(argv[f], "r");
        uint32_t round;
        uint32_t most = 0;
        char variant[32];
        int asked;
        uint64_t wall;
        double inside;
        unsigned on;
        while (file != 0 && fscanf(file, "%u %31s %d %lu %lf %u", &round, variant, &asked, &wall, &inside, &on) == 6)
        {
            uint32_t a = 0;
            for (; a < arms && (strcmp(variants[a], variant) != 0 || lanes[a] != asked); a += 1)
            {
            }
            if (a == arms)
            {
                strcpy(variants[a], variant);
                lanes[a] = asked;
                arms += 1;
            }
            value[0][a][base_round + round] = (double)wall / 1e6;
            value[1][a][base_round + round] = inside;
            counts[a] += 1;
            ran[a] = on;
            most = round + 1 > most ? round + 1 : most;
        }
        base_round += most;
    }
    printf("variant\tlanes\tran\tlinks\tprocess ms\tvs default\t95%% low\t95%% high\t--time ms\tvs default\t95%% low\t95%% high\n");
    static const char* const order[] = { "none", "zl", "zs", "none-head", "zl-head", "zs-head" };
    static const char* const against[] = { "none", "zl", "zs", "none-main", "zl-main", "zs-main" };
    for (uint32_t v = gate ? 3 : 0; v < (gate ? 6 : 3); v += 1)
    {
        for (int l = 0; l <= 16; l += 1)
        {
            uint32_t a = 0;
            uint32_t d = 0;
            for (; a < arms && (strcmp(variants[a], order[v]) != 0 || lanes[a] != l); a += 1)
            {
            }
            for (; d < arms && (strcmp(variants[d], against[v]) != 0 || lanes[d] != (gate ? l : 0)); d += 1)
            {
            }
            if (a == arms || d == arms)
            {
                continue;
            }
            printf("%s\t%s", order[v], l == 0 ? "default" : "");
            l != 0 ? printf("%d", l) : 0;
            if (gate)
            {
                printf("\t%u->%u\t%u", ran[d], ran[a], counts[a]);
            }
            else
            {
                printf("\t%u\t%u", ran[a], counts[a]);
            }
            for (uint32_t m = 0; m < 2; m += 1)
            {
                static double ratio[MOST_ROUNDS];
                static double drawn[MOST_ROUNDS];
                static double medians[2000];
                const uint32_t n = counts[a];
                for (uint32_t i = 0; i < n; i += 1)
                {
                    ratio[i] = value[m][a][i] / value[m][d][i];
                }
                for (uint32_t b = 0; b < 2000; b += 1)
                {
                    for (uint32_t i = 0; i < n; i += 1)
                    {
                        drawn[i] = ratio[random_below(n)];
                    }
                    medians[b] = median(drawn, n);
                }
                qsort(medians, 2000, sizeof(double), compare);
                if (gate)
                {
                    printf("\t%.3f->", median(value[m][d], n));
                }
                printf("%s%.3f\t%+.2f%%\t%+.2f%%\t%+.2f%%", gate ? "" : "\t", median(value[m][a], n), (median(ratio, n) - 1) * 100, (medians[50] - 1) * 100, (medians[1949] - 1) * 100);
            }
            printf("\n");
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        die("run or table");
    }
    return strcmp(argv[1], "run") == 0 ? run(argc, argv) : table(argc, argv, strcmp(argv[1], "gate") == 0);
}
