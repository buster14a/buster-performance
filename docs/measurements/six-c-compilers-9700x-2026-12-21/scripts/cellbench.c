// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// cellbench: pin to one CPU, run a plan's compiler cells in rotated order, and record wall time, wait4
// rusage and, in --perf mode, perf_event_open cycles/instructions for every fresh process.
//
// PLAN is a tab-separated file with a header:
//   group row compiler mode tu_total tu_run source_bytes_total source_bytes_run workdir commands_file outputs_file
// commands_file has one command per line; each line is tab-separated argv.  In timing mode every command is
// launched with posix_spawn and its wall time runs from the release to wait4's return; a multi-command cell
// (fresh process per TU) reports the sum of its commands' walls in wall_ns and the first release to last
// wait4 in span_ns.  In --perf mode a child blocks on a pipe before exec, the parent opens inherited
// enable_on_exec cycle/instruction events on it, releases it, waits and reads the counters.  Counters are
// independent of the timing pass, whose regions never open perf events.
//
//   cellbench --plan PLAN --out RAW --rounds N --warmups W [--cpu C] [--perf]

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/perf_event.h>
#include <sched.h>
#include <spawn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char** environ;

#define CB_MAX_FIELDS 11
#define CB_MAX_ARGS 8192
#define CB_MAX_LINE 1048576

typedef struct Command Command;
struct Command
{
    char** argv;
    uint32_t argc;
};

typedef struct Cell Cell;
struct Cell
{
    char group[64];
    char row[64];
    char compiler[64];
    char mode[16];
    uint64_t tu_total;
    uint64_t tu_run;
    uint64_t source_bytes_total;
    uint64_t source_bytes_run;
    char workdir[4096];
    char commands_file[4096];
    char outputs_file[4096];
    Command* commands;
    uint32_t command_count;
    uint32_t group_index;
    uint32_t arm_index;
};

typedef struct Group Group;
struct Group
{
    char key[160];
    uint32_t* cells;
    uint32_t count;
};

typedef struct RunResult RunResult;
struct RunResult
{
    int status;
    uint64_t wall_ns;
    uint64_t span_ns;
    uint64_t user_us;
    uint64_t sys_us;
    uint64_t maxrss_kb;
    uint64_t minflt;
    uint64_t majflt;
    uint64_t cycles;
    uint64_t instructions;
};

static uint64_t cb_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static uint32_t cb_split_tabs(char* line, char** fields, uint32_t max_fields)
{
    uint32_t count = 0u;
    char* cursor = line;
    while (count < max_fields)
    {
        fields[count++] = cursor;
        char* tab = strchr(cursor, '\t');
        if (tab == NULL)
        {
            break;
        }
        *tab = '\0';
        cursor = tab + 1;
    }
    return count;
}

static void cb_append_arg(Command* command, char* text)
{
    if (command->argc + 1u >= CB_MAX_ARGS)
    {
        fprintf(stderr, "cellbench: too many argv entries in one command\n");
        exit(1);
    }
    command->argv[command->argc++] = strdup(text);
    command->argv[command->argc] = NULL;
}

static void cb_load_commands(Cell* cell)
{
    FILE* file = fopen(cell->commands_file, "r");
    char* line = malloc(CB_MAX_LINE);
    if (file == NULL || line == NULL)
    {
        fprintf(stderr, "cellbench: cannot read %s: %s\n", cell->commands_file, strerror(errno));
        exit(1);
    }
    uint32_t capacity = 4u;
    cell->commands = calloc(capacity, sizeof(Command));
    while (fgets(line, (int)CB_MAX_LINE, file) != NULL)
    {
        size_t length = strlen(line);
        while (length > 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
        {
            line[--length] = '\0';
        }
        if (length == 0u || line[0] == '#')
        {
            continue;
        }
        if (cell->command_count == capacity)
        {
            capacity *= 2u;
            cell->commands = realloc(cell->commands, capacity * sizeof(Command));
        }
        Command* command = &cell->commands[cell->command_count++];
        memset(command, 0, sizeof(*command));
        command->argv = calloc(CB_MAX_ARGS, sizeof(char*));
        char* cursor = line;
        for (;;)
        {
            char* tab = strchr(cursor, '\t');
            if (tab != NULL)
            {
                *tab = '\0';
            }
            cb_append_arg(command, cursor);
            if (tab == NULL)
            {
                break;
            }
            cursor = tab + 1;
        }
    }
    fclose(file);
    free(line);
    if (cell->command_count == 0u)
    {
        fprintf(stderr, "cellbench: empty command file %s\n", cell->commands_file);
        exit(1);
    }
}

static Cell* cb_load_plan(const char* path, uint32_t* cell_count_out, Group** groups_out, uint32_t* group_count_out)
{
    FILE* file = fopen(path, "r");
    char* line = malloc(CB_MAX_LINE);
    if (file == NULL || line == NULL)
    {
        fprintf(stderr, "cellbench: cannot read plan %s: %s\n", path, strerror(errno));
        exit(1);
    }
    uint32_t cell_capacity = 16u;
    Cell* cells = calloc(cell_capacity, sizeof(Cell));
    uint32_t cell_count = 0u;
    uint32_t group_capacity = 8u;
    Group* groups = calloc(group_capacity, sizeof(Group));
    uint32_t group_count = 0u;
    bool header = true;
    while (fgets(line, (int)CB_MAX_LINE, file) != NULL)
    {
        size_t length = strlen(line);
        while (length > 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
        {
            line[--length] = '\0';
        }
        if (length == 0u || line[0] == '#')
        {
            continue;
        }
        if (header)
        {
            header = false;
            continue;
        }
        char* fields[CB_MAX_FIELDS];
        if (cb_split_tabs(line, fields, CB_MAX_FIELDS) != CB_MAX_FIELDS)
        {
            fprintf(stderr, "cellbench: malformed plan line\n");
            exit(1);
        }
        if (cell_count == cell_capacity)
        {
            cell_capacity *= 2u;
            cells = realloc(cells, cell_capacity * sizeof(Cell));
        }
        Cell* cell = &cells[cell_count];
        memset(cell, 0, sizeof(*cell));
        snprintf(cell->group, sizeof(cell->group), "%s", fields[0]);
        snprintf(cell->row, sizeof(cell->row), "%s", fields[1]);
        snprintf(cell->compiler, sizeof(cell->compiler), "%s", fields[2]);
        snprintf(cell->mode, sizeof(cell->mode), "%s", fields[3]);
        cell->tu_total = strtoull(fields[4], NULL, 10);
        cell->tu_run = strtoull(fields[5], NULL, 10);
        cell->source_bytes_total = strtoull(fields[6], NULL, 10);
        cell->source_bytes_run = strtoull(fields[7], NULL, 10);
        snprintf(cell->workdir, sizeof(cell->workdir), "%s", fields[8]);
        snprintf(cell->commands_file, sizeof(cell->commands_file), "%s", fields[9]);
        snprintf(cell->outputs_file, sizeof(cell->outputs_file), "%s", fields[10]);
        cb_load_commands(cell);
        char key[160];
        snprintf(key, sizeof(key), "%s/%s/%s", cell->group, cell->row, cell->mode);
        uint32_t group_index = group_count;
        for (uint32_t i = 0u; i < group_count; i += 1u)
        {
            if (strcmp(groups[i].key, key) == 0)
            {
                group_index = i;
                break;
            }
        }
        if (group_index == group_count)
        {
            if (group_count == group_capacity)
            {
                group_capacity *= 2u;
                groups = realloc(groups, group_capacity * sizeof(Group));
            }
            memset(&groups[group_count], 0, sizeof(groups[group_count]));
            snprintf(groups[group_count].key, sizeof(groups[group_count].key), "%s", key);
            groups[group_count].cells = calloc(16u, sizeof(uint32_t));
            group_count += 1u;
        }
        Group* group = &groups[group_index];
        group->cells = realloc(group->cells, (group->count + 1u) * sizeof(uint32_t));
        cell->group_index = group_index;
        cell->arm_index = group->count;
        group->cells[group->count++] = cell_count;
        cell_count += 1u;
    }
    fclose(file);
    free(line);
    *cell_count_out = cell_count;
    *groups_out = groups;
    *group_count_out = group_count;
    return cells;
}

static int cb_add_perf_event(pid_t pid, uint32_t type, uint64_t config)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.size = sizeof(attr);
    attr.type = type;
    attr.config = config;
    attr.enable_on_exec = 1;
    attr.inherit = 1;
    attr.exclude_hv = 1;
    return (int)syscall(SYS_perf_event_open, &attr, pid, -1, -1, 0);
}

static RunResult cb_run_timing_cell(const Cell* cell)
{
    RunResult result;
    memset(&result, 0, sizeof(result));
    uint64_t span_start = 0u;
    uint64_t span_end = 0u;
    bool first = true;
    int chdir_status = chdir(cell->workdir);
    if (chdir_status != 0)
    {
        fprintf(stderr, "cellbench: chdir(%s): %s\n", cell->workdir, strerror(errno));
        result.status = 125;
        return result;
    }
    for (uint32_t i = 0u; i < cell->command_count && result.status == 0; i += 1u)
    {
        const Command* command = &cell->commands[i];
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
        posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
        pid_t pid = -1;
        uint64_t begin = cb_now_ns();
        int spawn_status = posix_spawn(&pid, command->argv[0], &actions, NULL, command->argv, environ);
        posix_spawn_file_actions_destroy(&actions);
        int raw_status = 0;
        struct rusage usage;
        memset(&usage, 0, sizeof(usage));
        if (spawn_status != 0)
        {
            fprintf(stderr, "cellbench: posix_spawn(%s): %s\n", command->argv[0], strerror(spawn_status));
            result.status = 126;
        }
        else
        {
            pid_t waited = -1;
            do
            {
                waited = wait4(pid, &raw_status, 0, &usage);
            }
            while (waited < 0 && errno == EINTR);
            if (waited != pid)
            {
                result.status = 127;
            }
        }
        uint64_t end = cb_now_ns();
        if (first)
        {
            span_start = begin;
            first = false;
        }
        span_end = end;
        result.wall_ns += end - begin;
        if (result.status == 0)
        {
            if (WIFEXITED(raw_status))
            {
                result.status = WEXITSTATUS(raw_status);
            }
            else if (WIFSIGNALED(raw_status))
            {
                result.status = 128 + WTERMSIG(raw_status);
            }
            else
            {
                result.status = 124;
            }
        }
        result.user_us += (uint64_t)usage.ru_utime.tv_sec * 1000000u + (uint64_t)usage.ru_utime.tv_usec;
        result.sys_us += (uint64_t)usage.ru_stime.tv_sec * 1000000u + (uint64_t)usage.ru_stime.tv_usec;
        if ((uint64_t)usage.ru_maxrss > result.maxrss_kb)
        {
            result.maxrss_kb = (uint64_t)usage.ru_maxrss;
        }
        result.minflt += (uint64_t)usage.ru_minflt;
        result.majflt += (uint64_t)usage.ru_majflt;
    }
    result.span_ns = span_end >= span_start ? span_end - span_start : 0u;
    return result;
}

static RunResult cb_run_perf_cell(const Cell* cell)
{
    RunResult result;
    memset(&result, 0, sizeof(result));
    result.cycles = 0u;
    result.instructions = 0u;
    bool first = true;
    uint64_t span_start = 0u;
    uint64_t span_end = 0u;
    int chdir_status = chdir(cell->workdir);
    if (chdir_status != 0)
    {
        fprintf(stderr, "cellbench: chdir(%s): %s\n", cell->workdir, strerror(errno));
        result.status = 125;
        return result;
    }
    for (uint32_t i = 0u; i < cell->command_count && result.status == 0; i += 1u)
    {
        const Command* command = &cell->commands[i];
        int sync_pipe[2];
        result.status = pipe(sync_pipe) == 0 ? 0 : 120;
        uint64_t begin = cb_now_ns();
        pid_t child = -1;
        if (result.status == 0)
        {
            child = fork();
            if (child == 0)
            {
                close(sync_pipe[1]);
                char byte = 0;
                ssize_t got = read(sync_pipe[0], &byte, 1);
                close(sync_pipe[0]);
                int null_fd = open("/dev/null", O_WRONLY);
                if (got != 1 || null_fd < 0)
                {
                    _exit(121);
                }
                dup2(null_fd, STDOUT_FILENO);
                dup2(null_fd, STDERR_FILENO);
                if (null_fd > STDERR_FILENO)
                {
                    close(null_fd);
                }
                execvp(command->argv[0], command->argv);
                _exit(127);
            }
            if (child < 0)
            {
                close(sync_pipe[0]);
                close(sync_pipe[1]);
                result.status = 122;
            }
        }
        if (result.status == 0)
        {
            close(sync_pipe[0]);
            int cycles_fd = cb_add_perf_event(child, PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES);
            int insn_fd = cb_add_perf_event(child, PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS);
            char byte = 1;
            ssize_t wrote = write(sync_pipe[1], &byte, 1);
            close(sync_pipe[1]);
            int raw_status = 0;
            struct rusage usage;
            memset(&usage, 0, sizeof(usage));
            pid_t waited = -1;
            if (wrote == 1)
            {
                do
                {
                    waited = wait4(child, &raw_status, 0, &usage);
                }
                while (waited < 0 && errno == EINTR);
            }
            uint64_t cycles = 0u;
            uint64_t instructions = 0u;
            bool ok_cycles = cycles_fd >= 0 && read(cycles_fd, &cycles, sizeof(cycles)) == (ssize_t)sizeof(cycles);
            bool ok_insn = insn_fd >= 0 && read(insn_fd, &instructions, sizeof(instructions)) == (ssize_t)sizeof(instructions);
            if (cycles_fd >= 0)
            {
                close(cycles_fd);
            }
            if (insn_fd >= 0)
            {
                close(insn_fd);
            }
            uint64_t end = cb_now_ns();
            if (first)
            {
                span_start = begin;
                first = false;
            }
            span_end = end;
            result.wall_ns += end - begin;
            if (waited != child)
            {
                result.status = 123;
            }
            else if (WIFEXITED(raw_status))
            {
                result.status = WEXITSTATUS(raw_status);
            }
            else if (WIFSIGNALED(raw_status))
            {
                result.status = 128 + WTERMSIG(raw_status);
            }
            else
            {
                result.status = 124;
            }
            if (!ok_cycles || !ok_insn)
            {
                if (result.status == 0)
                {
                    result.status = 124;
                }
                result.cycles = UINT64_MAX;
                result.instructions = UINT64_MAX;
            }
            else if (result.cycles != UINT64_MAX && result.instructions != UINT64_MAX)
            {
                result.cycles += cycles;
                result.instructions += instructions;
            }
            result.user_us += (uint64_t)usage.ru_utime.tv_sec * 1000000u + (uint64_t)usage.ru_utime.tv_usec;
            result.sys_us += (uint64_t)usage.ru_stime.tv_sec * 1000000u + (uint64_t)usage.ru_stime.tv_usec;
            if ((uint64_t)usage.ru_maxrss > result.maxrss_kb)
            {
                result.maxrss_kb = (uint64_t)usage.ru_maxrss;
            }
            result.minflt += (uint64_t)usage.ru_minflt;
            result.majflt += (uint64_t)usage.ru_majflt;
        }
    }
    if (first)
    {
        result.cycles = 0u;
        result.instructions = 0u;
    }
    result.span_ns = span_end >= span_start ? span_end - span_start : 0u;
    return result;
}

static bool cb_pin_cpu(int cpu)
{
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    int status = sched_setaffinity(0, sizeof(set), &set);
    if (status != 0)
    {
        fprintf(stderr, "cellbench: sched_setaffinity(cpu %d): %s\n", cpu, strerror(errno));
    }
    else
    {
        char path[128];
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/topology/thread_siblings_list", cpu);
        FILE* file = fopen(path, "r");
        if (file != NULL)
        {
            char line[128];
            if (fgets(line, sizeof(line), file) != NULL)
            {
                size_t length = strlen(line);
                while (length > 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
                {
                    line[--length] = '\0';
                }
                fprintf(stderr, "cellbench: pinned cpu %d, thread_siblings_list=%s\n", cpu, line);
            }
            fclose(file);
        }
    }
    return status == 0;
}

int main(int argc, char** argv)
{
    const char* plan_path = "plan.tsv";
    const char* out_path = NULL;
    int cpu = 2;
    uint32_t rounds = 5u;
    uint32_t warmups = 1u;
    bool perf = false;
    for (int i = 1; i < argc; i += 1)
    {
        if (strcmp(argv[i], "--plan") == 0 && i + 1 < argc)
        {
            plan_path = argv[++i];
        }
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
        {
            out_path = argv[++i];
        }
        else if (strcmp(argv[i], "--cpu") == 0 && i + 1 < argc)
        {
            cpu = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--rounds") == 0 && i + 1 < argc)
        {
            rounds = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(argv[i], "--warmups") == 0 && i + 1 < argc)
        {
            warmups = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(argv[i], "--perf") == 0)
        {
            perf = true;
        }
        else
        {
            fprintf(stderr, "usage: cellbench --plan PLAN --out RAW [--rounds N] [--warmups W] [--cpu C] [--perf]\n");
            return 2;
        }
    }
    if (!cb_pin_cpu(cpu))
    {
        return 1;
    }
    uint32_t cell_count = 0u;
    Group* groups = NULL;
    uint32_t group_count = 0u;
    Cell* cells = cb_load_plan(plan_path, &cell_count, &groups, &group_count);
    FILE* out = out_path != NULL ? fopen(out_path, "w") : stdout;
    if (out == NULL)
    {
        fprintf(stderr, "cellbench: cannot write %s: %s\n", out_path, strerror(errno));
        return 1;
    }
    fprintf(out,
            "round\twarmup\tgroup\trow\tcompiler\tmode\ttu_total\ttu_run\tsource_bytes_total\tsource_bytes_run\tstatus\t"
            "wall_ns\tspan_ns\tuser_us\tsys_us\tmaxrss_kb\tminflt\tmajflt\tcycles\tinstructions\n");
    int failures = 0;
    uint32_t total_rounds = warmups + rounds;
    for (uint32_t group_index = 0u; group_index < group_count; group_index += 1u)
    {
        const Group* group = &groups[group_index];
        uint32_t n = group->count;
        if (n == 0u)
        {
            continue;
        }
        for (uint32_t round = 0u; round < total_rounds; round += 1u)
        {
            uint32_t offset = round % n;
            bool warmup = round < warmups;
            for (uint32_t pos = 0u; pos < n; pos += 1u)
            {
                uint32_t arm = (pos + offset) % n;
                Cell* cell = &cells[group->cells[arm]];
                RunResult result = perf ? cb_run_perf_cell(cell) : cb_run_timing_cell(cell);
                if (result.status != 0)
                {
                    failures += 1;
                }
                uint64_t cycles = perf ? result.cycles : 0u;
                uint64_t instructions = perf ? result.instructions : 0u;
                fprintf(out,
                        "%u\t%u\t%s\t%s\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64
                        "\t%d\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64
                        "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
                        round + 1u, warmup ? 1u : 0u, cell->group, cell->row, cell->compiler, cell->mode,
                        cell->tu_total, cell->tu_run, cell->source_bytes_total, cell->source_bytes_run, result.status,
                        result.wall_ns, result.span_ns, result.user_us, result.sys_us, result.maxrss_kb, result.minflt,
                        result.majflt, cycles, instructions);
                fflush(out);
            }
        }
    }
    if (out != stdout)
    {
        fclose(out);
    }
    return failures == 0 ? 0 : 1;
}
