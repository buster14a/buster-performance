// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile this translation unit independently of the caller. Run with a 256 KiB stack.

int nested(int n, int rounds)
{
    int sum = 0;
    for (int i = 0; i < rounds; i += 1)
    {
        if (n > (i & 7))
        {
            {
                char a[n];
                a[0] = (char)(i & 7);
                a[n - 1] = (char)((i & 7) + 2);
                sum += a[0] + a[n - 1];
            }
        }
    }
    return sum;
}

int do_if(int n, int rounds)
{
    int sum = 0;
    do
    {
        if (n > (rounds & 7))
        {
            char a[n];
            a[n - 1] = (char)(rounds & 7);
            sum += a[n - 1];
        }
    } while (--rounds);
    return sum;
}

int forward(int n, int skip)
{
    int sum = 0;
    {
        char a[n];
        a[n - 1] = 9;
        sum += a[n - 1];
        if (skip)
        {
            goto next;
        }
        sum += a[n - 1];
    }
next:;
    char b[n];
    b[0] = 5;
    return sum + b[0];
}

int indirect(int n, int rounds)
{
    int sum = 0;
again:;
    {
        char a[n];
        a[n - 1] = (char)(rounds & 7);
        sum += a[n - 1];
    }
    if (--rounds)
    {
        goto *&&again;
    }
    return sum;
}

int direct(int n, int rounds)
{
    int sum = 0;
again:;
    {
        char a[n];
        a[n - 1] = (char)(rounds & 7);
        sum += a[n - 1];
    }
    if (--rounds)
    {
        goto again;
    }
    return sum;
}

int sibling(int n, int flag)
{
    int sum = 0;
    while (flag > 0)
    {
        sum += flag;
        flag -= 1;
    }
    if (n > (flag + (sum & 7)))
    {
        char a[n];
        a[0] = 7;
        sum += a[0];
    }
    return sum;
}

int whole(int n)
{
    char a[n];
    a[n - 1] = 1;
    return (int)sizeof((a)) + a[n - 1];
}

int element(int n)
{
    char a[n];
    a[n - 1] = 2;
    return (int)sizeof(a[0]) + a[n - 1];
}

int address(int n)
{
    char a[n];
    a[n - 1] = 3;
    return (*( & (a) ))[n - 1];
}

// The first list sees only a forward reference to future. The second runs
// again, and its read of p->b must see 7. Refuse after placing both labels.
int retry(int n)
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
