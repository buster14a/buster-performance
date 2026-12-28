// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See Buster's LICENSE and LICENSING.md.
// Local diagnostic for the single-threaded, static Clang 23.1.4 Buster driver on x86-64.
// Following wavefront-macro-body-bytes-2026-12-26/src/blocks.c, count at block entry without
// touching flags or the stack, then export to fd 3 at the driver's raw exit. Never time the probe.
// Track all functions and split after calls too. Compare unmodified and counted output objects.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Function Function;
struct Function
{
    char name[192];
    uint64_t entries;
    uint64_t insns;
    uint64_t jumps;
    uint64_t calls;
};

typedef struct Block Block;
struct Block
{
    uint32_t owner;
    uint32_t insns;
    uint8_t call;
    uint8_t jump;
    uint8_t entry;
};

static Block blocks[262144];
static Function functions[8192];
static uint32_t count;
static uint32_t owners;

static void hit(uint32_t offset)
{
    printf("\tmovq %%rax,.Lvisits_save(%%rip)\n"
           "\tmovq .Lvisits+%u(%%rip),%%rax\n"
           "\tleaq 1(%%rax),%%rax\n"
           "\tmovq %%rax,.Lvisits+%u(%%rip)\n"
           "\tmovq .Lvisits_save(%%rip),%%rax\n", offset, offset);
}

static void flush_visits(void)
{
    fputs("\tmovq %rdi,.Lvisits_save(%rip)\n"
          "\tmovl $1,%eax\n\tmovl $3,%edi\n\tleaq .Lvisits(%rip),%rsi\n"
          "\tmovl $.Lvisits_size,%edx\n\tsyscall\n\tmovq .Lvisits_save(%rip),%rdi\n", stdout);
}

// The second pass reads the exact same assembly and reconstructs the mapping from counters to functions.
static void walk(FILE* input, bool emit)
{
    static char line[262144];
    char symbol[192] = "";
    bool boundary = true;
    bool entry = false;
    bool inside = false;
    uint32_t exits = 0;
    while (fgets(line, sizeof(line), input) != NULL)
    {
        if (strchr(line, '\n') == NULL)
        {
            abort();
        }
        if (strncmp(line, "\t.type\t", 7) == 0 && strstr(line, ",@function") != NULL)
        {
            const size_t n = strcspn(line + 7, ",");
            if (n == 0 || n >= sizeof(symbol))
            {
                abort();
            }
            memcpy(symbol, line + 7, n);
            symbol[n] = 0;
        }
        if (symbol[0] && strncmp(line, symbol, strlen(symbol)) == 0 && line[strlen(symbol)] == ':')
        {
            if (++owners >= sizeof(functions) / sizeof(*functions))
            {
                abort();
            }
            strcpy(functions[owners].name, symbol);
            entry = inside = boundary = true;
        }
        if (strncmp(line, ".Lfunc_end", 10) == 0)
        {
            inside = false;
        }
        if (inside && line[0] != '\t' && strchr(line, ':') != NULL)
        {
            boundary = true;
        }
        if (inside && line[0] == '\t' && line[1] >= 'a' && line[1] <= 'z')
        {
            if (boundary)
            {
                if (count >= sizeof(blocks) / sizeof(*blocks))
                {
                    abort();
                }
                if (emit)
                {
                    hit(count * 8u);
                }
                blocks[count++] = (Block){ .owner = owners, .entry = entry };
                entry = boundary = false;
            }
            Block* b = &blocks[count - 1u];
            b->insns++;
            b->call = strncmp(line + 1, "call", 4) == 0;
            b->jump = line[1] == 'j';
            boundary = b->call || b->jump || strncmp(line + 1, "ret", 3) == 0;
            if ((strcmp(symbol, "wf_cc_start_engine") == 0 || strcmp(symbol, "wf_cc_main") == 0) &&
                strstr(line, "movl\t$231, %eax") != NULL)
            {
                ++exits;
                if (emit)
                {
                    flush_visits();
                }
            }
        }
        if (emit)
        {
            fputs(line, stdout);
        }
    }
    if (ferror(input) || !exits || !count || !owners)
    {
        abort();
    }
    if (emit)
    {
        printf("\t.bss\n\t.p2align 6\n.Lvisits_save:\n\t.zero 8\n.Lvisits:\n\t.zero %u\n\t.set .Lvisits_size,%u\n", count * 8u, count * 8u);
    }
}

static void report(FILE* data)
{
    for (uint32_t i = 0; i < count; ++i)
    {
        uint64_t n;
        if (fread(&n, sizeof(n), 1, data) != 1)
        {
            abort();
        }
        const Block b = blocks[i];
        Function* fn = &functions[b.owner];
        fn->entries += n * b.entry;
        fn->insns += n * b.insns;
        fn->jumps += n * b.jump;
        fn->calls += n * b.call;
    }
    if (fgetc(data) != EOF || ferror(data))
    {
        abort();
    }
    puts("function\tentries\tinstruction_lines\tjumps\tcalls");
    for (uint32_t i = 1; i <= owners; ++i)
    {
        const Function f = functions[i];
        if (f.insns != 0)
        {
            printf("%s\t%lu\t%lu\t%lu\t%lu\n", f.name, f.entries, f.insns, f.jumps, f.calls);
        }
    }
}

int main(int argc, char** argv)
{
    FILE* input = argc == 2 || argc == 3 ? fopen(argv[1], "r") : NULL;
    FILE* raw = argc == 3 ? fopen(argv[2], "rb") : NULL;
    int rc = 1;
    if (input != NULL && (argc == 2 || raw != NULL))
    {
        walk(input, raw == NULL);
        if (raw != NULL)
        {
            report(raw);
        }
        rc = fflush(stdout) == 0 && !ferror(stdout) ? 0 : 1;
    }
    return rc;
}
