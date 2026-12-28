// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Find a seven-bit transition index. This enumerates token codes, not source text.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef __uint128_t Slots;
static const unsigned kind[] = {
    32, 61, 58, 46, 56, 57, 52, 50, 47, 45, 24,
    16, 17, 18, 19, 20, 21, 22, 23, 25, 26, 28,
    0, 1, 2
};
static const unsigned want[] = {
    1023u, (1u << 5) | (1u << 6) | (1u << 10), 1u << 4, 1u << 5,
    1u << 7, 1u << 8, 1u << 9, 1u << 7
};
static const char column[] = "=>+-<&|:";
static unsigned code[25];
static unsigned shift[8];
static Slots head;
static Slots wanted[8];
static unsigned attempts;
static Slots rotate(Slots bits, unsigned by)
{
    return (bits << by) | (bits >> (128u - by));
}

static int place(unsigned i, Slots occupied, Slots final)
{
    int found = i == 8u;
    if (!found && ++attempts < 10000u)
    {
        for (unsigned j = 1u; j < 128u && !found; j++)
        {
            const Slots result = rotate(wanted[i], j);
            const Slots all = rotate(head, j);
            if ((result & occupied) == 0u && (final & all) == 0u)
            {
                shift[i] = j;
                found = place(i + 1u, occupied | all, final | result);
            }
        }
    }
    return found;
}

int main(void)
{
    int found = 0;
    for (unsigned marks = 0u; marks < (1u << 22u) && !found; marks++)
    {
        head = 0;
        for (unsigned k = 0; k < 25; k++)
        {
            code[k] = kind[k] | ((marks >> k & 1u) << 6);
            head |= (Slots)1u << code[k];
        }
        for (unsigned i = 0; i < 8; i++)
        {
            wanted[i] = 0;
            for (unsigned k = 0; k < 11; k++)
            {
                if ((want[i] >> k & 1u) != 0u)
                {
                    wanted[i] |= (Slots)1u << code[k];
                }
            }
        }
        attempts = 0;
        found = place(0, head, 0);
        if (found)
        {
            printf("marks %u\n", marks);
            for (unsigned i = 0; i < 8; i++)
            {
                printf("%c %u\n", column[i], shift[i]);
            }
        }
    }
    return !found;
}
