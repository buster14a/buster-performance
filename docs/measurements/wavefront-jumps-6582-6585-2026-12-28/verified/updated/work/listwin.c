// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Vary both the name and the close around the relative 64-token boundaries.
// The second list reads through a pointer left by the preceding iteration.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned n = argc == 3 ? (unsigned)atoi(argv[1]) : 256u;
    const unsigned indirect = argc == 3 ? (unsigned)atoi(argv[2]) : 2u;
    const int ok = n < 128u && indirect < 2u;
    if (ok)
    {
        puts("int f(int k, int x) { int sum = 0; int *p = 0;");
        if (indirect)
        {
            puts("void *t = &&again;");
        }
        puts("again:;");
        printf("int a[4] = {{%s1", (n & 1u) ? "+" : "");
        for (unsigned i = 0; i < n / 2u; ++i)
        {
            printf("+0");
        }
        printf("}}, b[4] = {%s", (n & 1u) ? "+" : "");
        for (unsigned i = 0; i < n / 2u; ++i)
        {
            printf("0+");
        }
        puts("(p ? p[3] + x : 1), 0, 0, 7};");
        puts("p = b; sum = sum * 10 + b[0] + a[0] - 1;");
        printf("if (--k) goto %s; return sum; }\n", indirect ? "*t" : "again");
        puts("int main(void) { return f(3, 1) != 188; }");
    }
    return ok ? 0 : 1;
}
