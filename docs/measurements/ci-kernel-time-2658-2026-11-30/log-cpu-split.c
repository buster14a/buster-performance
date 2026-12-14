// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Sums the parallel runner's per-command `CPU time U s user, S s system` lines over hosted job logs (buster#2658), by
// row (the vector item's initial: n, a, t, m) and by heading (parts merged), and prints the row totals, then every
// heading's, the kernel's time first.
//
//   cc -std=c17 -O2 -Wall -Wextra -Werror log-cpu-split.c -o log-cpu-split && ./log-cpu-split LOG... | sort -t$'\t' -k3,3nr
#define _GNU_SOURCE
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SPLIT_ENTRIES 4096

typedef struct Entry Entry;
struct Entry
{
    char row;
    char title[512];
    double user;
    double system;
    double wall;
};

static Entry entries[SPLIT_ENTRIES];
static unsigned entry_count;

static Entry* entry_of(char row, const char* title)
{
    Entry* found = NULL;
    for (unsigned i = 0; found == NULL && i < entry_count; i += 1)
    {
        found = entries[i].row == row && strcmp(entries[i].title, title) == 0 ? &entries[i] : NULL;
    }
    if (found == NULL && entry_count < SPLIT_ENTRIES)
    {
        found = &entries[entry_count++];
        found->row = row;
        snprintf(found->title, sizeof(found->title), "%s", title);
    }
    return found;
}

int main(int argc, char** argv)
{
    regex_t heading;
    regex_t part;
    regcomp(&heading, "##\\[group\\](.*): passed in ([0-9.]+) s, ([0-9.]+) s of CPU", REG_EXTENDED);
    regcomp(&part, " \\(part [0-9]+ of [0-9]+\\)", REG_EXTENDED);
    for (int a = 1; a < argc; a += 1)
    {
        FILE* file = fopen(argv[a], "r");
        char* line = NULL;
        size_t capacity = 0;
        char row = 0;
        char title[512] = "";
        double wall = 0;
        while (file != NULL && getline(&line, &capacity, file) > 0)
        {
            const char* item = strstr(line, "Vector item ");
            if (row == 0 && item != NULL)
            {
                row = item[strlen("Vector item ")];
            }
            regmatch_t match[4];
            double user = 0;
            double system = 0;
            const char* cpu = strstr(line, "CPU time ");
            if (regexec(&heading, line, 4, match, 0) == 0)
            {
                const int length = (int)(match[1].rm_eo - match[1].rm_so);
                snprintf(title, sizeof(title), "%.*s", length < 511 ? length : 511, line + match[1].rm_so);
                regmatch_t cut;
                if (regexec(&part, title, 1, &cut, 0) == 0)
                {
                    memmove(title + cut.rm_so, title + cut.rm_eo, strlen(title + cut.rm_eo) + 1);
                }
                wall = atof(line + match[2].rm_so);
            }
            else if (cpu != NULL && title[0] != 0 && row != 0 && sscanf(cpu, "CPU time %lf s user, %lf s system", &user, &system) == 2)
            {
                Entry* entry = entry_of(row, title);
                if (entry != NULL)
                {
                    entry->user += user;
                    entry->system += system;
                    entry->wall += wall;
                }
                title[0] = 0;
            }
        }
        free(line);
        if (file != NULL)
        {
            fclose(file);
        }
    }
    static const char rows[] = "natm";
    for (unsigned r = 0; r < 4; r += 1)
    {
        double user = 0;
        double system = 0;
        for (unsigned i = 0; i < entry_count; i += 1)
        {
            user += entries[i].row == rows[r] ? entries[i].user : 0;
            system += entries[i].row == rows[r] ? entries[i].system : 0;
        }
        printf("row %c\t%.0f s user\t%.0f s system\t%.0f%% system\n", rows[r], user, system, user + system > 0 ? 100.0 * system / (user + system) : 0.0);
    }
    for (unsigned i = 0; i < entry_count; i += 1)
    {
        printf("%c\t%.0f\t%.0f\t%.0f\t%s\n", entries[i].row, entries[i].user, entries[i].system, entries[i].wall, entries[i].title);
    }
    return 0;
}
