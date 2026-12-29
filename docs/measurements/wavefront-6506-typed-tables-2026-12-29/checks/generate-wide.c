// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

// Exercise field counts above 32, strides through 32 and fields spanning bit 128.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 0u;
    const unsigned rows = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 10) : 73u;
    static const unsigned counts[] = {17, 24, 32, 3, 4, 33, 48, 48, 47, 3, 12, 42, 12, 18, 33, 9};
    static const unsigned widths[] = {8, 8, 8, 64, 64, 3, 2, 4, 5, 64, 16, 5, 8, 7, 6, 8};
    const unsigned shape = seed % 16u;
    const unsigned mode = seed / 16u % 6u;
    const unsigned n = counts[shape];
    unsigned state = seed + 17u;
    puts("enum { X0, X1, X2, X3 };\nstruct __attribute__((packed)) Entry {");
    for (unsigned j = 0u; j < n; j++)
    {
        const unsigned width = shape == 9u && j == 0u ? 8u : widths[shape];
        if (width < 8u)
        {
            printf("unsigned f%u:%u;\n", j, width);
        }
        else
        {
            printf("unsigned %s f%u;\n", width == 64u ? "long" : width == 8u ? "char" : "short", j);
        }
    }
    puts("};\nconst struct Entry entries[] = {");
    for (unsigned i = 0u; i < rows; i++)
    {
        putchar('{');
        const unsigned limit = mode == 5u && i % 11u == 4u ? n - 1u : n;
        for (unsigned j = 0u; j < limit; j++)
        {
            state = state * 1664525u + 1013904223u;
            const unsigned v = (state >> 16) & 3u;
            const unsigned kind = mode == 1u ? 0u : (j + (mode == 2u ? i / 3u : 0u)) % 3u;
            if (j != 0u)
            {
                putchar(',');
            }
            if (mode == 4u && j % 4u == 1u)
            {
                printf("-%u", v);
            }
            else if (mode == 3u && j % 6u == 1u)
            {
                printf("X%u|%u", v, i & 3u);
            }
            else if (kind == 1u)
            {
                printf("X%u", v);
            }
            else if (kind == 2u)
            {
                printf("%lluULL", widths[shape] == 64u ? (1ULL << 45) | state : v);
            }
            else
            {
                printf("%u", v);
            }
        }
        puts("},");
    }
    puts("};\nunsigned long long check(void) {");
    puts("  unsigned long long s = 0; const unsigned char *p = (const unsigned char *)entries;");
    puts("  for (unsigned i=0; i<sizeof entries; i++) s = s * 131u + p[i]; return s; }");
    return ferror(stdout) != 0;
}
