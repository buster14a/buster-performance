// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count visits to both labels on the base, and to their common address on the short-return build.
// Use only the non-PIE executables and uncompressed Callgrind Ir profiles from this experiment.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    char name[256];
    unsigned from;
    unsigned into;
    unsigned rows;
    unsigned length;
    unsigned long src;
    unsigned long dst;
    unsigned long src_count;
    unsigned long dst_count;
} Match;

static Match before[4096];
static Match after[4096];

static void require(bool ok, const char* message)
{
    if (!ok)
    {
        fprintf(stderr, "hits: %s\n", message);
        exit(1);
    }
}

static FILE* open_input(const char* path)
{
    FILE* const file = fopen(path, "r");
    require(file != NULL, path);
    return file;
}

static void close_input(FILE* file)
{
    require(feof(file) && !ferror(file) && fclose(file) == 0, "input");
}

static unsigned labels(const char* pairs, const char* symbols, Match* table, bool shared)
{
    FILE* const data = open_input(pairs);
    char line[4096];
    unsigned n = 0u;
    while (fgets(line, sizeof(line), data) != NULL)
    {
        require(n < 4096u, "pair capacity");
        Match* const t = table + n++;
        require(sscanf(line, "pair\t%255s%u%u%u%lu%lu%u", t->name, &t->from, &t->into, &t->rows, &t->src, &t->dst, &t->length) == 7,
                "pair fields");
        require(t->rows >= 2u && t->rows <= 4u && t->from != t->into && t->src < t->length && t->dst < t->length &&
                ((t->src == t->dst) == shared), "invalid offset");
    }
    close_input(data);
    FILE* const nm = open_input(symbols);
    bool found[4096] = { false };
    while (fgets(line, sizeof(line), nm) != NULL)
    {
        unsigned long addr, size;
        char kind, name[256];
        if (sscanf(line, "%lx%lx %c %255s", &addr, &size, &kind, name) == 4 && (kind == 'T' || kind == 't'))
        {
            for (unsigned i = 0u; i < n; i += 1u)
            {
                Match* const t = table + i;
                if (size == t->length && strcmp(name, t->name) == 0)
                {
                    require(!found[i], "ambiguous symbol");
                    found[i] = true;
                    t->src += addr;
                    t->dst += addr;
                }
            }
        }
    }
    close_input(nm);
    for (unsigned i = 0u; i < n; i += 1u)
    {
        require(found[i], table[i].name);
    }
    return n;
}

typedef struct
{
    unsigned long executed;
    unsigned lines;
    unsigned cover99;
} Footprint;

static int descending(const void* a, const void* b)
{
    const unsigned long x = *(const unsigned long*)a;
    const unsigned long y = *(const unsigned long*)b;
    return (y > x) - (y < x);
}

// Charge the cost of each instruction exactly once. A calls= line introduces a second,
// inclusive cost for the callee, which would otherwise be counted again at the call's address.
static Footprint visits(const char* path, const char* executable, Match* table, unsigned n)
{
    // Each instruction belongs to the 64-byte region containing its first byte.
    static unsigned long lines[32768];
    memset(lines, 0, sizeof(lines));
    Footprint fp = { 0 };
    FILE* const file = open_input(path);
    char line[4096];
    unsigned long sum = 0u;
    unsigned long total = 0u;
    unsigned long summary = 0u;
    bool inclusive = false;
    bool inside = false;
    bool seen = false;
    bool ir = false;
    bool positions = false;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "ob=", 3u) == 0)
        {
            const char* const base = strrchr(line + 3u, '/');
            inside = strcmp(base == NULL ? line + 3u : base + 1u, executable) == 0;
            seen |= inside;
        }
        else if (strncmp(line, "calls=", 6u) == 0)
        {
            inclusive = true;
        }
        else if (strncmp(line, "0x", 2u) == 0)
        {
            unsigned long pc, cost;
            require(sscanf(line, "%lx %*s %lu", &pc, &cost) == 2, "instruction");
            if (!inclusive)
            {
                sum += cost;
                if (inside)
                {
                    require(pc >= 0x400000u && pc < 0x600000u, "expected a small non-PIE executable");
                    lines[(pc - 0x400000u) >> 6] += cost;
                    fp.executed += cost;
                }
                for (unsigned i = 0u; inside && i < n; i += 1u)
                {
                    table[i].src_count += pc == table[i].src ? cost : 0u;
                    table[i].dst_count += pc == table[i].dst ? cost : 0u;
                }
            }
            inclusive = false;
        }
        else if (strncmp(line, "summary: ", 9u) == 0)
        {
            summary = strtoul(line + 9u, NULL, 10);
        }
        else if (strncmp(line, "totals: ", 8u) == 0)
        {
            total = strtoul(line + 8u, NULL, 10);
        }
        ir |= strcmp(line, "events: Ir") == 0;
        positions |= strcmp(line, "positions: instr line") == 0;
    }
    close_input(file);
    require(!inclusive && seen && ir && positions && sum > 0u && sum == summary && sum == total, "profile or instruction total");
    qsort(lines, 32768u, sizeof(lines[0]), descending);
    unsigned long cumulative = 0u;
    for (unsigned i = 0u; i < 32768u && lines[i] != 0u; i += 1u)
    {
        fp.cover99 += 100u * cumulative < 99u * fp.executed;
        cumulative += lines[i];
        fp.lines += 1u;
    }
    require(cumulative == fp.executed && cumulative > 0u, "region counts");
    return fp;
}

int main(int argc, char** argv)
{
    require(argc == 10, "hits task dry.pairs hot.pairs base.nm fast.nm base.elf fast.elf base.cg fast.cg");
    const unsigned n = labels(argv[2], argv[4], before, false);
    require(n == labels(argv[3], argv[5], after, true) && n > 0u, "different counts");
    const Footprint base = visits(argv[8], argv[6], before, n);
    const Footprint fast = visits(argv[9], argv[7], after, n);
    unsigned groups = 0u;
    unsigned reached = 0u;
    unsigned owners = 0u;
    unsigned overlap = 0u;
    unsigned hotter = 0u;
    unsigned changed = 0u;
    unsigned long aliases = 0u;
    unsigned long kept = 0u;
    unsigned long merged = 0u;
    printf("function\tfrom\tinto\trows\tfrom_pc\tinto_pc\tshared_pc\tfrom_visits\tinto_visits\tshared_visits\n");
    for (unsigned i = 0u; i < n; i += 1u)
    {
        const Match* const a = before + i;
        const Match* const b = after + i;
        require(a->from == b->from && a->into == b->into && a->rows == b->rows && strcmp(a->name, b->name) == 0, "different pairs");
        printf("%s\t%u\t%u\t%u\t%lx\t%lx\t%lx\t%lu\t%lu\t%lu\n", a->name, a->from, a->into, a->rows, a->src, a->dst, b->src,
               a->src_count, a->dst_count, b->src_count);
        bool first = true;
        unsigned active = a->dst_count != 0u;
        unsigned long predicted = a->dst_count;
        for (unsigned j = 0u; j < n; j += 1u)
        {
            require((a->src == before[j].src) == (i == j) && a->src != before[j].dst, "non-unique removed block");
            require((a->dst == before[j].dst) == (b->dst == after[j].dst), "owner mismatch");
            if (a->dst == before[j].dst)
            {
                first &= j >= i;
                active += before[j].src_count != 0u;
                predicted += before[j].src_count;
            }
        }
        hotter += a->src_count > a->dst_count;
        aliases += a->src_count;
        reached += a->src_count != 0u;
        if (first)
        {
            groups += 1u;
            changed += predicted != b->dst_count;
            owners += a->dst_count != 0u;
            kept += a->dst_count;
            merged += b->dst_count;
            overlap += active > 0u ? active - 1u : 0u;
        }
    }
    fprintf(stderr, "%s\t%u\t%u\t%u\t%u\t%u\t%lu\t%lu\t%lu\t%u\t%u\t%lu\t%lu\t%u\t%u\t%u\t%u\n",
            argv[1], n, groups, reached, owners, overlap, aliases, kept, merged, hotter, changed,
            base.executed, fast.executed, base.lines, fast.lines, base.cover99, fast.cover99);
    return 0;
}
