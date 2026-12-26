// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Move an unselected duplicate association past the fixed comparison prefix.
#include <stdio.h>
#include <stdlib.h>

static void unit(unsigned first, unsigned last)
{
    printf("int f(void) { return _Generic(0, ");
    for (unsigned i = 1; i < first; ++i)
    {
        printf("int (*)[%u]: 0, ", i);
    }
    printf("int (*)[%u]: 1, int (*)[%u]: 2, default: 3); }", first, last);
}

int main(void)
{
    puts("# family\tid\tC17\tkind\tinvalid unit\tvalid control");
    const unsigned positions[] = { 1, 127, 128, 129, 130, 192 };
    for (unsigned i = 0; i < sizeof(positions) / sizeof(*positions); ++i)
    {
        const unsigned n = positions[i];
        printf("generic\tgeneric-duplicate-%u\t6.5.1.1p2\tconstraint\t", n);
        unit(n, n);
        putchar('\t');
        unit(n, n + 1);
        putchar('\n');
    }
    return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
}
