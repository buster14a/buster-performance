// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdio.h>
#include <stdlib.h>

// Mix forward typedefs, definitions with a trailing name and plain tags.
// The first use of a layout can be far from its body. In the large cases
// most types are intentionally never read.
static unsigned mode(unsigned seed, unsigned i)
{
    return (seed + i * (1u + 2u * ((seed / 16u) & 3u))) & 15u;
}

static void record(unsigned seed, unsigned i)
{
    const unsigned k = mode(seed, i);
    const unsigned n = 1u + ((seed * 5u + i) % 17u);
    switch (k)
    {
        case 0u:
            printf("typedef struct T%u A%u; struct T%u { char head; A%u *next; int x; };\n", i, i, i, i);
            break;
        case 1u:
            printf("typedef union T%u A%u; union T%u { char head; double d; short x; };\n", i, i, i);
            break;
        case 2u:
            printf("typedef struct T%u { char head; unsigned short v[%u]; long x; } A%u;\n", i, n, i);
            break;
        case 3u:
            printf("typedef union T%u { long x; int a[%u]; } A%u;\n", i, n, i);
            break;
        case 4u:
            printf("struct T%u { unsigned char ch; long x; }; typedef struct T%u A%u;\n", i, i, i);
            break;
        case 5u:
            printf("typedef struct T%u A%u; struct T%u { short a; union { double t; short s; }; long x; };\n", i, i, i);
            break;
        case 6u:
            printf("typedef struct T%u A%u; struct T%u { int a; enum { E%u = %u } e; unsigned x; };\n", i, i, i, i, n);
            printf("enum { Seen%u = E%u + 1 };\n", i, i);
            break;
        case 7u:
            printf("typedef struct T%u { char a; struct Child%u { int f; } c; long x; } A%u;\n", i, i, i);
            printf("_Static_assert(sizeof(struct Child%u)==sizeof(int),\"tag\");\n", i);
            break;
        case 8u:
            printf("typedef struct T%u A%u; struct T%u { char h; long x; } __attribute__((packed));\n", i, i, i);
            break;
        case 9u:
            printf("typedef struct __attribute__((aligned(16))) T%u { char h; int x; } A%u;\n", i, i);
            break;
        case 10u:
            printf("struct T%u; typedef struct T%u A%u; struct T%u { int *x; char a[%u]; };\n", i, i, i, i, n);
            break;
        case 11u:
            printf("typedef struct T%u { _Static_assert(sizeof(int) == 4,\"width\"); int x; } A%u;\n", i, i);
            break;
        case 12u:
            printf("typedef struct T%u A%u; struct T%u { unsigned a:2, b:3; int x; };\n", i, i, i);
            break;
        case 13u:
            printf("typedef struct T%u { ", i);
            for (unsigned j = 0u; j < 17u + n; j += 1u)
            {
                printf("int f%u; ", j);
            }
            printf("union { double q; long u; }; long x; } A%u;\n", i);
            break;
        case 14u:
            printf("typedef struct T%u A%u; struct T%u { int a; struct { int u; int v; } sub; int x; };\n", i, i, i);
            break;
        default:
            printf("typedef struct T%u A%u; struct T%u { long (*fn)(int, double); long x; };\n", i, i, i);
            break;
    }
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc == 3)
    {
        const unsigned seed = (unsigned)strtoul(argv[1], NULL, 10);
        const unsigned n = (unsigned)strtoul(argv[2], NULL, 10);
        const unsigned step = n < 128u ? 1u : n / 47u;
        for (unsigned i = 0u; i < (seed & 63u); i += 1u)
        {
            puts(";");
        }
        for (unsigned i = 0u; i < n; i += 1u)
        {
            if ((seed & 16u) != 0u && i % 17u == 0u)
            {
                puts("#pragma pack(push, 2)");
            }
            record(seed, i);
            if ((seed & 16u) != 0u && (i % 17u == 16u || i + 1u == n))
            {
                puts("#pragma pack(pop)");
            }
        }
        puts("unsigned long long check(void) { unsigned long long s = 17;");
        for (unsigned j = 0u; j < n; j += step)
        {
            const unsigned i = (seed & 32u) != 0u ? n - 1u - j : j;
            printf("s = s * 31 + 19 * sizeof(A%u) + 7 * _Alignof(A%u) + __builtin_offsetof(A%u, x);\n", i, i, i);
        }
        puts("return s; }");
        rc = 0;
    }
    return rc;
}
