// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// The object and the cast refer to the same three-element array.
// In case 4 the caller also observes the side effect.
int size(int n, int *count, void *p)
{
    int i = 0;
    (void)i;
    (void)count;
#if BUSTER_CASE == 1
    return (int)sizeof(*(__typeof__(int[n + i++]) *)p);
#elif BUSTER_CASE == 2
    return (int)sizeof(*(int (*)[n + i++])p);
#elif BUSTER_CASE == 3
    return (int)sizeof(*(int (*)[n])p);
#elif BUSTER_CASE == 4
    return (int)sizeof(*(__typeof__(int[n + (*count)++]) *)p);
#elif BUSTER_CASE == 5
    return (int)sizeof(*(__typeof__(int[n]) *)p);
#elif BUSTER_CASE == 6
    return (int)sizeof(*(int (*)[3])p);
#else
#error Select BUSTER_CASE
#endif
}
int main(void)
{
    int a[3] = { 0 };
    int count = 0;
    int bytes = size(3, &count, &a);
    return (bytes != (int)sizeof(a)) + 2 * (count != (BUSTER_CASE == 4));
}
