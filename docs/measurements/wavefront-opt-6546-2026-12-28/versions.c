// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// A held inline sees an incomplete array. After completion the same
// _Generic expression must choose the other association (C17 6.7.6.2).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void complete(unsigned i)
{
    printf("int a%u[2] = { %u };\n", i, i+1u);
}

int main(int argc, char** argv)
{
    if (argc != 3 || (strcmp(argv[2], "together") && strcmp(argv[2], "apart")))
    {
        return 2;
    }
    unsigned n = (unsigned)strtoul(argv[1], NULL, 10);
    if (!n || n > 4096)
    {
        return 2;
    }
    int apart = !strcmp(argv[2], "apart");
    for (unsigned i = 0; i < n; ++i)
    {
        printf("extern int a%u[];\n", i);
    }
    for (unsigned i = 0; i < n; ++i)
    {
        printf("static inline int f%u(void) { return %u + a%u[0] + _Generic(&a%u, int (*)[3]: 1, default: 0)",
               i, i, i, i);
        if (i)
        {
            printf(" + _Generic(&a%u, int (*)[3]: 2, default: 0)", i-1u);
        }
        puts("; }");
        if (apart)
        {
            complete(i);
        }
    }
    if (!apart)
    {
        for (unsigned i = 0; i < n; ++i)
        {
            complete(i);
        }
    }
    puts("int (*const live[])(void) = {");
    for (unsigned i = 0; i < n; ++i)
    {
        printf("f%u,\n", i);
    }
    puts("};");
    puts("int main(void) {");
    printf("    for (int i = 0; i < %u; ++i) if (live[i]() != 2*i + 2%s) return 1;\n",
           n, apart ? "" : " + (i ? 2 : 0)");
    printf("    return _Generic(&a0, int (*)[3]: 1, default: 0) || _Generic(&a%u, int (*)[3]: 1, default: 0);\n", n-1u);
    puts("}");
    return ferror(stdout) ? 1 : 0;
}
