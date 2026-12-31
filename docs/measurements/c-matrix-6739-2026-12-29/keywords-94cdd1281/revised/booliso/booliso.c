// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// C23 and GNU23. Cases 10 to 13 use GNU void-pointer arithmetic.
int main(void)
{
    int data[4] = {13, 14, 15, 16};
    int *p = data;
    volatile int choose = 1;
    volatile int x = 0;
#if BUSTER_CASE == 1
    return !_Generic(choose ? p : (void *)false, int *: 1, default: 0);
#elif BUSTER_CASE == 2
    return !_Generic(choose ? p : (const void *)false, const void *: 1, default: 0);
#elif BUSTER_CASE == 3
    return !_Generic(choose ? p : (const void *)(false), const void *: 1, default: 0);
#elif BUSTER_CASE == 4
    return !_Generic(choose ? p : (void *)(x, false), void *: 1, default: 0);
#elif BUSTER_CASE == 5
    return !_Generic(choose ? p : (const void *)0, const void *: 1, default: 0);
#elif BUSTER_CASE == 6
    return !_Generic(choose ? p : (void *)(false), int *: 1, default: 0);
#elif BUSTER_CASE == 7
    return !_Generic(+false, int: 1, default: 0) || +false;
#elif BUSTER_CASE == 8
    return !_Generic(+true, int: 1, default: 0) || +true != 1;
#elif BUSTER_CASE == 9
    return *(choose ? p : (void *)false) != 13;
#elif BUSTER_CASE == 10
    return (const char *)((choose ? p : (const void *)false) + 1) - (const char *)p != 1;
#elif BUSTER_CASE == 11
    return (const char *)((choose ? p : (const void *)(false)) + 1) - (const char *)p != 1;
#elif BUSTER_CASE == 12
    return (const char *)((choose ? p : (void *)(x, false)) + 1) - (const char *)p != 1;
#elif BUSTER_CASE == 13
    return (const char *)((choose ? p : (const void *)0) + 1) - (const char *)p != 1;
#else
#error "define BUSTER_CASE"
#endif
}
