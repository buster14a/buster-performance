// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// #6538 step 2: deep mutually recursive direct sibling tail calls.
//
// Both functions have external visibility and noinline, so neither can be inlined or specialized. Every
// recursive edge is a plain return of the other function and rotates three parameters, including a
// modified value. A sibling-tail-call lowering must move the arguments in parallel and leave by a direct
// jmp, without growing the stack. With -O2, run the default under a small stack limit:
//
//   (ulimit -s 128; ./sibling_flash_pair)
//
// A small functional run can pass a depth: ./sibling_flash_pair 1000
#include <stdio.h>
#include <stdlib.h>

__attribute__((noinline)) unsigned long long flash_pair_b(unsigned long long n, unsigned long long x,
                                                           unsigned long long y, unsigned long long z);

__attribute__((noinline)) unsigned long long flash_pair_a(unsigned long long n, unsigned long long x,
                                                           unsigned long long y, unsigned long long z)
{
    if (n == 0u)
    {
        return x * 0x9e3779b97f4a7c15ull + y + z;
    }
    return flash_pair_b(n - 1u, y, z + 1u, x);
}

__attribute__((noinline)) unsigned long long flash_pair_b(unsigned long long n, unsigned long long x,
                                                           unsigned long long y, unsigned long long z)
{
    if (n == 0u)
    {
        return x + y * 0xbf58476d1ce4e5b9ull + z;
    }
    return flash_pair_a(n - 1u, z ^ 0x94d049bb133111ebull, x, y);
}

int main(int argc, char** argv)
{
    unsigned long long depth = 5000000ull;
    if (argc > 1)
    {
        depth = strtoull(argv[1], NULL, 10);
    }
    unsigned long long a = flash_pair_a(depth, 3u, 5u, 7u);
    unsigned long long b = flash_pair_b(depth, 3u, 5u, 7u);
    printf("%llu %llu\n", a, b);
    return 0;
}
