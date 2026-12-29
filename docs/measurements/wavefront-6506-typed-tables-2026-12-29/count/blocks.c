// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

// Static weights for the compiler's Clang assembly. Counting changes layout and is never used for timing.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

static FILE* map;
static bool labels;
static bool end_block;
static size_t index_next;
static char fn[1024];
static uint32_t ops, branches, calls, gathers, stores, vectors;

static void finish(void)
{
    if (ops != 0u)
    {
        fprintf(map, "%zu %s %u %u %u %u %u %u\n", index_next, fn, ops, branches, calls, gathers, stores, vectors);
        if (labels)
        {
            printf("mark_last_%zu:\n", index_next);
        }
        index_next += 1u;
        ops = 0u;
        branches = 0u;
        calls = 0u;
        gathers = 0u;
        stores = 0u;
        vectors = 0u;
    }
}

static void count(const char* opcode, const char* text)
{
    if (labels && ops == 0u)
    {
        printf("mark_first_%zu:\n", index_next);
    }
    else if (ops == 0u)
    {
        // Preserve the full SysV red zone and condition codes. Executed between original instructions only.
        printf("\tleaq -128(%%rsp), %%rsp\n\tpushfq\n\tincq block_counts+%zu(%%rip)\n\tpopfq\n\tleaq 128(%%rsp), %%rsp\n", index_next * 8u);
    }
    const bool jump = *opcode == 'j' || strncmp(opcode, "loop", 4u) == 0;
    const bool call = strncmp(opcode, "call", 4u) == 0;
    const bool ret = strncmp(opcode, "ret", 3u) == 0;
    ops += 1u;
    const char* const comma = strrchr(text, ',');
    branches += jump || call || ret;
    calls += call;
    gathers += strstr(opcode, "gather") != NULL;
    stores += comma != NULL && strchr(comma, ')') != NULL;
    vectors += *opcode == 'v';
    end_block = jump || call || ret;
}

int main(int argc, char** argv)
{
    labels = argc == 3 && strcmp(argv[2], "--labels") == 0;
    map = argc == 2 || labels ? fopen(argv[1], "w") : NULL;
    if (map == NULL)
    {
        abort();
    }
    char* line = NULL;
    size_t cap = 0u;
    while (getline(&line, &cap, stdin) >= 0)
    {
        char* s = line;
        while (isspace((unsigned char)*s))
        {
            s += 1u;
        }
        if (strncmp(s, ".type", 5u) == 0 && strstr(s, "@function") != NULL)
        {
            finish();
            if (sscanf(s, ".type %1023[^,],", fn) != 1)
            {
                abort();
            }
        }
        else if (strncmp(s, ".size", 5u) == 0)
        {
            finish();
            fn[0] = 0;
        }
        else if (*fn != 0 && *s != 0 && *s != '#')
        {
            char opcode[256] = { 0 };
            sscanf(s, "%255s", opcode);
            if (strchr(opcode, ':') != NULL)
            {
                finish();
            }
            else if (*s != '.')
            {
                count(opcode, s);
            }
        }
        fputs(line, stdout);
        if (end_block)
        {
            finish();
            end_block = false;
        }
    }
    finish();
    if (!labels)
    {
        printf("\n\t.data\n\t.globl observed_blocks\nobserved_blocks:\n\t.quad %zu\n", index_next);
        printf("\t.comm block_counts,%zu,4096\n", (index_next * 8u + 4095u) & ~(size_t)4095u);
    }
    fclose(map);
    free(line);
    return 0;
}
