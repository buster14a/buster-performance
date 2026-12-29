// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// The exit status records the number of evaluations, plus 10 on a wrong size or pointer.
#include <stdarg.h>

#if BUSTER_CASE == 3 || BUSTER_CASE == 4
static int take(int n, ...)
{
    int i = 0;
    int a[2][n];
    va_list ap;
    __builtin_va_start(ap, n);
#if BUSTER_CASE == 3
    void *p = __builtin_va_arg(ap, __typeof__(a[i++]) *);
#else
    void *p = __builtin_va_arg(ap, __typeof__(a[i++]) *);
#endif
    __builtin_va_end(ap);
    return i + (p == 0) * 10;
}
#endif

int test(int n, int (*backing)[3])
{
    int i = 0;
#if BUSTER_CASE <= 4
    int a[2][n];
#if BUSTER_CASE == 1
    void *p = (void *)(_Atomic(__typeof__(a[i++]) *))0;
    return i + (p != 0) * 10;
#elif BUSTER_CASE == 2
    void *p = (void *)(_Atomic(__typeof__(a[i++]) *)){ 0 };
    return i + (p != 0) * 10;
#else
    (void)i;
    return take(n, a);
#endif
#else
#if BUSTER_CASE == 5
    unsigned long bytes = sizeof(*(__typeof__(int[n + i++]) *)backing);
#elif BUSTER_CASE == 6
    unsigned long bytes = sizeof(*(__typeof__(int[n + i++]) *)backing);
#elif BUSTER_CASE == 7
    unsigned long bytes = sizeof(*(int (*)[n + i++])backing);
#elif BUSTER_CASE == 8
    unsigned long bytes = sizeof(*(__typeof__(int[n]) *)backing);
#elif BUSTER_CASE == 9
    unsigned long bytes = sizeof(*(int (*)[n])backing);
#elif BUSTER_CASE == 10
    unsigned long bytes = sizeof(*(__typeof__(int[3 + i++]) *)backing);
#else
#error Select BUSTER_CASE
#endif
    return i + (bytes != 3 * sizeof(int)) * 10;
#endif
}

int main(void)
{
    volatile int n = 3;
    int a[3] = { 0, 0, 0 };
    return test(n, &a);
}
