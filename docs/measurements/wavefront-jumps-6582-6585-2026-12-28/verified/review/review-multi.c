// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// The valid first capture is replayed as later errors are masked.
int first(int n)
{
    typedef struct { int a, b; } Pair;
    int sum = 0;
    Pair* p = 0;
    if (n < 0)
    {
        goto future;
    }
    Pair once = { n, 2 };
    sum += once.a + once.b;
future:;
    Pair twice = { p ? p->b + n : 1, 7 };
    p = &twice;
    sum += twice.a;
    if (--n > 0)
    {
        goto future;
    }
    __asm__("mfence");
    return sum;
}

int second(int n)
{
    goto inside;
    char a[n];
inside:
    return a[0];
}

int third(int n)
{
    int sum = 0;
    sum += missing;
    return sum + n;
}

int last(int n)
{
    goto inside;
    char b[n];
inside:
    return b[0];
}
