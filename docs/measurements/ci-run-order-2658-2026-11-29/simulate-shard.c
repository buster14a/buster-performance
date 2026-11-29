// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Replays a hosted shard's commands from its job log (buster#2658): each command's heading line, `TITLE: passed in W s,
// C s of CPU, P MiB peak`, gives its wall time W, its CPUs (the title's `[N CPUs]`, at most 4) and its peak. The
// commands are simulated on a runner of 4 CPUs and 15,982 MiB, as parallel_run admits them (a command starts once the
// running ones leave it its CPUs and 90% of the memory by their peaks; one that doesn't fit yet holds back the ones
// after it), in two orders: the log's (the list's, as the runner ran them before the run order) and the run order
// (test_deal_run_order: the widest first, then the longest, then the list's order). It prints, per log, the item, the
// commands, the step's own time (the runner's summary), the list order's simulated time (which should equal it), the
// run order's, and the bound: the longest command, or the commands' wall times their CPUs over 4.
//
//   cc -std=c17 -O2 -Wall -Wextra -Werror simulate-shard.c -o simulate-shard && ./simulate-shard LOG...
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIMULATE_COMMANDS 1024
#define SIMULATE_CPUS 4u
#define SIMULATE_BUDGET (15982.0 * 0.9)

typedef struct Command Command;
struct Command
{
    double wall;
    unsigned held;
    double peak;
};

static unsigned held_of(const char* title, size_t length)
{
    unsigned cpus = 1;
    if (length > 6 && title[length - 1] == ']')
    {
        size_t open = length;
        while (open > 0 && title[open - 1] != '[')
        {
            open -= 1;
        }
        unsigned value = 0;
        if (open > 0 && sscanf(title + open, "%u CPU", &value) == 1 && value > 0)
        {
            cpus = value;
        }
    }
    return cpus < SIMULATE_CPUS ? cpus : SIMULATE_CPUS;
}

// The runner's admission, in `order` (indices into `commands`).
static double simulate(const Command* commands, const unsigned* order, unsigned count)
{
    double ends[SIMULATE_CPUS];
    unsigned holds[SIMULATE_CPUS];
    double memories[SIMULATE_CPUS];
    unsigned running = 0;
    unsigned free_cpus = SIMULATE_CPUS;
    double used = 0;
    double now = 0;
    unsigned next = 0;
    while (next < count || running != 0)
    {
        const Command* command = next < count ? &commands[order[next]] : NULL;
        const bool memory = command != NULL && (running == 0 || (used <= SIMULATE_BUDGET && command->peak <= SIMULATE_BUDGET - used));
        if (command != NULL && command->held <= free_cpus && memory)
        {
            ends[running] = now + command->wall;
            holds[running] = command->held;
            memories[running] = command->peak;
            running += 1;
            free_cpus -= command->held;
            used += command->peak;
            next += 1;
        }
        else
        {
            double earliest = ends[0];
            for (unsigned i = 1; i < running; i += 1)
            {
                earliest = ends[i] < earliest ? ends[i] : earliest;
            }
            now = earliest;
            unsigned kept = 0;
            for (unsigned i = 0; i < running; i += 1)
            {
                if (ends[i] == earliest)
                {
                    free_cpus += holds[i];
                    used -= memories[i];
                }
                else
                {
                    ends[kept] = ends[i];
                    holds[kept] = holds[i];
                    memories[kept] = memories[i];
                    kept += 1;
                }
            }
            running = kept;
        }
    }
    return now;
}

int main(int argc, char** argv)
{
    static Command commands[SIMULATE_COMMANDS];
    static unsigned listed[SIMULATE_COMMANDS];
    static unsigned run[SIMULATE_COMMANDS];
    int status = 0;
    printf("log\titem\tcommands\tstep_s\tlist_order_s\trun_order_s\tbound_s\n");
    for (int a = 1; a < argc; a += 1)
    {
        FILE* file = fopen(argv[a], "r");
        unsigned count = 0;
        char item[64] = "-";
        double step = 0;
        char* line = NULL;
        size_t capacity = 0;
        while (file != NULL && getline(&line, &capacity, file) > 0)
        {
            const char* take = strstr(line, "Vector item ");
            if (take != NULL && strcmp(item, "-") == 0)
            {
                sscanf(take, "Vector item %63[a-z0-9]:", item);
            }
            const char* summary = strstr(line, "parallel: ");
            unsigned ran = 0;
            if (summary != NULL && sscanf(summary, "parallel: %u commands in %lf s", &ran, &step) == 2)
            {
                // The step's own time, from the runner's summary.
            }
            const char* group = strstr(line, "##[group]");
            const char* outcome = group != NULL ? strstr(group, ": passed in ") : NULL;
            outcome = outcome != NULL ? outcome : group != NULL ? strstr(group, ": skipped in ") : NULL;
            double wall = 0;
            double cpu = 0;
            double peak = 0;
            if (outcome != NULL && count < SIMULATE_COMMANDS && sscanf(strstr(outcome, " in "), " in %lf s, %lf s of CPU, %lf MiB peak", &wall, &cpu, &peak) == 3)
            {
                const char* title = group + strlen("##[group]");
                commands[count] = (Command){ .wall = wall, .held = held_of(title, (size_t)(outcome - title)), .peak = peak };
                listed[count] = count;
                count += 1;
            }
        }
        free(line);
        if (file == NULL)
        {
            fprintf(stderr, "simulate-shard: can't read %s\n", argv[a]);
            status = 1;
        }
        else
        {
            fclose(file);
        }
        // The run order: the widest first, then the longest, then the list's order (insertion, stable).
        for (unsigned i = 0; i < count; i += 1)
        {
            unsigned at = i;
            while (at > 0 && (commands[run[at - 1]].held < commands[i].held || (commands[run[at - 1]].held == commands[i].held && commands[run[at - 1]].wall < commands[i].wall)))
            {
                run[at] = run[at - 1];
                at -= 1;
            }
            run[at] = i;
        }
        double longest = 0;
        double held_seconds = 0;
        for (unsigned i = 0; i < count; i += 1)
        {
            longest = commands[i].wall > longest ? commands[i].wall : longest;
            held_seconds += commands[i].wall * commands[i].held;
        }
        const double spread = held_seconds / SIMULATE_CPUS;
        if (count > 0)
        {
            printf("%s\t%s\t%u\t%.1f\t%.1f\t%.1f\t%.1f\n", argv[a], item, count, step, simulate(commands, listed, count), simulate(commands, run, count), longest > spread ? longest : spread);
        }
    }
    return status;
}
