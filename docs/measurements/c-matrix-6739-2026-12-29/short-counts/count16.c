// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// No zero operands. Use the same input for runtime, result type and integer constant contexts.
#if BUSTER_CASE == 1
#define COUNT __builtin_clzs
#define EXPECT 3
#elif BUSTER_CASE == 2
#define COUNT __builtin_ctzs
#define EXPECT 2
#else
#error "define BUSTER_CASE"
#endif

#if BUSTER_CHECK == 1
unsigned char witness[] = {
    97,
    sizeof(COUNT((unsigned short)0x1004)),
    _Generic(COUNT((unsigned short)0x1004), int: 1, unsigned short: 2, default: 3),
    98
};
#elif BUSTER_CHECK == 2
_Static_assert(COUNT((unsigned short)0x1004) == EXPECT, "nonzero short");
#elif BUSTER_CHECK == 3
static volatile unsigned short values[] = {0x1004, 1, 0x8000, 0x0100, 0x00f0, 0xffff};
static const int expected[2][6] = {
    {3, 15, 0, 7, 8, 0},
    {2, 0, 15, 8, 4, 0}
};
int main(void)
{
    int i = 0;
    while (i < 6)
    {
        int count = COUNT(values[i++]);
        if (count != expected[BUSTER_CASE - 1][i - 1])
        {
            return i;
        }
    }
    return i != 6;
}
#elif BUSTER_CHECK == 4
int raw_count(unsigned short x)
{
    return COUNT(x);
}
#else
#error "define BUSTER_CHECK"
#endif
