// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Add unused declarations ahead of exactly the same code. Each size is a fresh translation unit.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static void emit_unused(FILE* file, unsigned kind, unsigned i)
{
    if (kind == 0u)
    {
        fprintf(file, "extern int api%04u(int, double, const char*);\n", i);
    }
    else if (kind == 3u)
    {
        fprintf(file, "static inline int step%04u(int n, int a[static 4]) { return a[0] + n; }\n", i);
    }
    else if (kind == 4u)
    {
        fprintf(file, "extern int object%04u;\n", i);
    }
    else if (kind == 5u)
    {
        fprintf(file, "typedef unsigned long Alias%04u;\n", i);
    }
    else if (kind == 6u)
    {
        static const char* const types[] = {
            "int", "unsigned", "char", "signed char", "unsigned char", "long", "unsigned long",
            "long long", "unsigned long long", "short", "unsigned short", "float", "double",
        };
        fprintf(file, "extern %s object%04u;\n", types[i % (sizeof(types) / sizeof(*types))], i);
    }
    else
    {
        fprintf(file, "typedef int (*action%04u)(const int* restrict);\n", i);
        fprintf(file, "struct row%04u { int x; volatile int y; action%04u visit; };\n", i, i);
        fprintf(file, "extern int act%04u(struct row%04u*, int[static 4], action%04u);\n", i, i, i);
        if (kind == 2u)
        {
            fprintf(file, "enum { bytes%04u = sizeof(struct row%04u) };\n", i, i);
        }
    }
}

static void generate(unsigned kind, unsigned count)
{
    static const char* const cases[] = { "plain", "declarations", "complete", "inline", "globals", "aliases", "scalars" };
    char header[64];
    char unit[64];
    snprintf(header, sizeof(header), "%s-%04u.h", cases[kind], count);
    snprintf(unit, sizeof(unit), "%s-%04u.c", cases[kind], count);
    FILE* const file = fopen(header, "w");
    FILE* const body = fopen(unit, "w");
    if (file == NULL || body == NULL)
    {
        perror("creating input");
        exit(1);
    }
    for (unsigned i = 0u; i < count; i += 1u)
    {
        emit_unused(file, kind, i);
    }
    fprintf(body, "#include \"%s\"\n", header);
    fputs("typedef int (*Action)(const int* restrict);\n"
          "struct Row { int x; volatile int y; Action visit; };\n"
          "extern int act(struct Row*, int[static 4], Action);\n"
          "int entry(struct Row* p, int a[static 4]) {\n"
          "    return act(p, a, p->visit) + p->y;\n"
          "}\n", body);
    if (ferror(file) || ferror(body) || fclose(file) != 0 || fclose(body) != 0)
    {
        perror("writing input");
        exit(1);
    }
}

int main(void)
{
    static const unsigned counts[] = { 0u, 32u, 256u, 1024u, 4096u };
    for (unsigned kind = 0u; kind < 7u; kind += 1u)
    {
        for (unsigned n = 0u; n < sizeof(counts) / sizeof(*counts); n += 1u)
        {
            generate(kind, counts[n]);
        }
    }
    return 0;
}
