// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Place a jump after many __LINE__ expansions. Print the result in one translation unit.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned n = argc == 3 ? (unsigned)atoi(argv[1]) : 0u;
    const unsigned mode = argc == 3 ? (unsigned)atoi(argv[2]) : 9u;
    const int ok = n > 0u && n <= 12000u && mode <= 6u;
    if (ok)
    {
        puts("extern int printf(const char*, ...);");
        puts("typedef struct { int a, b; } Pair;");
        puts("#define LINE __LINE__");
        puts("#define INTO(z) goto z");
        puts("static inline __attribute__((used)) unsigned before(void) { return LINE; }");
        puts("static unsigned run(int n)");
        puts("{");
        puts("    unsigned h = 1u;");
        for (unsigned i = 0u; i < n; i += 1u)
        {
            printf("    h = h * 33u + %s;\n", (i & 1u) != 0u ? "__LINE__" : "LINE");
        }
        if (mode == 0u || mode == 1u)
        {
            puts("    Pair* p = 0;");
            puts("    if (n < 0) INTO(again);");
            puts("    Pair once = { n, 2 };");
            puts("    h += (unsigned)(once.a + once.b);");
            puts("again:;");
            puts("    Pair twice = { p ? p->b + n : 1, 7 };");
            puts("    h += (unsigned)twice.a;");
            puts("    p = &twice;");
            puts("    if (--n > 0) INTO(again);");
            if (mode == 1u)
            {
                puts("    __asm__(\"mfence\");");
            }
        }
        else if (mode == 2u || mode == 3u)
        {
            puts(mode == 2u ? "    if (n <= 0) INTO(done);" : "    if (n <= 0) INTO(again);");
            puts("    for (char a[n]; n > 0; )");
            puts("    {");
            puts("again:;");
            puts("        a[n - 1] = (char)n;");
            puts("        h += (unsigned)a[n - 1];");
            puts("        if (--n > 0) INTO(again);");
            puts("        INTO(done);");
            puts("    }");
            puts("done:;");
        }
        else if (mode == 4u)
        {
            puts("    switch (n) {");
            puts("        case 1:;");
            puts("        char a[n];");
            puts("        case 2: a[0] = 1; h += (unsigned)a[0];");
            puts("    }");
        }
        else if (mode == 5u)
        {
            puts("    if (n < 0) INTO(done);");
            puts("    done: h += 1u;");
            puts("    done: h += 2u;");
        }
        else
        {
            puts("    void* dest = &&done;");
            puts("    {");
            puts("        char a[n];");
            puts("        a[0] = 1;");
            puts("        h += (unsigned)a[0];");
            puts("        goto *dest;");
            puts("    }");
            puts("done:;");
        }
        puts("    return h;");
        puts("}");
        puts("static inline __attribute__((used)) unsigned after(void) { return LINE; }");
        puts("int main(void)");
        puts("{");
        puts("    printf(\"%u %u %u\\n\", before(), run(3), after());");
        puts("    return 0;");
        puts("}");
    }
    return ok ? 0 : 1;
}
