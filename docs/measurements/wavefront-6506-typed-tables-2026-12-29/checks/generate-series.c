// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

// Equal token shapes with independently changing identifiers, shift counts,
// multiplicands, grouping, casts, term widths and array storage widths.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static void term(unsigned seed, unsigned i, bool changed)
{
    const char* const keys[] = { "A", "B", "C", "D", "E", "F", "G", "H" };
    const char* const casts[] = { "", "(int)", "(unsigned)", "(long)", "(unsigned long)", "(signed int)" };
    const char* const ops[] = { "<", ">", "==", "!=", "^", "|", "&", "+", "-", "*" };
    const char* const cast = casts[(seed / 7u) % 6u];
    const char* const x = changed ? "negative" : keys[(seed + i * 3u) % 8u];
    const unsigned d = (seed & 2u) ? ((i % 17u == 15u) ? 3u : 4u) : 8u;
    const unsigned b = (i * 23u + seed * 131u) % 8u;
    const unsigned c = (i * 19u + seed * 3u) % 5u;
    const char* const op = ops[(seed / 3u) % 10u];
    if (seed % 12u != 8u)
    {
        printf("(");
    }
    switch (seed % 12u)
    {
    case 0: printf("((%s(%s) >> (%u)) %s %u)", cast, x, b, op, c); break;
    case 1: printf("((%u << %u) %s %s%s)", c, b, op, cast, x); break;
    case 2: printf("((%s%s * %u) %s (%u + %u))", cast, x, b, op, i % 13u, c); break;
    case 3: printf("(((%s%s | %u) ^ %u) %s %u)", cast, x, b, c, op, c + 1u); break;
    case 4: printf("((%s%s %s %u) & (%u + %u))", cast, x, op, b, c, seed % 17u); break;
    case 5: printf("((%s%s %s %u) | (%u << 4) | (%u << 7))", cast, x, op, b, c, b); break;
    case 6: printf("(((%s%s) / %u | (%u) * 32) %% 8192)", cast, x, d, b + 3u); break;
    case 7: printf("((%s%s * 7 + %u - %u) %% %u)", cast, x, c + 9u, b, d); break;
    case 8: printf("((%s%s %% %u + %u) * 11 / 4)", cast, x, d, c); break;
    case 9: printf("(((%u <= %u) + %u * %u) ^ (%s%s >= %u))", c, b, b + 7u, b, cast, x, c); break;
    case 10: printf("(((%s%s & (%u | 4)) + %u * 7) >> %u)", cast, x, i % 97u, b, c); break;
    default: printf("((%s%s - %u) %s %u)", cast, x, b + 1u, op, c + 2u); break;
    }
    if (seed % 12u != 8u)
    {
        printf(" & 8191)");
    }
}

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 0u;
    const unsigned n = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 10) : 79u;
    static const unsigned count[] = { 7u, 8u, 9u, 15u, 16u, 17u, 23u, 31u, 32u, 33u, 48u, 63u, 64u, 65u, 127u };
    const unsigned terms = count[seed % (sizeof(count) / sizeof(count[0]))];
    static const char* const types[] = { "unsigned char", "short", "int", "long", "_Bool", "unsigned long long" };
    puts("enum { A = 9, B = 31, C = 4, D = 213, E = 47, F = 48, G = 9, H = 1, negative = -2 };");
    puts("enum Sums {");
    for (unsigned j = 0u; j < 4u; j++)
    {
        printf("    v%u = (", j);
        for (unsigned i = 0u; i < terms; i++)
        {
            if (i != 0u)
            {
                printf(" +\n");
            }
            if (j == 3u && i == terms - 2u)
            {
                printf("(1 + (4 * 7))");
            }
            else
            {
                term(seed + 14u * j, i, j == 2u && i + 2u == terms);
            }
        }
        puts("),");
    }
    puts("    after\n};");
    printf("static const %s values[] = {\n", types[(seed / 5u) % 6u]);
    for (unsigned i = 0u; i < n; i++)
    {
        term(seed, i, i == n * 3u / 4u && seed % 3u == 2u);
        puts(i + 1u < n || seed % 2u ? "," : "");
    }
    puts("};");
    puts("unsigned long long check(void)\n{\n"
         "    unsigned long long h = 13ull*v0 + 29ull*v1 + 31ull*v2 + 37ull*v3 + after;\n"
         "    for (unsigned i = 0; i < sizeof values / sizeof values[0]; i++)\n"
         "    {\n"
         "        h = h * 27917u + values[i];\n"
         "    }\n"
         "    return h;\n}");
    return 0;
}
