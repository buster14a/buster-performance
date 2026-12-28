// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compare complete walks of a captured body with growing numbers of alignments.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned n = argc == 3 ? (unsigned)atoi(argv[1]) : 0u;
    const unsigned mode = argc == 3 ? (unsigned)atoi(argv[2]) : 9u;
    const int ok = n != 0u && n <= 2048u && mode <= 3u;
    if (ok)
    {
        puts("int f(int k, int x) { int sum = 0;");
        puts("top:;");
        for (unsigned i = 0; i < n; i += 1u)
        {
            printf("    %sint a%u[4] = { %s };\n", mode == 0u ? "" : "_Alignas(16) ", i,
                   mode < 2u ? "x" : "_Generic(x, int: x, default: 0)");
        }
        if (mode == 3u)
        {
            puts("    __asm__(\"mfence\");");
        }
        printf("    sum += a%u[0]; if (--k > 0) goto top; return sum; }\n", n - 1u);
        puts("int main(void) { return f(4, 3) != 12; }");
    }
    return ok ? 0 : 1;
}
