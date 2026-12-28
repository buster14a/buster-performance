// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// The target precedes a fixed array, and the jump also exits a VLA in the inner block.
// Reading p[3] before or after its next initialization gives 15 in either case.
static int run(int n, int rounds)
{
    _Atomic int v = 7;
    int* p = 0;
    int result = 0;
    int step = 0;
again:;
    int a[4] __attribute__((aligned(32))) = { p ? p[3] + v : v, 0, 0, 15 };
    if (__alignof__(a) != 32 || ((unsigned long)a & 31) != 0)
    {
        return -1;
    }
    p = a;
    {
#ifdef VLA
        unsigned char buf[n];
#else
        unsigned char buf[64];
#endif
        buf[n - 1] = (unsigned char)a[0];
        result = 100 * result + buf[n - 1];
        v += 1;
        if (++step < rounds)
        {
#ifdef INDIRECT
            goto *&&again;
#else
            goto again;
#endif
        }
    }
    return result;
}

int main(void)
{
    return run(1, 1) != 7 || run(33, 2) != 723 || run(64, 3) != 72324;
}
