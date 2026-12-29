// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// Permute every combination of integer and pointer arguments in the
// six register positions. Mix live declarations, uncalled definitions,
// and addresses taken while a definition can still be in the queue.
static unsigned width(unsigned seed, unsigned i)
{
    return (seed & 2u) == 0u ? 6u : 1u + (i + seed) % 10u;
}

static bool indirect(unsigned seed, unsigned i, unsigned j)
{
    const unsigned pattern = (i * 13u + (seed >> 2)) ^ seed;
    return ((pattern >> j) & 1u) != 0u;
}

static bool used(unsigned seed, unsigned i)
{
    return (seed & 8u) == 0u || (seed + i) % 5u != 0u;
}

static void args(unsigned seed, unsigned i, bool names)
{
    const unsigned n = width(seed, i);
    for (unsigned j = 0u; j < n; j += 1u)
    {
        const bool ptr = indirect(seed, i, j);
        if (j != 0u)
        {
            printf(", ");
        }
        printf("%s%s%s", ptr && ((i + j + seed) & 1u) ? "const " : "", (seed & 1u) != 0u ? "I" : "int", ptr ? "*" : "");
        if (names)
        {
            if (j == 0u)
            {
                printf(" f%u", i);
            }
            else
            {
                printf(" a%u", j);
            }
        }
    }
}

static void definition(unsigned seed, unsigned i)
{
    const unsigned n = width(seed, i);
    printf("static int f%u(", i);
    args(seed, i, true);
    printf(") { ");
    if (!used(seed, i))
    {
        printf("missing(); ");
    }
    printf("return %sf%u", indirect(seed, i, 0u) ? "*" : "", i);
    for (unsigned j = 1u; j < n; j += 1u)
    {
        printf(" + %u * %sa%u", j + 1u, indirect(seed, i, j) ? "*" : "", j);
    }
    puts("; }");
    if (used(seed, i) && (seed + i) % 9u == 0u)
    {
        printf("static int (*volatile v%u)(", i);
        args(seed, i, false);
        printf(") = f%u;\n", i);
    }
}

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 0u;
    const unsigned count = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 64u;
    puts("#include \"a.c\"\n#include \"b.c\"\n#include \"c.c\"");
    puts("typedef int I; void missing(void);");
    puts("static const I* at(int, const I*); static void step(I*, int);");
    for (unsigned i = 0u; i < count; i += 1u)
    {
        printf("static int f%u(", i);
        args(seed, i, (seed + i) % 3u == 0u);
        puts(");");
    }
    puts("static const I* at(int n, const I* p) { return p + n; }");
    puts("static void step(I* p, int n) { *p += n; }");
    for (unsigned j = 0u; j < count; j += 1u)
    {
        const unsigned i = (seed & 4u) == 0u ? j : count - j - 1u;
        if ((seed & 16u) != 0u && i % 23u == 9u)
        {
            // Require a declaration with attributes between otherwise ordinary definitions.
            printf("static int x%u __attribute__((aligned(16))) = %u;\n", i, i + 1u);
        }
        definition(seed, i);
        if ((seed & 32u) != 0u && i % 17u == 4u)
        {
            printf("static int f%u(", i);
            args(seed, i, false);
            puts(");");
        }
    }
    puts("unsigned long long check(void) { unsigned long long h=31; int I=17;");
    puts("int p[]={13, 17, 19, 23, 29, 31, 37, 41, 43, 47}; step(p+5, I); h += *at(5, p);");
    for (unsigned i = 0u; i < count; i += 1u)
    {
        if (used(seed, i))
        {
            printf("h = h * 29u + %c%u(", (seed + i) % 9u == 0u ? 'v' : 'f', i);
            for (unsigned j = 0u; j < width(seed, i); j += 1u)
            {
                printf("%s%sp[%u]", j ? ", " : "", indirect(seed, i, j) ? "&" : "", j);
            }
            puts(");");
        }
    }
    puts("return h; }");
    return 0;
}
