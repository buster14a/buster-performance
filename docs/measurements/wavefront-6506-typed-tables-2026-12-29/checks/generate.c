// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

// Deterministic C17 table generator for #6506. The optional packed attribute exercises the host ABI.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned state;

static unsigned pick(unsigned n)
{
    state = state * 1664525u + 1013904223u;
    return (state >> 4) % n;
}

static void atom(unsigned group, unsigned bits, bool is_signed, unsigned slot, bool chains)
{
    const unsigned mode = (group + slot) % 7u;
    const unsigned budget = bits - (is_signed ? 1u : 0u);
    const unsigned limit = 1u << (budget < 25u ? budget : 25u);
    const unsigned v = pick(limit);
    if (is_signed && bits >= 4u && mode == 0u)
    {
        fputs((v & 1u) != 0u ? "NEG" : "ZERO", stdout);
    }
    else if (mode == 1u || mode == 6u)
    {
        static const char* const names[] = { "ZERO", "A", "B", "C", "D", "E", "F", "G" };
        fputs(names[v & 7u], stdout);
        if (chains)
        {
            for (unsigned i = 0u; i < 1u + group % 3u; i += 1u)
            {
                printf(" | %s", names[pick(limit) & 7u]);
            }
        }
    }
    else if (mode == 2u || mode == 5u)
    {
        unsigned long long value = v;
        if (budget > 32u)
        {
            value |= 1ull << (budget - 1u);
        }
        printf("0x%llxULL", value);
    }
    else
    {
        printf("%u", v);
    }
}

static void flat(unsigned serial, unsigned rows)
{
    const unsigned fields = 1u + serial % 32u;
    unsigned widths[32];
    bool sign[32];
    unsigned room = 128u;
    printf("typedef struct %s{\n", serial % 5u ? "__attribute__((packed)) " : "");
    for (unsigned i = 0u; i < fields; i += 1u)
    {
        const unsigned cap = room - (fields - i - 1u);
        const unsigned width = i + 1u == fields && cap <= 32u ? cap : 1u + pick(cap < 20u ? cap : 20u);
        const bool signed_field = width >= 4u && pick(4u) == 0u;
        printf("  %s f%u : %u;\n", signed_field ? "signed" : "unsigned", i, width);
        widths[i] = width;
        sign[i] = signed_field;
        room -= width;
    }
    puts("} R;");
    printf("%s R table%s = {\n", serial % 7u ? "const" : "_Thread_local", serial % 2u ? "[]" : "[COUNT + 5]");
    for (unsigned i = 0u; i < rows; i += 1u)
    {
        const unsigned group = i / 17u;
        const unsigned nf = i % 59u == 35u ? 1u + pick(fields) : fields;
        if (i == rows / 2u && serial % 4u == 1u)
        {
            printf("[%u] = ", i + 4u);
        }
        fputs("{", stdout);
        for (unsigned j = 0u; j < nf; j += 1u)
        {
            if (j != 0u)
            {
                fputs(", ", stdout);
            }
            if (i % 79u == 23u && j == 0u)
            {
                printf(".f0 = (%u + 0)", pick(2u));
            }
            else
            {
                atom(group, widths[j], sign[j], j, serial % 3u == 0u);
            }
        }
        puts(group % 5u == 4u ? ",}," : "},");
    }
    puts("[2].f0 = 1, [1].f0 = 0 };");
    puts("unsigned long long check(void) { unsigned long long h=0; "
         "for(unsigned i=0;i<sizeof(table)/sizeof(table[0]);i++){ const R* p=&table[i];");
    for (unsigned j = 0u; j < fields; j += 1u)
    {
        printf("ADD(p->f%u);\n", j);
    }
    puts("}return h;}");
}

static void grid(unsigned serial, unsigned rows)
{
    const unsigned n = 2u + serial % 6u;
    const unsigned fields = 1u + serial % 4u;
    puts("typedef struct __attribute__((packed)){");
    for (unsigned i = 0; i < fields; i += 1u)
    {
        printf("unsigned f%u:%u;\n", i, (serial + i) % 7u + 3u);
    }
    printf("} R;\nconst R table[][%u] = {\n", n);
    for (unsigned i = 0; i < rows; i += 1u)
    {
        const unsigned m = i / 13u % 5u == 4u ? n - 1u : n;
        fputs("{", stdout);
        for (unsigned j = 0; j < m; j += 1u)
        {
            fputs(j != 0u ? ",{" : "{", stdout);
            const unsigned last = i % 32u == 19u && j == 0u ? 1u : fields;
            for (unsigned k = 0; k < last; k += 1u)
            {
                if (k != 0u)
                {
                    fputs(", ", stdout);
                }
                atom(i / 13u, (serial + k) % 7u + 3u, false, k + j, serial % 2u == 0u);
            }
            fputs(i / 21u % 4u == 2u ? ",}" : "}", stdout);
        }
        puts(i / 73u % 3u == 2u ? ",}," : "},");
    }
    printf("[1][%u].f0=1};\n", n - 1u);
    printf("unsigned long long check(void){ unsigned long long h=0; for(unsigned i=0;i<COUNT;i++){"
           "for(unsigned j=0;j<%u;j++){const R* p=&table[i][j];\n", n);
    for (unsigned i = 0; i < fields; i += 1u)
    {
        printf("ADD(p->f%u);\n", i);
    }
    puts("}}return h;}");
}

static void nested(unsigned serial, unsigned rows)
{
    const unsigned n = 1u + serial % 4u;
    const bool packed = serial % 3u == 0u;
    puts("typedef union { unsigned char low; unsigned short high; "
         "struct {unsigned char padding; union {unsigned char x; unsigned short y;} part; } pair; } Choice;");
    printf("typedef struct %s {unsigned mode:4, tag:4; unsigned short t[%u]; Choice v; unsigned char last;} R;\n",
           packed ? "__attribute__((packed)) " : "", n);
    printf("%s R table%s = {\n", serial % 4u ? "const" : "_Thread_local", serial % 2u ? "[]" : "[COUNT + 3]");
    for (unsigned i = 0; i < rows; i += 1u)
    {
        const unsigned group = i / (1u + (serial + i / 65u) % 19u);
        const unsigned mode = group % 5u;
        const unsigned m = group % 7u == 5u ? 1u : n;
        if (i == rows / 2u && serial % 4u == 2u)
        {
            printf("[%u] = ", i + 3u);
        }
        printf("{%u,%u,{", mode, pick(16u));
        for (unsigned j = 0; j < m; j += 1u)
        {
            fputs(j == 0u ? "" : ",", stdout);
            printf("%u", pick(65536u));
        }
        fputs("},{", stdout);
        if (mode == 0u || mode == 1u)
        {
            printf("%s%u", mode == 0u ? "" : ".low=", pick(256u));
        }
        else if (mode == 2u)
        {
            printf(".high=%u", pick(65536u));
        }
        else
        {
            printf(".pair={%u,{.%c=%u}}", pick(256u), mode == 3u ? 'x' : 'y', pick(mode == 3u ? 256u : 65536u));
        }
        printf("}, %uULL},\n", pick(256u));
    }
    puts("[1].last=9,[2].t[0]=555 };");
    puts("unsigned long long check(void){unsigned long long h=0; for(unsigned i=0;i<sizeof(table)/sizeof(table[0]);i++){"
         "const R* p=&table[i]; ADD(p->mode);ADD(p->tag);ADD(p->last);");
    printf("for(unsigned j=0;j<%u;j++) ADD(p->t[j]);\n", n);
    puts("if(p->mode < 2) ADD(p->v.low); else if(p->mode==2) ADD(p->v.high); else {ADD(p->v.pair.padding);"
         "if(p->mode==3) ADD(p->v.pair.part.x); else ADD(p->v.pair.part.y);}}return h;}");
}

int main(int argc, char** argv)
{
    const unsigned id = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 0u;
    const unsigned rows = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 87u;
    state = id + 7951u;
    puts("enum {NEG=-3,ZERO=0,A,B,C,D,E,F,G};\n#define ADD(x) h = h*65539ull+(unsigned long long)(x)");
    printf("#define COUNT %u\n", rows);
    if (id % 4u < 2u)
    {
        flat(id / 4u * 2u + id % 4u, rows);
    }
    else if (id % 4u == 2u)
    {
        grid(id / 4u, rows);
    }
    else
    {
        nested(id / 4u, rows);
    }
    return 0;
}
