// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See buster LICENSE and LICENSING.md.

// Start a table on each side of both literal-pool limits. The primary key is
// the full object, which includes the choice of relocation offsets.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 0u;
    const unsigned rows = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 10) : 71u;
    const unsigned variant = seed % 128u;
    const unsigned count = variant < 80u ? 32u : 56u + variant % 16u;
    const unsigned bytes = variant < 80u ? 1976u + variant : count * 5u;
    const unsigned pairs = seed / 128u % 2u;
    puts("const char *const prefix[] = {");
    for (unsigned i = 0u; i < count; i++)
    {
        const unsigned n = bytes / count + (i < bytes % count);
        printf("\"%02u", i);
        for (unsigned j = 3u; j < n; j++)
        {
            putchar('a' + (i + j) % 26u);
        }
        puts("\",");
    }
    puts("};\nstruct Row { const char *s; unsigned n; };");
    puts("#define FIXED \"abc\"");
    puts(pairs ? "#define ENTRY(s) {s, sizeof(s) - 1}" : "#define ENTRY(s) s");
    puts(pairs ? "const struct Row items[] = {" : "const char *const items[] = {");
    static const char* const values[] = {
        "FIXED", "\"abc\"", "\"abc\"", "\"\"", "\"a\\000b\"", "\"a\\x00\" \"b\"",
        "\"\\141bc\"", "u8\"abc\"", "\"ab\" \"c\"",
        "\"abcdefghijklmnopqrstuvwx0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ?#@\"",
        "\"abcdefghijklmnopqrstuvwx0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ?#@!\"",
        "\"abcdefghijklmnopqrstuvwx0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ?#@!!\"",
    };
    for (unsigned i = 0u; i < rows; i++)
    {
        printf("ENTRY(%s),\n", values[(i + variant) % (sizeof(values) / sizeof(values[0]))]);
    }
    puts("};\nunsigned long long check(void) {");
    puts("unsigned long long x=0; for(unsigned i=0;i<sizeof(prefix)/sizeof(*prefix);i++) x=x*131u+prefix[i][1];");
    puts("for (unsigned i=0;i<sizeof(items)/sizeof(*items);i++) {");
    puts(pairs ? "for(unsigned j=0;j<=items[i].n;j++) x=x*131u+(unsigned char)items[i].s[j];" :
                 "x=x*131u+(unsigned char)items[i][0];");
    puts("} return x; }");
    return ferror(stdout) != 0;
}
