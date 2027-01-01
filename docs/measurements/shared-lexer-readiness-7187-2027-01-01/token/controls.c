// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// C17 controls for all 64 byte alignments and many small tile boundaries.
// Every declaration is unique. The largest constant is below INT_MAX even
// on a 16-bit implementation. No calls, unspecified evaluation order or UB.
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static const char* const gaps[] = {
        " ",
        "/**/",
        "\t",
        " \\\n ",
    };
    puts("#define NAME(a,b) a ## b\n#define WRAP(x) ((x) + (x))\n#define PLUS +\n#define ID(x) x");
    for (unsigned i = 0; i < 256; i += 1)
    {
        printf("int NAME(cell_,%u) = WRAP(", i);
        const long here = ftell(stdout);
        if (here < 0)
        {
            fputs("redirect stdout to a regular file\n", stderr);
            exit(2);
        }
        const unsigned pad = (i - (unsigned)here) & 63;
        printf("%*sID(%u) PLUS%s+ 0x%X);\n", (int)pad, "", i + 1, gaps[i / 64], i + 32);
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? 0 : 2;
}
