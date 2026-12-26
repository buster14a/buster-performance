// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Differential, untimed stress for simultaneous short-token lookup. Generate
// 8-byte names sharing a physical slot but each with its own 38-bit suffix.
// Also change macro state and line aliases while using those spellings.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

static const char alphabet[] = "_0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
static char names[4096][9];

static uint32_t slot(const char* name)
{
    uint64_t word = 0u;
    for (unsigned i = 0u; name[i]; ++i)
    {
        const char* p = strchr(alphabet, name[i]);
        word |= (uint64_t)(p - alphabet + 1) << (6u * i);
    }
    return (unsigned)((word * UINT64_C(0x79b97f4a7c150000)) >> 54);
}

int main(int argc, char** argv)
{
    if (argc != 4)
    {
        abort();
    }
    const unsigned seed = (unsigned)strtoul(argv[2], NULL, 0);
    const unsigned count = (unsigned)strtoul(argv[3], NULL, 0);
    const bool crowded = !strcmp(argv[1], "collision");
    const bool changing = !strcmp(argv[1], "flip");
    if (count < 4u || count > 4096u)
    {
        abort();
    }
    uint64_t sequence = 12345678u + seed;
    for (unsigned i = 0u; i < count; ++i)
    {
        uint32_t attempts = 0u;
        do
        {
            uint64_t k = sequence++;
            names[i][0] = 'Q';
            for (unsigned j = 1u; j <= 7u; ++j)
            {
                names[i][j] = alphabet[k % 63u];
                k /= 63u;
            }
            if (++attempts > 100000u)
            {
                abort();
            }
        }
        while (crowded && slot(names[i]) != (seed & 1023u));
    }
    puts("enum Spelling {");
    for (unsigned i = 0u; i < count; ++i)
    {
        printf("%s = %u,\n", names[i], (seed ^ (i * 13u)) & 0x7fffu);
    }
    puts("};\nunsigned checksum(void)\n{\n    unsigned n = 1u, nn = 2u, nnn = 3u, nnnn = 4u;\n"
         "    unsigned nnnnn = 5u, nnnnnn = 6u, nnnnnnn = 7u, nnnnnnnn = 8u;\n"
         "    unsigned acc = n + nn + nnn + nnnn + nnnnn + nnnnnn + nnnnnnn + nnnnnnnn;");
    for (unsigned i = 0u; i < count; ++i)
    {
        const char* a = names[i];
        const char* b = names[(i + 1u) % count];
        const char* c = names[(i + 3u) % count];
        if (changing)
        {
            printf("#define %s __LINE__\n", a);
            printf("    acc = (acc + %s + %s + %s) * 31u;\n", a, b, a);
            printf("#undef %s\n#define %s %s\n", a, a, b);
            printf("    acc = (acc + %s + %s + %s) * 29u;\n", c, a, a);
            printf("#undef %s\n", a);
        }
        printf("    acc = acc * 7u + %s + %s + %s - %s + %s + %s;\n", a, b, c, a, b, a);
        printf("    acc ^= (%s * 31u + %s * 17u + %s) ^ (n + nn + nnn + nnnn + nnnnn + nnnnnn + nnnnnnn + nnnnnnnn);\n", c, b, a);
    }
    puts("    return acc;\n}");
    return ferror(stdout) != 0;
}
