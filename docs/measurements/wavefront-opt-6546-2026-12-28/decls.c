// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// 8 ways of naming a type, 6 function attributes, 4 orders and 8 chain lengths.
// Run in a new directory. Pass 'plain' to omit the volatile qualifier.
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

static bool emit(uint32_t n, bool plain)
{
    static const char* const shapes[] = {
        "T0",
        "__typeof__(*ptr)",
        "__typeof__(data[0])",
        "__typeof__((datum))",
        "__typeof__(box->value)",
        "__typeof__(*(&datum))",
        "__typeof__(*get())",
        "__typeof__(data[2])",
    };
    static const char* const attrs[] = {
        "",
        " __attribute__((const))",
        " __attribute__((pure))",
        " __attribute__((returns_twice))",
        " __attribute__((cold))",
        " __attribute__((noreturn))",
    };
    static const uint32_t depths[] = {
        1u,
        9u,
        62u,
        63u,
        64u,
        65u,
        85u,
        173u,
    };
    const uint32_t shape = n % 8u;
    const uint32_t attr = (n / 8u) % 6u;
    const uint32_t order = (n / 48u) % 4u;
    const uint32_t depth = depths[n / 192u];
    const char* const ret = attr == 5u ? "void" : "int";
    char name[64];
    snprintf(name, sizeof(name), "decl%04u.c", n);
    FILE* const file = fopen(name, "w");
    bool ok = file != NULL;
    if (ok)
    {
        fprintf(file, "extern %s f4(void)%s;\n", ret, order == 2u ? "" : attrs[attr]);
        fputs("extern int a1, w17;\n", file);
        fputs(plain ? "typedef int T0;\n" : "typedef volatile int T0;\n", file);
        fputs("struct Q { T0 value; long w; };\n"
              "extern struct Q *box;\n"
              "extern T0 data[], *ptr, datum;\n"
              "extern T0 *get(void);\n", file);
        fprintf(file, "typedef %s T1;\n", shapes[shape]);
        for (uint32_t j = 1u; j < depth; j += 1u)
        {
            fprintf(file, "typedef T%u T%u;\n", j, j + 1u);
        }
        fprintf(file, "typedef T%u *Left;\ntypedef T%u Right[3];\n", depth, (depth + 1u) / 2u);
        fputs("typedef int (*Select)(Left restrict, Right);\n"
              "extern int pair(Left, Right);\n"
              "extern T0 data[5];\n", file);
        if (order == 1u || order == 2u)
        {
            fprintf(file, "extern %s f4(void)%s;\n", ret, order == 2u ? attrs[attr] : "");
        }
        fputs("static inline int u(int x) { ", file);
        if (attr == 5u)
        {
            fputs("f4();", file);
        }
        else
        {
            fputs("return f4() ^ x;", file);
        }
        fputs(" }\nint (*k)(int) = u;\n", file);
        if (order == 3u)
        {
            fprintf(file, "extern %s f4(void);\n", ret);
        }
        fputs("Select callback = pair;\n"
              "int g(Left p, Right q) { (void)*p; return *p - *p + callback(p, q); }\n"
              "int h(int x) { int f4 = x; return f4 + (int)sizeof(data); }\n"
              "int r(T0 *p) { return pair(p, data) ^ *p; }\n", file);
        ok = !ferror(file);
        ok = fclose(file) == 0 && ok;
    }
    return ok;
}

int main(int argc, char** argv)
{
    const bool plain = argc == 2 && strcmp(argv[1], "plain") == 0;
    bool ok = argc == 1 || plain;
    for (uint32_t n = 0u; n < 1536u && ok; n += 1u)
    {
        ok = emit(n, plain);
    }
    return ok ? 0 : 1;
}
