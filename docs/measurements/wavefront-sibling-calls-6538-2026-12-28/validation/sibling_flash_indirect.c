// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// #6538 step 2: genuine indirect sibling-tail-call cycles with a nonconstant target, target-register
// clobbering and parallel argument-move cycles.
//
// flash_ind_a/b/c have six integer/pointer arguments (target, n, a, b, c, d), so all are passed in
// registers: target is in rdi, and each step passes the next target in rdi while rotating the four
// data arguments and calling indirectly through the saved old target. The initial target is a runtime
// table load, never a compile-time constant. With -O2 every recursive edge should be an indirect jmp
// to the saved target after a parallel argument move. The depth-1000000 call must not grow the stack.
//
// flash_stack_a/b/c add three stack arguments (nine integer/pointer arguments total) and rotate all
// seven data arguments through a cycle that crosses both ways between registers and stack slots. Their
// depths are modest because clang -O2 itself leaves this indirect cycle as call/ret (it does not tail
// call with stack arguments); a sibling-call implementation may keep the call or lower it to a safe
// indirect jmp, but the values must match clang.
//
// All six functions have external visibility and noinline, and each has a distinct perturbation so a
// wrong target or a sequential argument move changes the result. Function pointers cross an opaque
// void (*)(void) parameter so the type is expressible in C17; each pointer is converted back to its
// exact function type before the call.
#include <stdio.h>

typedef void (*FlashIndirectTarget)(void);

typedef unsigned long long (*FlashIndirectStep)(FlashIndirectTarget target, unsigned long long n,
                                                unsigned long long a, unsigned long long b,
                                                unsigned long long c, unsigned long long d);

typedef unsigned long long (*FlashStackStep)(FlashIndirectTarget target, unsigned long long n,
                                             unsigned long long a, unsigned long long b,
                                             unsigned long long c, unsigned long long d,
                                             unsigned long long e, unsigned long long f,
                                             unsigned long long g);

#define FLASH_IND_VALUE(a, b, c, d) \
    ((a) * 0x9e3779b97f4a7c15ull + (b) * 0xbf58476d1ce4e5b9ull + (c) * 0x94d049bb133111ebull + \
     (d) * 0xd6e8feb86659fd93ull)

#define FLASH_STACK_VALUE(a, b, c, d, e, f, g)                                                 \
    ((a) * 0x9e3779b97f4a7c15ull + (b) * 0xbf58476d1ce4e5b9ull + (c) * 0x94d049bb133111ebull + \
     (d) * 0xd6e8feb86659fd93ull + (e) * 0xa5a3564e27f8862dull + (f) * 0x27d4eb2f165667c5ull + \
     (g) * 0x165667b19e3779f9ull)

__attribute__((noinline)) unsigned long long flash_ind_a(FlashIndirectTarget target, unsigned long long n,
                                                         unsigned long long a, unsigned long long b,
                                                         unsigned long long c, unsigned long long d);
__attribute__((noinline)) unsigned long long flash_ind_b(FlashIndirectTarget target, unsigned long long n,
                                                         unsigned long long a, unsigned long long b,
                                                         unsigned long long c, unsigned long long d);
__attribute__((noinline)) unsigned long long flash_ind_c(FlashIndirectTarget target, unsigned long long n,
                                                         unsigned long long a, unsigned long long b,
                                                         unsigned long long c, unsigned long long d);

__attribute__((noinline)) unsigned long long flash_stack_a(FlashIndirectTarget target, unsigned long long n,
                                                           unsigned long long a, unsigned long long b,
                                                           unsigned long long c, unsigned long long d,
                                                           unsigned long long e, unsigned long long f,
                                                           unsigned long long g);
__attribute__((noinline)) unsigned long long flash_stack_b(FlashIndirectTarget target, unsigned long long n,
                                                           unsigned long long a, unsigned long long b,
                                                           unsigned long long c, unsigned long long d,
                                                           unsigned long long e, unsigned long long f,
                                                           unsigned long long g);
__attribute__((noinline)) unsigned long long flash_stack_c(FlashIndirectTarget target, unsigned long long n,
                                                           unsigned long long a, unsigned long long b,
                                                           unsigned long long c, unsigned long long d,
                                                           unsigned long long e, unsigned long long f,
                                                           unsigned long long g);

volatile unsigned flash_ind_pick = 1u;
FlashIndirectStep const flash_ind_cycle[3] = { flash_ind_a, flash_ind_b, flash_ind_c };
FlashStackStep const flash_stack_cycle[3] = { flash_stack_a, flash_stack_b, flash_stack_c };

__attribute__((noinline)) unsigned long long flash_ind_a(FlashIndirectTarget target, unsigned long long n,
                                                         unsigned long long a, unsigned long long b,
                                                         unsigned long long c, unsigned long long d)
{
    if (n == 0u)
    {
        return FLASH_IND_VALUE(a, b, c, d) ^ 0x1111111111111111ull;
    }
    FlashIndirectStep const step = (FlashIndirectStep)target;
    return step((FlashIndirectTarget)flash_ind_c, n - 1u, b ^ 0x11u, c, d + 0x101u, a);
}

__attribute__((noinline)) unsigned long long flash_ind_b(FlashIndirectTarget target, unsigned long long n,
                                                         unsigned long long a, unsigned long long b,
                                                         unsigned long long c, unsigned long long d)
{
    if (n == 0u)
    {
        return FLASH_IND_VALUE(a, b, c, d) ^ 0x2222222222222222ull;
    }
    FlashIndirectStep const step = (FlashIndirectStep)target;
    return step((FlashIndirectTarget)flash_ind_a, n - 1u, b ^ 0x22u, c, d + 0x202u, a);
}

__attribute__((noinline)) unsigned long long flash_ind_c(FlashIndirectTarget target, unsigned long long n,
                                                         unsigned long long a, unsigned long long b,
                                                         unsigned long long c, unsigned long long d)
{
    if (n == 0u)
    {
        return FLASH_IND_VALUE(a, b, c, d) ^ 0x3333333333333333ull;
    }
    FlashIndirectStep const step = (FlashIndirectStep)target;
    return step((FlashIndirectTarget)flash_ind_b, n - 1u, b ^ 0x33u, c, d + 0x303u, a);
}

__attribute__((noinline)) unsigned long long flash_stack_a(FlashIndirectTarget target, unsigned long long n,
                                                           unsigned long long a, unsigned long long b,
                                                           unsigned long long c, unsigned long long d,
                                                           unsigned long long e, unsigned long long f,
                                                           unsigned long long g)
{
    if (n == 0u)
    {
        return FLASH_STACK_VALUE(a, b, c, d, e, f, g) ^ 0x4444444444444444ull;
    }
    FlashStackStep const step = (FlashStackStep)target;
    return step((FlashIndirectTarget)flash_stack_c, n - 1u, b ^ 0x44u, c, d, e, f, g + 0x404u, a);
}

__attribute__((noinline)) unsigned long long flash_stack_b(FlashIndirectTarget target, unsigned long long n,
                                                           unsigned long long a, unsigned long long b,
                                                           unsigned long long c, unsigned long long d,
                                                           unsigned long long e, unsigned long long f,
                                                           unsigned long long g)
{
    if (n == 0u)
    {
        return FLASH_STACK_VALUE(a, b, c, d, e, f, g) ^ 0x5555555555555555ull;
    }
    FlashStackStep const step = (FlashStackStep)target;
    return step((FlashIndirectTarget)flash_stack_a, n - 1u, b ^ 0x55u, c, d, e, f, g + 0x505u, a);
}

__attribute__((noinline)) unsigned long long flash_stack_c(FlashIndirectTarget target, unsigned long long n,
                                                           unsigned long long a, unsigned long long b,
                                                           unsigned long long c, unsigned long long d,
                                                           unsigned long long e, unsigned long long f,
                                                           unsigned long long g)
{
    if (n == 0u)
    {
        return FLASH_STACK_VALUE(a, b, c, d, e, f, g) ^ 0x6666666666666666ull;
    }
    FlashStackStep const step = (FlashStackStep)target;
    return step((FlashIndirectTarget)flash_stack_b, n - 1u, b ^ 0x66u, c, d, e, f, g + 0x606u, a);
}

int main(void)
{
    // Keep both initial targets runtime loads rather than compile-time function addresses.
    FlashIndirectStep const start = flash_ind_cycle[flash_ind_pick % 3u];
    FlashStackStep const stack = flash_stack_cycle[flash_ind_pick % 3u];
    unsigned long long d0 = flash_ind_a((FlashIndirectTarget)start, 0u, 11u, 13u, 17u, 19u);
    unsigned long long d1 = flash_ind_a((FlashIndirectTarget)start, 1u, 11u, 13u, 17u, 19u);
    unsigned long long d7 = flash_ind_a((FlashIndirectTarget)start, 7u, 11u, 13u, 17u, 19u);
    unsigned long long deep = flash_ind_a((FlashIndirectTarget)start, 1000000u, 11u, 13u, 17u, 19u);
    unsigned long long s0 = flash_stack_a((FlashIndirectTarget)stack, 0u, 11u, 13u, 17u, 19u, 23u, 29u, 31u);
    unsigned long long s1 = flash_stack_a((FlashIndirectTarget)stack, 1u, 11u, 13u, 17u, 19u, 23u, 29u, 31u);
    unsigned long long s7 = flash_stack_a((FlashIndirectTarget)stack, 7u, 11u, 13u, 17u, 19u, 23u, 29u, 31u);
    unsigned long long s257 = flash_stack_a((FlashIndirectTarget)stack, 257u, 11u, 13u, 17u, 19u, 23u, 29u, 31u);
    printf("%llu %llu %llu %llu %llu %llu %llu %llu\n", d0, d1, d7, deep, s0, s1, s7, s257);
    return 0;
}
