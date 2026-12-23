// linkbench: times whole-process link commands, interleaved.
//
// buster#5842's version of linker-comparison-2026-12-06's linkbench: a seeded shuffle of each round's order in place of
// the rotation (which always gives a configuration the same predecessor), a mode that removes the output before each
// link, outside the timed part, and each run's deltas of /proc/vmstat's compaction and huge-page counters.
//
// usage: linkbench LIST WARMUPS ROUNDS PAUSE_MS MAX_SECONDS warm|fresh SEED > results.tsv
//
// LIST holds one configuration per line, fields separated by tabs:
//   NAME <tab> CPU <tab> DIRECTORY <tab> ARGUMENT <tab> ARGUMENT ...
// CPU is "all" (the CPUs this process may use) or one CPU number, which the child inherits: the harness sets its own
// affinity before posix_spawn, so no taskset runs inside the timed region. DIRECTORY is the child's working
// directory. Lines starting with '#' are skipped. The child's standard streams go to /dev/null. An argument holding
// "{AB}" gets 'a' in place of it on a configuration's even-numbered runs (warm-ups included) and 'b' on its odd ones,
// so that a linker that relinks incrementally sees one changed input on every run. One holding "{OUT}" gets the round's
// number modulo 4 (warm-ups included): with it in every output's path, all configurations of a round write over the same
// file. With a file each, one whose pages lie better in memory favours its configuration for the whole series, by up to 6%.
//
// Every round runs each configuration once, in an order shuffled for each round, with PAUSE_MS of sleep before
// each run. WARMUPS rounds come first and are not reported. A round that would start after MAX_SECONDS stops the
// series. Each run's wall time is from just before posix_spawn to wait4's return; the rusage is wait4's (a forking
// linker's child is not in it). One TSV line per timed run: name, round, wall_us, user_us, sys_us, maxrss_kb, minflt,
// majflt, status, then the machine's compact_stall, compact_fail, thp_fault_alloc and thp_fault_fallback over the run.
// A summary of medians goes to stderr. The exit status is 1 if any run exited other than 0.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

#define MAX_CONFIGS 64
#define MAX_ARGUMENTS 4096
#define MAX_ROUNDS 1024

typedef struct Config
{
    char* name;
    int cpu;
    char* directory;
    char** argv;
    double wall_us[MAX_ROUNDS];
    int runs;
    int failures;
    int spawns;
} Config;

static char** substitute(Config* config, int round, char** scratch, char* storage, size_t storage_size)
{
    size_t used = 0;
    int i = 0;
    for (; config->argv[i]; i += 1)
    {
        char* argument = config->argv[i];
        char* token = strstr(argument, "{AB}");
        char* file = strstr(argument, "{OUT}");
        scratch[i] = argument;
        if (token)
        {
            size_t length = strlen(argument);
            if (used + length + 1 <= storage_size)
            {
                char* copy = storage + used;
                size_t prefix = (size_t)(token - argument);
                memcpy(copy, argument, prefix);
                copy[prefix] = (config->spawns & 1) ? 'b' : 'a';
                memcpy(copy + prefix + 1, token + 4, length - prefix - 4 + 1);
                used += length + 1;
                scratch[i] = copy;
            }
        }
        else if (file)
        {
            size_t length = strlen(argument);
            if (used + length + 1 <= storage_size)
            {
                char* copy = storage + used;
                size_t prefix = (size_t)(file - argument);
                memcpy(copy, argument, prefix);
                copy[prefix] = (char)('0' + round % 4);
                memcpy(copy + prefix + 1, file + 5, length - prefix - 5 + 1);
                used += length + 1;
                scratch[i] = copy;
            }
        }
    }
    scratch[i] = 0;
    config->spawns += 1;
    return scratch;
}

static double now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}

static int compare_double(const void* a, const void* b)
{
    double x = *(const double*)a;
    double y = *(const double*)b;
    return (x > y) - (x < y);
}

static double median(const double* values, int count)
{
    double sorted[MAX_ROUNDS];
    memcpy(sorted, values, sizeof(double) * (size_t)count);
    qsort(sorted, (size_t)count, sizeof(double), compare_double);
    double result = 0;
    if (count > 0)
    {
        result = (count & 1) ? sorted[count / 2] : (sorted[count / 2 - 1] + sorted[count / 2]) / 2;
    }
    return result;
}

static char* read_file(const char* path)
{
    FILE* file = fopen(path, "rb");
    char* text = 0;
    if (file)
    {
        fseek(file, 0, SEEK_END);
        long size = ftell(file);
        fseek(file, 0, SEEK_SET);
        text = malloc((size_t)size + 1);
        size_t got = fread(text, 1, (size_t)size, file);
        text[got] = 0;
        fclose(file);
    }
    return text;
}

static int parse_list(char* text, Config* configs)
{
    int count = 0;
    char* line_save = 0;
    for (char* line = strtok_r(text, "\n", &line_save); line && count < MAX_CONFIGS; line = strtok_r(0, "\n", &line_save))
    {
        if (line[0] != '#' && line[0] != 0)
        {
            char* fields[MAX_ARGUMENTS + 3];
            int field_count = 0;
            char* field_save = 0;
            for (char* field = strtok_r(line, "\t", &field_save); field && field_count < MAX_ARGUMENTS + 3; field = strtok_r(0, "\t", &field_save))
            {
                fields[field_count] = field;
                field_count += 1;
            }
            if (field_count >= 4)
            {
                Config* config = &configs[count];
                memset(config, 0, sizeof(*config));
                config->name = fields[0];
                config->cpu = strcmp(fields[1], "all") == 0 ? -1 : atoi(fields[1]);
                config->directory = fields[2];
                config->argv = calloc((size_t)field_count, sizeof(char*));
                for (int i = 3; i < field_count; i += 1)
                {
                    config->argv[i - 3] = fields[i];
                }
                count += 1;
            }
        }
    }
    return count;
}

#define COUNTERS 4
static void read_vmstat(long* values)
{
    static const char* names[COUNTERS] = { "\ncompact_stall ", "\ncompact_fail ", "\nthp_fault_alloc ", "\nthp_fault_fallback " };
    static char text[1 << 16];
    int file = open("/proc/vmstat", O_RDONLY | O_CLOEXEC);
    size_t used = 0;
    ssize_t got = 1;
    while (file >= 0 && got > 0 && used < sizeof(text) - 1)
    {
        got = read(file, text + used, sizeof(text) - 1 - used);
        used += got > 0 ? (size_t)got : 0;
    }
    text[used] = 0;
    if (file >= 0)
    {
        close(file);
    }
    for (int i = 0; i < COUNTERS; i += 1)
    {
        char* at = strstr(text, names[i]);
        values[i] = at ? atol(at + strlen(names[i])) : -1;
    }
}

static const char* output_path(char** argv)
{
    const char* path = 0;
    for (int i = 0; argv[i] && argv[i + 1]; i += 1)
    {
        if (strcmp(argv[i], "-o") == 0)
        {
            path = argv[i + 1];
        }
    }
    return path;
}

static uint64_t next_random(uint64_t* state)
{
    *state += 0x9e3779b97f4a7c15u;
    uint64_t z = *state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9u;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebu;
    return z ^ (z >> 31);
}

static void sleep_ms(int ms)
{
    struct timespec t = { ms / 1000, (long)(ms % 1000) * 1000000L };
    while (nanosleep(&t, &t) != 0 && errno == EINTR)
    {
    }
}

int main(int argc, char** argv)
{
    int status = 0;
    if (argc != 8 || (strcmp(argv[6], "warm") != 0 && strcmp(argv[6], "fresh") != 0))
    {
        fprintf(stderr, "usage: linkbench LIST WARMUPS ROUNDS PAUSE_MS MAX_SECONDS warm|fresh SEED\n");
        status = 2;
    }
    char* text = status == 0 ? read_file(argv[1]) : 0;
    if (status == 0 && !text)
    {
        fprintf(stderr, "linkbench: cannot read %s\n", argv[1]);
        status = 2;
    }
    static Config configs[MAX_CONFIGS];
    int count = text ? parse_list(text, configs) : 0;
    if (status == 0)
    {
        int warmups = atoi(argv[2]);
        int rounds = atoi(argv[3]);
        int pause_ms = atoi(argv[4]);
        double max_us = atof(argv[5]) * 1e6;
        int fresh = strcmp(argv[6], "fresh") == 0;
        uint64_t random_state = strtoull(argv[7], 0, 10);
        int order[MAX_CONFIGS];
        if (rounds > MAX_ROUNDS)
        {
            rounds = MAX_ROUNDS;
        }
        cpu_set_t all;
        sched_getaffinity(0, sizeof(all), &all);
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addopen(&actions, 0, "/dev/null", O_RDONLY, 0);
        posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
        posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
        double start_us = now_us();
        printf("name\tround\twall_us\tuser_us\tsys_us\tmaxrss_kb\tminflt\tmajflt\tstatus\tcompact_stall\tcompact_fail\tthp_alloc\tthp_fallback\n");
        for (int round = -warmups; round < rounds && now_us() - start_us < max_us; round += 1)
        {
            for (int k = 0; k < count; k += 1)
            {
                order[k] = k;
            }
            for (int k = count - 1; k > 0; k -= 1)
            {
                int other = (int)(next_random(&random_state) % (uint64_t)(k + 1));
                int kept = order[k];
                order[k] = order[other];
                order[other] = kept;
            }
            for (int k = 0; k < count; k += 1)
            {
                int index = order[k];
                Config* config = &configs[index];
                if (config->cpu >= 0)
                {
                    cpu_set_t one;
                    CPU_ZERO(&one);
                    CPU_SET(config->cpu, &one);
                    sched_setaffinity(0, sizeof(one), &one);
                }
                else
                {
                    sched_setaffinity(0, sizeof(all), &all);
                }
                if (chdir(config->directory) != 0)
                {
                    fprintf(stderr, "linkbench: cannot enter %s\n", config->directory);
                }
                static char* scratch[MAX_ARGUMENTS + 1];
                static char storage[1 << 20];
                char** child_argv = substitute(config, round + warmups, scratch, storage, sizeof(storage));
                if (fresh && output_path(child_argv))
                {
                    unlink(output_path(child_argv));
                }
                sleep_ms(pause_ms);
                long before[COUNTERS];
                long after[COUNTERS];
                read_vmstat(before);
                pid_t pid = 0;
                double begin = now_us();
                int spawned = posix_spawn(&pid, child_argv[0], &actions, 0, child_argv, environ);
                int wait_status = 0;
                struct rusage usage;
                memset(&usage, 0, sizeof(usage));
                if (spawned == 0)
                {
                    wait4(pid, &wait_status, 0, &usage);
                }
                double end = now_us();
                read_vmstat(after);
                int code = spawned != 0 ? 1000 + spawned : WIFEXITED(wait_status) ? WEXITSTATUS(wait_status) : 128 + WTERMSIG(wait_status);
                if (round >= 0)
                {
                    double wall = end - begin;
                    config->wall_us[config->runs] = wall;
                    config->runs += 1;
                    config->failures += code != 0;
                    printf("%s\t%d\t%.1f\t%.1f\t%.1f\t%ld\t%ld\t%ld\t%d\t%ld\t%ld\t%ld\t%ld\n", config->name, round, wall,
                           (double)usage.ru_utime.tv_sec * 1e6 + (double)usage.ru_utime.tv_usec,
                           (double)usage.ru_stime.tv_sec * 1e6 + (double)usage.ru_stime.tv_usec,
                           usage.ru_maxrss, usage.ru_minflt, usage.ru_majflt, code, after[0] - before[0],
                           after[1] - before[1], after[2] - before[2], after[3] - before[3]);
                }
                if (code != 0)
                {
                    status = 1;
                }
            }
        }
        sched_setaffinity(0, sizeof(all), &all);
        fflush(stdout);
        for (int k = 0; k < count; k += 1)
        {
            fprintf(stderr, "%-40s runs %3d failures %3d median %12.1f us\n", configs[k].name, configs[k].runs,
                    configs[k].failures, median(configs[k].wall_us, configs[k].runs));
        }
    }
    return status;
}
