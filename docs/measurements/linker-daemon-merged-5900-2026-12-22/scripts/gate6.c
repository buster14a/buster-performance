// gate: buster#5846's steps.c, but each round's order is a new shuffle (buster#5897).
//
// usage: steps LIST WARMUPS ROUNDS RAW.tsv > SUMMARY.tsv
//
// LIST holds one configuration a line, fields separated by tabs: NAME CPU ENV ARGUMENT... CPU is "all" or one CPU
// number, which the child inherits from the harness's own affinity, set before posix_spawn. ENV is one NAME=VALUE or
// "-". Every round runs each configuration once, in a shuffled order. An argument that
// starts with "@" is an output's directory: the run that comes Nth in a round writes DIRECTORY/N, so that no
// configuration keeps an output file of its own, whose pages' places would be in all its times. A run's wall time is from just
// before posix_spawn to wait4's return; its phases are read from its standard error: "link-foreign: T ms", then lines
// of "  STAGE T ms KEY T KEY T ...", kept as STAGE and STAGE.KEY (up to a '|'). RAW.tsv gets every value of every
// timed run; the summary, a line a configuration and key: median, minimum, maximum, runs. Exits 1 if any run failed.
#define _GNU_SOURCE
#include <fcntl.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CONFIGS 16
#define KEYS 96
#define ROUNDS 1024
#define ARGUMENTS 4096

typedef struct Config Config;
struct Config
{
    char* name;
    int cpu;
    char* env;
    char* argv[ARGUMENTS];
    char* output;
    int output_at;
    double values[KEYS][ROUNDS];
    int counts[KEYS];
};

static char* keys[KEYS];
static int key_count;
extern char** environ;

static int key_index(const char* name)
{
    int found = 0;
    while (found < key_count && strcmp(keys[found], name) != 0)
    {
        found += 1;
    }
    if (found == key_count)
    {
        if (key_count == KEYS)
        {
            fprintf(stderr, "steps: too many keys\n");
            exit(2);
        }
        keys[key_count] = strdup(name);
        key_count += 1;
    }
    return found;
}

static void record(Config* config, const char* name, double value, int round, FILE* raw)
{
    if (round >= 0)
    {
        const int key = key_index(name);
        config->values[key][config->counts[key]] = value;
        config->counts[key] += 1;
        fprintf(raw, "%s\t%d\t%s\t%.6f\n", config->name, round, name, value);
    }
}

static int compare(const void* a, const void* b)
{
    const double x = *(const double*)a;
    const double y = *(const double*)b;
    return x < y ? -1 : x > y;
}

static void parse(Config* config, char* text, int round, FILE* raw)
{
    char* lines = 0;
    for (char* line = strtok_r(text, "\n", &lines); line != 0; line = strtok_r(0, "\n", &lines))
    {
        char stage[64];
        char name[160];
        double value = 0;
        int used = 0;
        if (sscanf(line, "link-foreign: %lf ms", &value) == 1)
        {
            record(config, "link", value, round, raw);
        }
        else if (line[0] == ' ' && sscanf(line, " %63s %lf ms%n", stage, &value, &used) == 2 && used != 0)
        {
            record(config, stage, value, round, raw);
            char* bar = strchr(line + used, '|');
            if (bar != 0)
            {
                *bar = 0;
            }
            char* words = 0;
            char* key = strtok_r(line + used, " ", &words);
            while (key != 0)
            {
                char* number = strtok_r(0, " ", &words);
                char* end = 0;
                const double phase = number != 0 ? strtod(number, &end) : 0;
                if (number != 0 && end != number && *end == 0 && strchr(number, '.') != 0)
                {
                    snprintf(name, sizeof(name), "%s.%s", stage, key);
                    record(config, name, phase, round, raw);
                    number = strtok_r(0, " ", &words);
                }
                key = number;
            }
        }
    }
}

static bool run(Config* config, const cpu_set_t* all, int round, int slot, FILE* raw)
{
    static char output[4096];
    for (int i = 0; i < ARGUMENTS && config->argv[i] != 0; i += 1)
    {
        if (config->argv[i][0] == '@')
        {
            config->output = config->argv[i] + 1;
            config->output_at = i;
        }
    }
    if (config->output != 0)
    {
        snprintf(output, sizeof(output), "%s/%d", config->output, slot);
        config->argv[config->output_at] = output;
    }
    static char text[1 << 16];
    cpu_set_t set = *all;
    if (config->cpu >= 0)
    {
        CPU_ZERO(&set);
        CPU_SET(config->cpu, &set);
    }
    sched_setaffinity(0, sizeof(set), &set);
    int ends[2];
    if (pipe2(ends, O_CLOEXEC) != 0)
    {
        perror("pipe2");
        exit(2);
    }
    char* env[512];
    int count = 0;
    for (; environ[count] != 0 && count < 500; count += 1)
    {
        env[count] = environ[count];
    }
    if (strcmp(config->env, "-") != 0)
    {
        env[count] = config->env;
        count += 1;
    }
    env[count] = 0;
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_adddup2(&actions, ends[1], 2);
    struct timespec begin;
    struct timespec end;
    pid_t pid = 0;
    clock_gettime(CLOCK_MONOTONIC, &begin);
    const int spawned = posix_spawn(&pid, config->argv[0], &actions, 0, config->argv, env);
    close(ends[1]);
    if (config->cpu >= 0)
    {
        // Wait on another core: a one-lane link leaves its memory to a helper process, which on this CPU would run
        // before this process does, and its 3 ms would be in the wall time of some runs.
        cpu_set_t others = *all;
        CPU_CLR(config->cpu, &others);
        CPU_CLR((config->cpu + 8) % 16, &others);
        sched_setaffinity(0, sizeof(others), &others);
    }
    size_t length = 0;
    ssize_t got = spawned == 0 ? 1 : 0;
    while (got > 0)
    {
        got = read(ends[0], text + length, sizeof(text) - 1 - length);
        length += got > 0 ? (size_t)got : 0;
    }
    text[length] = 0;
    close(ends[0]);
    int status = -1;
    struct rusage usage = { 0 };
    if (spawned == 0)
    {
        wait4(pid, &status, 0, &usage);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    posix_spawn_file_actions_destroy(&actions);
    const bool ok = spawned == 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (ok)
    {
        record(config, "wall", (double)(end.tv_sec - begin.tv_sec) * 1e3 + (double)(end.tv_nsec - begin.tv_nsec) / 1e6, round, raw);
        record(config, "user", (double)usage.ru_utime.tv_sec * 1e3 + (double)usage.ru_utime.tv_usec / 1e3, round, raw);
        record(config, "sys", (double)usage.ru_stime.tv_sec * 1e3 + (double)usage.ru_stime.tv_usec / 1e3, round, raw);
        record(config, "minflt", (double)usage.ru_minflt, round, raw);
        parse(config, text, round, raw);
    }
    else
    {
        fprintf(stderr, "steps: %s failed (spawn %d, status %d): %s\n", config->name, spawned, status, text);
    }
    return ok;
}

int main(int argc, char** argv)
{
    static Config configs[CONFIGS];
    static char line[1 << 20];
    if (argc != 5)
    {
        fprintf(stderr, "usage: steps LIST WARMUPS ROUNDS RAW.tsv\n");
        return 2;
    }
    const int warmups = atoi(argv[2]);
    const int rounds = atoi(argv[3]);
    FILE* list = fopen(argv[1], "r");
    FILE* raw = fopen(argv[4], "w");
    int count = 0;
    if (list == 0 || raw == 0 || rounds > ROUNDS)
    {
        perror("steps");
        return 2;
    }
    while (fgets(line, sizeof(line), list) != 0)
    {
        line[strcspn(line, "\n")] = 0;
        if (line[0] != 0 && line[0] != '#')
        {
            char* fields = 0;
            char* copy = strdup(line);
            Config* config = &configs[count];
            config->name = strtok_r(copy, "\t", &fields);
            const char* cpu = strtok_r(0, "\t", &fields);
            config->env = strtok_r(0, "\t", &fields);
            config->cpu = strcmp(cpu, "all") == 0 ? -1 : atoi(cpu);
            int arguments = 0;
            for (char* word = strtok_r(0, "\t", &fields); word != 0; word = strtok_r(0, "\t", &fields))
            {
                config->argv[arguments] = word;
                arguments += 1;
            }
            count += 1;
        }
    }
    cpu_set_t all;
    sched_getaffinity(0, sizeof(all), &all);
    bool ok = count != 0;
    uint64_t seed = 0x9e3779b97f4a7c15ull ^ (uint64_t)time(0);
    for (int round = -warmups; ok && round < rounds; round += 1)
    {
        int order[CONFIGS];
        for (int i = 0; i < count; i += 1)
        {
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 17;
            const int j = (int)(seed % (uint64_t)(i + 1));
            order[i] = order[j];
            order[j] = i;
        }
        for (int i = 0; ok && i < count; i += 1)
        {
            usleep(5000);
            ok = run(&configs[order[i]], &all, round, i, raw);
        }
    }
    printf("config\tkey\tmedian\tmin\tmax\truns\n");
    for (int i = 0; ok && i < count; i += 1)
    {
        for (int key = 0; key < key_count; key += 1)
        {
            const int runs = configs[i].counts[key];
            if (runs != 0)
            {
                double* values = configs[i].values[key];
                qsort(values, (size_t)runs, sizeof(double), compare);
                const double median = runs % 2 != 0 ? values[runs / 2] : (values[runs / 2 - 1] + values[runs / 2]) / 2;
                printf("%s\t%s\t%.4f\t%.4f\t%.4f\t%d\n", configs[i].name, keys[key], median, values[0], values[runs - 1], runs);
            }
        }
    }
    fclose(raw);
    return ok ? 0 : 1;
}
