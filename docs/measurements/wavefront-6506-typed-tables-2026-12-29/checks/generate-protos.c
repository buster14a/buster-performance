// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// First references precede definitions. Each branch of the generator
// changes which list lengths, names and results fall in the same block.
typedef struct Proto Proto;
struct Proto
{
    const char* type;
    const char* list;
    const char* args;
    const char* body;
    const char* read;
};

static const Proto shapes[] = {
    { "int", "void", "", "return 43;", "" },
    { "char", "void", "", "return 47;", "" },
    { "short", "void", "", "return -323;", "" },
    { "V", "J a, J b", "13, 8", "return (V)(5 * a + b);", "" },
    { "unsigned", "int a", "17", "return (unsigned)a * 9;", "" },
    { "double", "void", "", "return 328.75;", "" },
    { "C*", "C* p, int a", "text, 1", "return p + a;", "[1]" },
    { "void*", "P* a", "&point", "return a;", " != 0" },
    { "P", "void", "", "return point;", ".y" },
    { "P*", "int x", "2", "return x == 2 ? &point : (P*)0;", "->x" },
    { "D", "double a, int b, short c", "2.5, 5, 3", "return a * b + c;", "" },
    { "int", "int (*f)(int), int a", "twice, 5", "return f(a);", "" },
    { "float", "float a, int b, float c, int d", "1.5f, 4, 3.25f, 1", "return a * b + c + d;", "" },
    { "J", "int a, int b, int c, int d, int e, int f, int g", "1, 2, 3, 4, 5, 6, 7", "return a + d + g;", "" },
    { "int", "const int a, const int b, int c, int d, int e, int f, int g, int h, int i, int j",
      "1,2,3,4,5,6,7,8,9,10", "return a + c + j;", "" },
    { "int", "int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k",
      "1,2,3,4,5,6,7,8,9,10,11", "return a + d + k;", "" },
};

static const Proto* which(unsigned seed, unsigned i)
{
    const unsigned span = seed & 8u ? 16u : seed & 4u ? 3u : 12u;
    return &shapes[(seed + i * (1u + 2u * ((seed / 16u) % 4u))) % span];
}

static bool internal(unsigned seed, unsigned i)
{
    return ((seed + i) % 5u) < 2u;
}

int main(int argc, char** argv)
{
    int rc = 1;
    if (argc == 3)
    {
        const unsigned seed = (unsigned)strtoul(argv[1], NULL, 10);
        const unsigned n = (unsigned)strtoul(argv[2], NULL, 10);
        const unsigned jump = n > 160u ? n / 73u : 1u;
        if ((seed & 64u) != 0u)
        {
            puts("#include \"a.c\"\n#include \"b.c\"\n#include \"c.c\"");
        }
        puts("typedef unsigned char C; typedef double D; typedef long long J; typedef short V;");
        puts("typedef struct P { int x; int y; } P; static P point = { 19, 25 };");
        puts("static C text[] = { 0, 1, 30, 40 }; static int twice(int x) { return x * 2; }");
        for (unsigned j = 0u; j < seed % 64u; ++j)
        {
            puts(";");
        }
        for (unsigned i = 0u; i < n; ++i)
        {
            const Proto* const s = which(seed, i);
            const bool use = i % jump == 0u;
            const char* const storage = use && internal(seed, i) ? "static " : i % 2u == 0u ? "extern " : "";
            const char* const attr = (seed & 1u) != 0u && i % 17u == 13u ? " __attribute__((unused))" : "";
            if ((seed & 2u) != 0u && i % 19u == 9u)
            {
                printf("%s%s (f%u)(%s);\n", storage, s->type, i, s->list);
            }
            printf("%s%s f%u(%s)%s;\n", storage, s->type, i, s->list, attr);
            if ((seed & 16u) != 0u && i % 13u == 8u)
            {
                printf("%s%s f%u(%s);\n", storage, s->type, i, s->list);
            }
            if ((seed & 32u) != 0u && i % 29u == 17u)
            {
                printf("extern int unspecified%u(); typedef int (*callback%u)(int);\n", i, i);
            }
        }
        puts("unsigned long long check(void) { unsigned long long value = 137;");
        for (unsigned i = 0u; i < n; i += jump)
        {
            const Proto* const s = which(seed, i);
            printf("value = 113 * value + (long)(f%u(%s)%s);\n", i, s->args, s->read);
        }
        puts("return value; }");
        for (unsigned i = 0u; i < n; i += jump)
        {
            const Proto* const s = which(seed, i);
            printf("%s%s f%u(%s) { %s }\n", internal(seed, i) ? "static " : "", s->type, i, s->list, s->body);
        }
        rc = 0;
    }
    return rc;
}
