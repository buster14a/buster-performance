// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

// Vary the number of records per row, bracing, missing and trailing fields, and expression shape.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 0u;
    const unsigned rows = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 10) : 73u;
    static const unsigned nf[] = {2, 2, 2, 2, 2, 2, 3, 5, 6, 8, 8, 8, 4, 4, 1, 1};
    static const unsigned nk[] = {2, 3, 5, 8, 13, 16, 5, 4, 4, 3, 4, 16, 2, 7, 3, 12};
    unsigned state = seed + 17u;
    const unsigned shape = seed % 16u;
    const unsigned mode = seed / 16u % 10u;
    const unsigned fields = nf[shape];
    const unsigned inner = nk[shape];
    puts("enum { X0, X1, X2, X3 };\nstruct __attribute__((packed)) Entry {");
    for (unsigned j = 0u; j < fields; j++)
    {
        const char* type = fields == 1u ? "long" : fields == 2u && j != 0u ? "short" : "char";
        if (fields == 4u)
        {
            printf("unsigned f%u:%u;\n", j, j == 0u ? 5u : 7u);
        }
        else
        {
            printf("unsigned %s f%u;\n", type, j);
        }
    }
    printf("};\nconst struct Entry entries[][%u] = {\n", inner);
    for (unsigned i = 0u; i < rows; i++)
    {
        putchar('{');
        const unsigned k = inner - (mode == 3u && i % 2u != 0u);
        for (unsigned e = 0u; e < k; e++)
        {
            if (e != 0u) putchar(',');
            putchar('{');
            const unsigned last = fields - (fields > 1u && mode == 2u && e == i % k);
            for (unsigned j = 0u; j < last; j++)
            {
                state = state * 1664525u + 1013904223u;
                const unsigned v = (state >> 16) & 3u;
                if (j != 0u) putchar(',');
                if (mode == 1u && j == 0u) printf("X%u|%u", v, i & 3u);
                else if (mode == 4u && e == 0u) printf("-%u", v);
                else if (mode == 5u && e == 0u) printf("X%u | (1 << %u)", v, i % 4u);
                else if (mode == 6u && e == k - 1u) printf(".f%u=%u", fields - 1u - j, v);
                else if (mode == 7u && j == 0u && i % 4u == 1u) printf("%u", v);
                else if (j % 3u == 0u) printf("X%u", v);
                else if (j % 3u == 2u) printf("%uULL", v);
                else printf("%u", v);
            }
            if (mode == 8u) putchar(',');
            putchar('}');
        }
        if (mode == 9u) putchar(',');
        puts(i + 1u == rows ? "}" : "},");
    }
    puts("};\nunsigned long long check(void) {");
    puts("    unsigned long long s = 0; const unsigned char *p = (const unsigned char *)entries;");
    puts("    for (unsigned i=0; i<sizeof entries; i++) s = s * 131u + p[i]; return s; }");
    return ferror(stdout) != 0;
}
