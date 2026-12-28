// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Use vector-valued list elements, including one starting with a scalar.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned mode = argc == 4 ? (unsigned)atoi(argv[1]) : 6u;
    const unsigned pad = argc == 4 ? (unsigned)atoi(argv[2]) : 999999u;
    const unsigned braced = argc == 4 ? (unsigned)atoi(argv[3]) : 2u;
    const int ok = braced < 2u && mode < 6u && pad <= 160000u;
    if (ok)
    {
        puts("typedef int V __attribute__((vector_size(16)));");
        puts("typedef struct { V head, tail; } Pair;");
        puts("int f(int n, V x)");
        puts("{");
        puts("    int score = 0;");
        puts("    Pair* alias = 0;");
        puts("first:;");
        puts(braced ? "    Pair once = { { 2 * x }, { x } };" : "    Pair once = { 2 * x, x };");
        puts("    score += once.head[0] + once.tail[3];");
        puts("again:;");
        puts(braced ? "    Pair value = { { alias ? alias->tail + n : x + n }, { x } };" :
                      "    Pair value = { alias ? alias->tail + n : x + n, x };");
        puts("    alias = &value;");
        puts("    score += value.head[1] + value.tail[2];");
        if (mode == 0u)
        {
            puts("    if (n > 0) goto done;");
        }
        else if (mode == 2u)
        {
            puts("    void* dest = &&again;");
            puts("    if (--n > 0) goto *dest;");
        }
        else
        {
            puts("    if (--n > 0) goto again;");
        }
        if (mode == 3u)
        {
            puts("    __asm__(\"mfence\");");
        }
        else if (mode == 4u)
        {
            puts("    int bad[2] = { x, 1 };");
        }
        else if (mode == 5u)
        {
            puts("    int bad[2] = { value, 1 };");
        }
        for (unsigned i = 0u; i < pad; i += 1u)
        {
            putchar(';');
            if (i % 80u == 79u)
            {
                putchar('\n');
            }
        }
        puts("\ndone: return score;");
        puts("}");
        puts("int main(void)");
        puts("{");
        puts("    V x = { 3, 4, 5, 6 };");
        printf("    return f(4, x) != %u || f(1, x) != 22;\n", mode == 0u ? 25u : 58u);
        puts("}");
    }
    return ok ? 0 : 1;
}
