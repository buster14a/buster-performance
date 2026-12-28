// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Measure the bodies from their first instruction through RET in each linked executable.
// Group the old addresses by the single address they have after sharing.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Group Group;
struct Group
{
    const char* name;
    unsigned long owner;
    unsigned long shared;
    unsigned long owner_hits;
    unsigned long combined;
    unsigned long visits;
    unsigned long most;
    unsigned copies;
    unsigned active;
    unsigned bytes;
    unsigned insns;
};

typedef struct Start Start;
struct Start
{
    unsigned long pc;
    Group* group;
};

static Group groups[1024];
static Start old[2048];
static Start merged[1024];
static char names[1024][96];

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        fprintf(stderr, "failed: %s\n", what);
        exit(1);
    }
}

static int order(const void* a, const void* b)
{
    const unsigned long x = ((const Start*)a)->pc;
    const unsigned long y = ((const Start*)b)->pc;
    return (x > y) - (x < y);
}

// Read GNU objdump -dw -Mintel. A linear body ends in the single-byte return. No two labels may overlap.
static void measure(const char* path, Start* starts, unsigned n)
{
    qsort(starts, n, sizeof(*starts), order);
    FILE* const file = fopen(path, "r");
    check(file != NULL, path);
    unsigned i = 0u;
    unsigned insns = 0u;
    unsigned long next = 0u;
    char line[1024];
    while (i < n && fgets(line, sizeof(line), file) != NULL)
    {
        unsigned long pc = 0u;
        int offset = 0;
        if (sscanf(line, "%lx:%n", &pc, &offset) == 1 && offset && pc >= starts[i].pc)
        {
            check(pc == (insns == 0u ? starts[i].pc : next), "missing instruction");
            const char* hex = line + offset;
            const char* const text = strchr(hex + 1, '\t');
            check(text != NULL, "disassembly format");
            unsigned bytes = 0u;
            while (hex < text)
            {
                hex += strspn(hex, " \t");
                if (hex < text)
                {
                    check(strspn(hex, "0123456789abcdef") == 2u, "expected hex byte");
                    bytes += 1u;
                    hex += 2;
                }
            }
            const char* const op = text + 1;
            check(bytes >= 1u && bytes <= 15u && *op != 'j' && strncmp(op, "int3", 4u) != 0, "nonlinear tail");
            insns += 1u;
            next = pc + bytes;
            if (strncmp(op, "ret", 3u) == 0)
            {
                check(bytes == 1u && strstr(line + offset, "\tc3 ") != NULL, "expected C3");
                Group* const g = starts[i].group;
                const unsigned length = (unsigned)(next - starts[i].pc);
                check(g->bytes == 0u || (g->bytes == length && g->insns == insns), "tail length changed");
                g->bytes = length;
                g->insns = insns;
                insns = 0u;
                i += 1u;
                check(i == n || next <= starts[i].pc, "overlap");
            }
        }
    }
    check(i == n && !ferror(file) && fclose(file) == 0, "incomplete disassembly");
}

int main(int argc, char** argv)
{
    check(argc == 5, "usage: bodies TASK HITS BASE.asm SHORT.asm");
    FILE* const file = fopen(argv[2], "r");
    char line[1024];
    check(file != NULL && fgets(line, sizeof(line), file) != NULL && strncmp(line, "function\tfrom\t", 14u) == 0, "visits header");
    unsigned n = 0u;
    unsigned count = 0u;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        unsigned long from, into, shared, a, b, total;
        char name[96];
        check(sscanf(line, "%95s %*u %*u %*u %lx %lx %lx %lu %lu %lu", name, &from, &into, &shared, &a, &b, &total) == 7, "visits");
        unsigned i = 0u;
        while (i < n && groups[i].owner != into)
        {
            i += 1u;
        }
        check(i < 1024u && count + 2u <= 2048u, "capacity");
        Group* const g = groups + i;
        if (i == n)
        {
            n += 1u;
            memcpy(names[i], name, strlen(name) + 1u);
            *g = (Group){
                .name = names[i],
                .owner = into,
                .shared = shared,
                .owner_hits = b,
                .combined = total,
                .visits = b,
                .most = b,
                .copies = 1u,
                .active = b != 0u,
            };
            old[count++] = (Start){ into, g };
            merged[i] = (Start){ shared, g };
        }
        check(strcmp(g->name, name) == 0 && g->shared == shared && g->owner_hits == b && g->combined == total, "owner mismatch");
        old[count++] = (Start){ from, g };
        g->visits += a;
        g->most = a > g->most ? a : g->most;
        g->copies += 1u;
        g->active += a != 0u;
    }
    check(n != 0u && !ferror(file) && fclose(file) == 0, "no pairs");
    measure(argv[3], old, count);
    measure(argv[4], merged, n);
    unsigned removed = 0u;
    unsigned reached = 0u;
    unsigned duplicate = 0u;
    unsigned repeated = 0u;
    unsigned long other = 0u;
    unsigned long work = 0u;
    printf("function\towner_pc\tshared_pc\tbytes\tinsns\tcopies\tactive\tvisits\tmost\n");
    for (unsigned i = 0u; i < n; i += 1u)
    {
        const Group* const g = groups + i;
        check(g->visits == g->combined, "count changed");
        removed += (g->copies - 1u) * g->bytes;
        reached += (g->active - (g->owner_hits != 0u)) * g->bytes;
        const unsigned extra = g->active - (g->active != 0u);
        repeated += extra;
        duplicate += extra * g->bytes;
        other += g->visits - g->most;
        work += (g->visits - g->most) * g->insns;
        printf("%s\t%lx\t%lx\t%u\t%u\t%u\t%u\t%lu\t%lu\n", g->name, g->owner, g->shared, g->bytes,
               g->insns, g->copies, g->active, g->visits, g->most);
    }
    fprintf(stderr, "%s\t%u\t%u\t%u\t%u\t%lu\t%lu\n", argv[1], removed, reached, repeated, duplicate, other, work);
    return 0;
}
