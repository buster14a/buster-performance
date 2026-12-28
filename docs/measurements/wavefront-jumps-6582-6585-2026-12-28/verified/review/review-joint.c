// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Exercise the jump and parameter-list lifetimes across an expansion,
// a skipped expression with local storage and an ordinary-reader fallback.
enum { field = 1 };
typedef struct { int a, b; } Pair;

static inline __attribute__((always_inline)) int add(enum { field = 11 } n)
{
    Pair temp = { n, field };
    return temp.a + temp.b;
}

static int read_pair(enum { field = 7 } n)
{
    static const char* const text = "jump";
    Pair* p = 0;
    int total = 0;
again:;
    Pair value = { p ? p->b : 2, field };
    p = &value;
    total += add(n) + value.a + field + text[1];
    if (--n)
    {
        goto again;
    }
    return total;
}

static int late(enum { field = 5 } n)
{
    int sum = 0;
again:;
    Pair value = { n, field };
    sum += value.a + value.b;
    sum += sizeof(({ static const char* const skip = "jump"; skip[1] + n; }));
    if (--n)
    {
        goto again;
    }
    __asm__("mfence");
    return sum;
}

int main(void)
{
    static const char* const tail = "jump";
    return read_pair(3) != 427 || late(3) != 33 || field != 1 || tail[1] != 'u';
}
