// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Invalid programs. The result of dereferencing void cannot be returned as an int.
int bad(int choose, int *p, int x)
{
#if BUSTER_CASE == 1
    return *(choose ? p : (const void *)false);
#elif BUSTER_CASE == 2
    return *(choose ? p : (const void *)(false));
#elif BUSTER_CASE == 3
    return *(choose ? p : (void *)(x, false));
#elif BUSTER_CASE == 4
    return *(choose ? p : (const void *)0);
#elif BUSTER_CASE == 5
    return *(choose ? p : (volatile void *)false);
#elif BUSTER_CASE == 6
    return *(choose ? p : (void *)(x, 0));
#else
#error "define BUSTER_CASE"
#endif
}
