// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

static int calls;
static int pick(void) { ++calls; return 0; }

static int test(int n)
{
    int a[4][n];
    int i = 0;
    (void)a;
#if BUSTER_CASE == 1
    void *p = (__typeof__(a[i++]) *)0;
    return (p != 0) + i;
#elif BUSTER_CASE == 2
    void *p = (__typeof__(a[i++]) *){0};
    return (p != 0) + i;
#elif BUSTER_CASE == 3
    void *p = (__typeof__(a[i++]) *)0;
    return (p != 0) + i;
#elif BUSTER_CASE == 4
    void *p = (__typeof__(a[pick()]) *)0;
    return (p != 0) + calls;
#elif BUSTER_CASE == 5
    void *p = (__typeof__(pick()) *)0;
    return (p != 0) + calls;
#elif BUSTER_CASE == 6
    void *p = (__typeof__(a[pick()][0]) *)0;
    return (p != 0) + calls;
#elif BUSTER_CASE == 7
    unsigned long bytes = sizeof(__typeof__(a[i++]) *);
    return (bytes != sizeof(void *)) + i;
#elif BUSTER_CASE == 8
    unsigned long bytes = sizeof *(__typeof__(a[i++]) *)a;
    return (bytes != sizeof(int) * (unsigned long)n) * 10 + i;
#elif BUSTER_CASE == 9
    void *p = n ? (__typeof__(a[i++]) *)0 : (__typeof__(a[i++]) *)0;
    return (p != 0) + i;
#elif BUSTER_CASE == 10
    int t = n || (__typeof__(a[i++]) *)0;
    return (!t) + i;
#elif BUSTER_CASE == 11
    __typeof__(a[i++]) *p = a;
    return (p != a) + i;
#elif BUSTER_CASE == 12
    unsigned long bytes = sizeof(__typeof__(a[i++]));
    return (bytes != sizeof(int) * (unsigned long)n) * 10 + i;
#else
#error "define BUSTER_CASE"
#endif
}

int main(void)
{
    volatile int n = 3;
    return test(n);
}
