// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <stdint.h>

// The local hosted runtime reports the properties of the compiled object.
extern int printf(const char *, ...);
int main(void)
{
    printf("%u\t%u\t%lld\t%lld\t%lld\t%lld\t%llu\t%llu\n",
           (unsigned)sizeof(int_fast16_t), (unsigned)sizeof(int_fast32_t),
           (long long)INT_FAST16_MIN, (long long)INT_FAST32_MIN,
           (long long)INT_FAST16_MAX, (long long)INT_FAST32_MAX,
           (unsigned long long)UINT_FAST16_MAX, (unsigned long long)UINT_FAST32_MAX);
    return 0;
}
