// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

// Vary the type and position of each member, the cast width, the arithmetic,
// the number of destination fields and the position of the first exception.
#include <stdio.h>
#include <stdlib.h>

static const char* const types[] = { "U8", "U16", "U32", "U64" };

static void member(unsigned seed, unsigned i, unsigned j)
{
    const unsigned pos = i % 61u;
    const unsigned index = (seed + (i + 1u) * (j + 3u)) % 12u;
    const unsigned cast = (seed + j * 3u) & 3u;
    if (pos == 38u)
    {
        printf("OFF(R, v[%u])", index);
    }
    else if (pos == 45u)
    {
        printf("OFF(R, p.y) + %u", j + 1u);
    }
    else if (pos == 55u)
    {
        printf("OFF(R, m%u) * 2", index);
    }
    else if (pos == 56u)
    {
        printf("OFF(R, m%u) + OFF(S, m%u)", index, index);
    }
    else
    {
        if ((seed + j) % 3u != 2u)
        {
            printf("(%s)", types[pos == 12u ? 0u : cast]);
        }
        printf("OFF(%s, m%u)", pos == 24u ? "S" : "R", index);
        switch ((seed + j) % 6u)
        {
        case 0u:
            printf(" + 19 + %u", pos == 3u ? 57u : seed + 2u);
            break;
        case 1u:
            printf(" + sizeof(%s)", pos == 29u ? "P" : types[cast]);
            break;
        case 2u:
            printf(" - %u", pos == 7u ? 21u : 11u);
            break;
        case 3u:
            printf(" + sizeof(P) - 13 + 6");
            break;
        case 4u:
            printf(" + %u", pos == 31u ? 78009u : 32767u);
            break;
        default:
            break;
        }
    }
}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        abort();
    }
    const unsigned seed = (unsigned)strtoul(argv[1], NULL, 10);
    const unsigned rows = (unsigned)strtoul(argv[2], NULL, 10);
    const unsigned fields = 1u + (seed % 9u);
    const unsigned anon = (seed / 3u) & 1u;
    puts("typedef unsigned char U8; typedef unsigned short U16; typedef unsigned U32; typedef unsigned long U64;");
    puts("typedef struct { U16 x; U64 y; } P;");
    puts("#define OFF(t, m) __builtin_offsetof(t, m)");
    for (unsigned i = 0; i < 2u; i += 1u)
    {
        printf("typedef struct { U8 pad[%u]; U8 v[12]; P p;\n", 1u + (seed * 2381u + i * 37u) % 67163u);
        for (unsigned j = 0u; j < 12u; j += 1u)
        {
            printf("%s m%u;\n", types[(j + seed) % 4u], i == 0u ? j : 11u - j);
        }
        printf("} %s;\n", i == 0u ? "R" : "S");
    }
    printf("typedef %sstruct %s{\n", anon ? "union { " : "", (seed & 1u) == 0u ? "" : "__attribute__((packed)) ");
    for (unsigned j = 0; j < fields; j += 1u)
    {
        printf("%s f%u;\n", types[(j + seed / 5u) & 3u], j);
    }
    printf("}%s T;\n", anon ? "; U8 bytes[3]; }" : "");
    printf("static %sT t[] = {\n", (seed & 2u) == 0u ? "const " : "_Thread_local ");
    for (unsigned i = 0u; i < rows; i += 1u)
    {
        if (i == 54u)
        {
            printf("[63] = ");
        }
        printf("{ ");
        for (unsigned j = 0u; j < fields; j += 1u)
        {
            if (j != 0u)
            {
                printf(", ");
            }
            member(seed, i, j);
        }
        printf(" },\n");
    }
    puts("[2].f0=37, [5].f0=91 };");
    puts("unsigned long long check(void) { unsigned long long h=0; for(unsigned i=0; i<sizeof(t)/sizeof(t[0]); ++i){");
    for (unsigned j = 0; j < fields; j += 1u)
    {
        printf("h = h * 71u + t[i].f%u;\n", j);
    }
    puts("} return h; }");
    return 0;
}
