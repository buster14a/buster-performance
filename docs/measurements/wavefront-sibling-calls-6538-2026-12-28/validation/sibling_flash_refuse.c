// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// #6538 step 2: tail calls that must stay calls because a sibling jump would discard state still
// needed by the callee or would skip a required return conversion.
//
// 1. flash_escape_*: the caller's address-taken local array is reachable from the callee through an
//    alias. The callee fills a much larger volatile stack buffer before reading through the alias, so
//    a jump that reuses the caller's dead frame overwrites the pointee and changes the result. The
//    global-pointer alias variant catches transformations that only recognize pointers passed directly.
// 2. flash_conv_*: the callee returns int while the wrapper returns long or unsigned long. For x = -1
//    the required sign extension makes the result -1 (or 2^64-1); a bare jump to the int callee leaves
//    zero-extended 0xffffffff (4294967295). Easy positive inputs such as x = 5 are identical either
//    way, so the negative input is essential.
//
// All tested functions are external and noinline. A valid sibling-call implementation must leave the
// calls in these wrappers: objdump should show a call followed by the conversion (movslq for long).
// The volatile trace store keeps clang from folding the conversion wrapper's call away.
#include <stdio.h>

#define FLASH_ESCAPE_WORDS 16u
#define FLASH_CLOBBER_WORDS 256u

__attribute__((noinline)) unsigned long long flash_escape_callee(unsigned long long tag,
                                                                 volatile unsigned long long *p)
{
    volatile unsigned long long junk[FLASH_CLOBBER_WORDS];
    for (unsigned i = 0u; i < FLASH_CLOBBER_WORDS; i += 1u)
    {
        junk[i] = tag + (unsigned long long)i * 0x9e3779b97f4a7c15ull;
    }
    return *p ^ junk[0] ^ junk[FLASH_CLOBBER_WORDS - 1u];
}

__attribute__((noinline)) unsigned long long flash_escape_caller(unsigned long long v, unsigned long long tag)
{
    unsigned long long local[FLASH_ESCAPE_WORDS];
    for (unsigned i = 0u; i < FLASH_ESCAPE_WORDS; i += 1u)
    {
        local[i] = v + (unsigned long long)i * 0x100000001b3ull;
    }
    return flash_escape_callee(tag, &local[FLASH_ESCAPE_WORDS / 2u]);
}

volatile unsigned long long * volatile flash_escape_slot;

__attribute__((noinline)) unsigned long long flash_escape_global_callee(unsigned long long tag)
{
    volatile unsigned long long junk[FLASH_CLOBBER_WORDS];
    for (unsigned i = 0u; i < FLASH_CLOBBER_WORDS; i += 1u)
    {
        junk[i] = tag ^ ((unsigned long long)i * 0xbf58476d1ce4e5b9ull);
    }
    volatile unsigned long long *p = flash_escape_slot;
    return *p ^ junk[0] ^ junk[FLASH_CLOBBER_WORDS - 1u];
}

__attribute__((noinline)) unsigned long long flash_escape_global_caller(unsigned long long v,
                                                                        unsigned long long tag)
{
    unsigned long long local[FLASH_ESCAPE_WORDS];
    for (unsigned i = 0u; i < FLASH_ESCAPE_WORDS; i += 1u)
    {
        local[i] = v ^ ((unsigned long long)i * 0x94d049bb133111ebull);
    }
    flash_escape_slot = &local[FLASH_ESCAPE_WORDS / 2u];
    return flash_escape_global_callee(tag);
}

volatile int flash_conv_trace;

__attribute__((noinline)) int flash_conv_i32(int x)
{
    flash_conv_trace = x;
    return x;
}

__attribute__((noinline)) long flash_conv_i32_to_i64(int x)
{
    return flash_conv_i32(x);
}

__attribute__((noinline)) unsigned long flash_conv_i32_to_u64(int x)
{
    return flash_conv_i32(x);
}

int main(void)
{
    unsigned long long direct = flash_escape_caller(0x123456789abcdef0ull, 0x55aa55aa55aa55aaull);
    unsigned long long global = flash_escape_global_caller(0x0fedcba987654321ull, 0x13579bdf2468ace0ull);
    long signed_neg = flash_conv_i32_to_i64(-1);
    long signed_pos = flash_conv_i32_to_i64(5);
    unsigned long unsigned_neg = flash_conv_i32_to_u64(-1);
    printf("%llu %llu %ld %ld %lu %d\n", direct, global, signed_neg, signed_pos, unsigned_neg,
           flash_conv_trace);
    return 0;
}
