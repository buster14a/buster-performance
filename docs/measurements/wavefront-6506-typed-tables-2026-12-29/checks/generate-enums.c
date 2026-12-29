// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Vary the run lengths, the explicit/implicit boundary, declaration order
// of the identifiers, sign and highest necessary rank. Keep every spelling
// observable through an unsigned result that Clang computes independently.
#include <stdio.h>
#include <stdlib.h>

static void first(unsigned seed)
{
    static const char* const starts[] = {
        "0", "-9", "(-2147483647 - 1)", "2147483639", "2147483646", "0x80000001u",
        "0xffffffffu", "0x7fffffff", "-2147483666LL", "(1ULL << 52)", "('a' - 'A')", "7",
    };
    printf("    start = %s,\n", starts[seed % (sizeof(starts) / sizeof(starts[0]))]);
}

int main(int argc, char** argv)
{
    unsigned seed = argc >= 2 ? (unsigned)strtoul(argv[1], NULL, 10) : 0u;
    unsigned n = argc >= 3 ? (unsigned)strtoul(argv[2], NULL, 10) : 87u;
    unsigned width = seed % 19u + 2u;
    if (n < 2u)
    {
        n = 2u;
    }
    if ((seed & 3u) == 2u)
    {
        printf("struct displace { int e%u, e%u; };\n", n / 3u, n - 1u);
    }
    puts("enum Generated {");
    first(seed);
    for (unsigned i = 0u; i < n; ++i)
    {
        unsigned segment = (i / width + (seed >> 3)) % 5u;
        printf("    e%u", i);
        if (i == n / 2u && (seed & 7u) == 1u)
        {
            printf(" __attribute__((unused))");
        }
        if (i != 0u && i % (width * 5u + 1u) == 0u)
        {
            printf(" = (int)(e%u & 63)", (i * 7u / 13u));
        }
        else if (segment == 1u || segment == 4u)
        {
            printf(" = %u", (seed * 11371u + i * 9137u) & 0x7fffu);
        }
        else if (segment == 3u && i % width == 0u)
        {
            printf(" = -%u", seed % 99u + i % 11u);
        }
        puts(i + 1u < n || (seed & 4u) != 0u ? "," : "");
    }
    puts("};");
    puts("static const unsigned long long words[] = { start,");
    for (unsigned i = 0u; i < n; ++i)
    {
        printf("    e%u,\n", i);
    }
    puts("};");
    puts("unsigned long long check(void)\n{\n"
         "    unsigned long long h = sizeof(enum Generated) + 16u * ((enum Generated)-1 < 0);\n"
         "    for (unsigned i = 0; i < sizeof words / sizeof words[0]; i++)\n"
         "    {\n"
         "        h = (h ^ words[i]) * 1099511628211ULL;\n"
         "    }\n"
         "    return h;\n}");
    return 0;
}
