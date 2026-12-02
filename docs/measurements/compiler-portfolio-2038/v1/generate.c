// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// Run in the empty fixture directory. Output depends only on these loop bounds.
enum { HEADERS = 32, DECLARATIONS = 32, UNITS = 64 };

static FILE* output(const char* name)
{
    FILE* file = fopen(name, "w");
    if (file == NULL)
    {
        perror(name);
        exit(1);
    }
    return file;
}

static void finish(FILE* file)
{
    const bool failed = ferror(file) != 0;
    if (fclose(file) != 0 || failed)
    {
        perror("writing fixture");
        exit(1);
    }
}

static void generate_headers(void)
{
    FILE* source = output("headers.c");
    FILE* expected = output("headers.expected");
    fprintf(source, "#include \"header-%02d.h\"\n", HEADERS - 1);
    for (int i = 0; i < HEADERS; i += 1)
    {
        char name[32];
        snprintf(name, sizeof(name), "header-%02d.h", i);
        FILE* header = output(name);
        fprintf(header, "#ifndef HEADER_%d\n#define HEADER_%d\n", i, i);
        if (i != 0)
        {
            fprintf(header, "#include \"header-%02d.h\"\n", i - 1);
        }
        fprintf(header, "#define VALUE_%d(v) enum { value_##v = v };\n", i);
        for (int j = 0; j < DECLARATIONS; j += 1)
        {
            const int tag = i * DECLARATIONS + j;
            fprintf(header, "VALUE_%d(%d)\n", i, tag);
            fprintf(expected, "enum{value_%d=%d};\n", tag, tag);
        }
        fputs("#endif\n", header);
        finish(header);
    }
    finish(expected);
    finish(source);
}

static void generate_units(void)
{
    FILE* main_file = output("unit-main.c");
    FILE* large = output("large.c");
    for (int i = 0; i < UNITS; i += 1)
    {
        char name[32];
        snprintf(name, sizeof(name), "unit-%02d.c", i);
        FILE* unit = output(name);
        fprintf(unit, "int unit_%d(int x) { return x + %d; }\n", i, i);
        fprintf(main_file, "int unit_%d(int);\n", i);
        for (int j = 0; j < 16; j += 1)
        {
            fprintf(large, "unsigned large_%d(unsigned x) { return (x ^ %uu) + (x >> 3); }\n", i * 16 + j, i * 16 + j);
        }
        finish(unit);
    }
    fputs("int main(void) { int x = 0;\n", main_file);
    for (int i = 0; i < UNITS; i += 1)
    {
        fprintf(main_file, "x = unit_%d(x);\n", i);
    }
    fputs("return x == 2016 ? 42 : 1; }\n", main_file);
    finish(main_file);
    finish(large);
}

int main(void)
{
    generate_headers();
    generate_units();
    return 0;
}
