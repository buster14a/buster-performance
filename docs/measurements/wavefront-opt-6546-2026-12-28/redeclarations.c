// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Run in a new directory. 8 pointer types x 2 names declared first x 2 first
// uses x 4 orderings of the functions and declarations x 4 attributes.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool emit(unsigned n)
{
    static const char* const types[] = {
        "volatile int",
        "int",
        "_Atomic int",
        "volatile const int",
        "double",
        "struct S",
        "volatile struct S",
        "volatile unsigned short",
    };
    static const char* const attrs[] = {
        "",
        " __attribute__((const))",
        " __attribute__((returns_twice))",
        " __attribute__((noreturn))",
    };
    const unsigned kind = n % 8u;
    const unsigned order = n / 32u % 4u;
    const unsigned attr = n / 128u;
    const char first = n & 8u ? 'b' : 'a';
    const char other = n & 8u ? 'a' : 'b';
    const char left = n & 16u ? 'b' : 'a';
    const char right = n & 16u ? 'a' : 'b';
    const bool record = kind == 5u || kind == 6u;
    const char* const pre = record ? "" : "*";
    const char* const post = record ? "->x" : "";
    const char* const ret = kind == 4u ? "double" : "int";
    const char* const call_ret = attr == 3u ? "void" : "int";
    char name[64];
    snprintf(name, sizeof(name), "redecl%03u.c", n);
    FILE* const file = fopen(name, "w");
    bool ok = file != NULL;
    if (ok)
    {
        fprintf(file, "extern %s external(void)%s;\n"
                      "struct S { int x; double y; };\n"
                      "extern %s *%c;\n"
                      "extern __typeof__(%c) %c;\n"
                      "extern int items[];\n"
                      "extern __typeof__(items) original;\n",
                call_ret, attrs[attr], types[kind], first, first, other);
        if ((order & 1u) == 0u)
        {
            fprintf(file, "extern __typeof__(%c) %c;\n", other, first);
        }
        fputs("int before(void) { return items[0] ^ original[0]; }\n", file);
        if ((order & 2u) == 0u)
        {
            fputs("extern int items[7];\n", file);
        }
        fprintf(file, "static inline %s held(int tag) {\n"
                      "    (void)%s%c%s;\n"
                      "    (void)%s%c%s;\n"
                      "    return %s%c%s - %s%c%s + tag;\n"
                      "}\n",
                ret, pre, left, post, pre, right, post, pre, right, post, pre, right, post);
        if ((order & 1u) != 0u)
        {
            fprintf(file, "extern __typeof__(%c) %c;\n", other, first);
        }
        if ((order & 2u) != 0u)
        {
            fputs("extern int items[7];\n", file);
        }
        fprintf(file, "%s (*keep)(int) = held;\n"
                      "int after(void) { return items[6] ^ original[0] ^ (int)sizeof items; }\n"
                      "static inline int call(int tag) { %s }\n"
                      "int (*anchor)(int) = call;\n",
                ret, attr == 3u ? "external();" : "return external() ^ tag;");
        ok = !ferror(file);
        ok = fclose(file) == 0 && ok;
    }
    return ok;
}

int main(void)
{
    bool ok = true;
    for (unsigned n = 0u; n < 512u && ok; n += 1u)
    {
        ok = emit(n);
    }
    return ok ? 0 : 1;
}
