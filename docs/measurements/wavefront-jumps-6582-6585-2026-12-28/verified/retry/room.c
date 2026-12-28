// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Print a function for the first draft's 8,192-instruction boundary, then a caller.
// Each ++*p contributes eight instructions. The optional prefix shifts the last load.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned increments = argc == 4 ? (unsigned)atoi(argv[1]) : 0u;
    const unsigned prefix = argc == 4 ? (unsigned)atoi(argv[2]) : 0u;
    const unsigned pad = argc == 4 ? (unsigned)atoi(argv[3]) : 0u;
    const int ok = increments > 0u && increments < 2048u && prefix < 16u && pad < 64u;
    if (ok)
    {
        puts("short g, *p = &g;");
        puts("volatile int side;");
        puts("typedef struct { int a, b; } Pair;");
        puts("int retry(int n)");
        puts("{");
        for (unsigned i = 0u; i < pad; i += 1u)
        {
            puts("    ;");
        }
        puts("    int sum = 0;");
        puts("    Pair* alias = 0;");
        puts("    if (n < 0) goto again;");
        puts("    Pair once = { n, 2 };");
        puts("    sum += once.a + once.b;");
        puts("again:;");
        puts("    Pair twice = { alias ? alias->b + n : 1, 7 };");
        puts("    alias = &twice;");
        puts("    sum += twice.a;");
        puts("    if (--n > 0) goto again;");
        for (unsigned i = 0u; i < prefix; i += 1u)
        {
            puts("    side = sum + side;");
        }
        puts("    return sum + (");
        for (unsigned i = 0u; i < increments; i += 1u)
        {
            puts("        ++*p,");
        }
        puts("        *p);");
        puts("}");
        puts("int main(void)");
        puts("{");
        printf("    if (retry(3) != %u || g != %u) return 1;\n", increments + 23u, increments);
        printf("    if (retry(1) != %u || g != %u) return 2;\n", 2u * increments + 4u, 2u * increments);
        printf("    if (retry(-1) != %u || g != %u) return 3;\n", 3u * increments + 1u, 3u * increments);
        puts("    return 0;");
        puts("}");
    }
    return ok ? 0 : 1;
}
