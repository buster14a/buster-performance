// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
int f(int n)
{
    typedef struct { int a, b; } Pair;
    int sum = 0;
    if (n < 0)
    {
        goto future;
    }
    Pair once = { n, 2 };
    sum += once.a + once.b;
future:;
    Pair twice = { n, 7 };
    sum += twice.a;
    if (--n > 0)
    {
        goto future;
    }
    __asm__("mfence");
    sum += left_error;
    sum += right_error;
    return sum;
}
