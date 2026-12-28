// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Place a static string table before or after a group of bodies with jump facts.
#include <stdio.h>
#include <stdlib.h>

static void table(unsigned n)
{
    puts("static const char* const text[] = {");
    for (unsigned pass = 0u; pass < 2u; pass += 1u)
    {
        for (unsigned i = 0u; i < n; i += 1u)
        {
            printf("    \"s%04u\",\n", i);
        }
    }
    puts("};");
}

static void bodies(void)
{
    puts("#define main check_joint");
    puts("#include \"mix3-joint.c\"");
    puts("#undef main");
    puts("static int through(int n)");
    puts("{");
    puts("    int score = 0;");
    puts("    if (n <= 0) goto out;");
    puts("    for (char a[n]; score == 0; )");
    puts("    {");
    puts("        int k = n;");
    puts("again:;");
    puts("        a[k - 1] = (char)k;");
    puts("        score += a[k - 1];");
    puts("        if (--k > 0) goto again;");
    puts("        goto out;");
    puts("    }");
    puts("out: return score;");
    puts("}");
}

int main(int argc, char** argv)
{
    const unsigned n = argc == 3 ? (unsigned)atoi(argv[1]) : 0u;
    const unsigned late = argc == 3 ? (unsigned)atoi(argv[2]) : 2u;
    const int ok = n > 0u && n <= 9999u && late <= 1u;
    if (ok)
    {
        if (late == 0u)
        {
            table(n);
        }
        bodies();
        if (late != 0u)
        {
            table(n);
        }
        puts("int main(void)");
        puts("{");
        puts("    if (check_joint() || through(7) != 28 || through(0) != 0) return 1;");
        printf("    for (unsigned i = 0; i < %uu; i += 1)\n", n * 2u);
        puts("    {");
        puts("        const char* s = text[i];");
        printf("        unsigned k = i %% %uu;\n", n);
        puts("        if (s[0] != 's' || s[5] != 0) return 2;");
        puts("        for (unsigned j = 4; j > 0; j -= 1)");
        puts("        {");
        puts("            if (s[j] != '0' + (int)(k % 10)) return 3;");
        puts("            k /= 10;");
        puts("        }");
        puts("    }");
        puts("    return 0;");
        puts("}");
    }
    return ok ? 0 : 1;
}
