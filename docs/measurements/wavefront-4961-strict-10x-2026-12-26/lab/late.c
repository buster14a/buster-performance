// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Untimed tests of declarative macro storage, redefinition, first read,
// header origin, guard/evaluation order and hash-directory conflicts.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned val(unsigned k)
{
    return (k * 73u + 13u) % 4000u;
}

static void name(char* buf, unsigned i, unsigned mode)
{
    static const char* const format[] = { "T%07u", "R_%07u", "S_long_identifier%07u", "Beyond_the_short_limit_%07u" };
    snprintf(buf, 48, format[mode], i);
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        abort();
    }
    const unsigned seed = (unsigned)strtoul(argv[2], NULL, 0) % 4096u;
    const unsigned n = (unsigned)strtoul(argv[3], NULL, 0);
    const int save = !strcmp(argv[1], "rebind");
    const int collision = !strcmp(argv[1], "dense");
    if (n < 10u || n > 8192u)
    {
        abort();
    }
    static char keys[8192][48];
    unsigned next = seed;
    puts("#define SHAPE_FIRST 1\n#define KEEP_TWO(a,b) ((a) + (b))\n"
         "#define A_HELPER_123 4\n#define OTHER_HELPER_123 A_HELPER_123\n"
         "#define EMPTY_NAME\n#define INDIRECT_PATH __LINE__\n"
         "#define AS_TEXT_(n) #n\n#define AS_TEXT(n) AS_TEXT_(n)");
    for (unsigned i = 0; i < n; ++i)
    {
        unsigned mode = collision ? 0u : (i & 3u);
        unsigned hash;
        do
        {
            name(keys[i], next++, mode);
            uint64_t k = 0;
            memcpy(&k, keys[i], 8);
            hash = (unsigned)((k * UINT64_C(0x9e3779b97f4a7c15)) >> 32);
        }
        while (collision && (hash & 2047u) != (seed & 2047u));
        if (i % 7u == 1u)
        {
            printf("#define %s (OTHER_HELPER_123 + %u)\n", keys[i], val(i));
        }
        else if (i % 7u == 2u)
        {
            printf("#define %s EMPTY_NAME\n", keys[i]);
        }
        else if (i % 7u == 3u)
        {
            printf("#define %s INDIRECT_PATH\n", keys[i]);
        }
        else if (i % 7u == 4u)
        {
            printf("#define %s %s\n", keys[i], keys[i - 4u]);
        }
        else
        {
            printf("#define %s %u\n", keys[i], val(i));
        }
    }
    puts("#line 100 \"late_input.h\"\nunsigned checksum(void){ unsigned x = 1u;");
    for (unsigned j = n; j; --j)
    {
        const unsigned i = j - 1u;
        const char* k = keys[i];
        if (save && i % 13u == 0u)
        {
            printf("#pragma push_macro(\"%s\")\n#undef %s\n#define %s 63\n"
                   "x += %s;\n#pragma pop_macro(\"%s\")\n", k, k, k, k, k);
        }
        if (i % 11u == 1u)
        {
            printf("#if !defined(%s)\n#error expected\n#endif\n", k);
        }
        if (i % 7u == 0u)
        {
            printf("#if %s != %u\n#error badvalue\n#endif\n", k, val(i));
        }
        if (i % 7u == 2u)
        {
            printf("x += (unsigned)sizeof(AS_TEXT(%s));\n", k);
        }
        else
        {
            printf("x = x * 7u + (unsigned)KEEP_TWO(%s,1);\n", k);
        }
        if (i % 9u == 0u)
        {
            printf("#undef %s\n#ifdef %s\n#error leftover\n#endif\n"
                   "#define %s(v) ((v) + 71u)\nx += %s(9u);\n#undef %s\n", k, k, k, k, k);
        }
    }
    puts("return x;}");
    return ferror(stdout) != 0;
}
