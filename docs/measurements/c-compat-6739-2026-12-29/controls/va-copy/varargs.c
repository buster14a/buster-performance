// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Self-checking C17 variadic argument matrix for Linux x86-64 System V.
// Select one program with -DBUSTER_CASE=1..12.
//
// Build modes:
//   Standalone:  cc -std=c17 -DBUSTER_CASE=1 varargs.c -o varargs-1
//   Caller TU:   cc -std=c17 -DBUSTER_CASE=1 -DCALLER -c varargs.c -o caller.o
//   Callee TU:   cc -std=c17 -DBUSTER_CASE=1 -DCALLEE -c varargs.c -o callee.o
//                Link caller.o and callee.o to exercise cross-compiler calls.
// With neither macro, both sides are emitted. With -DCALLER, only the caller
// prototypes and main() are emitted. With -DCALLEE, only the variadic callee
// definitions are emitted. CALLER and CALLEE are mutually exclusive.
//
// Each program returns 0 when every argument matches and nonzero otherwise.
// It uses only <stdarg.h> and has no I/O or external dependencies.
//
// Cases:
//   1  mixed int, long, unsigned int and double
//   2  more than six GP arguments (all six GP registers and stack)
//   3  more than eight floating-point arguments (all eight XMM registers and stack)
//   4  mixed int/double across exhausted GP and FP register banks
//   5  small pair structs in GP/SSE registers and on the stack
//   6  three-long structs passed on the stack beside stack scalars
//   7  union passed by value in the INTEGER class and on the stack
//   8  named and variadic long double (x87), including 16-byte stack alignment
//   9  narrow integer and float arguments promoted by default argument promotions
//   10 call through a variadic function pointer
//   11 independent va_copy copies across register and stack boundaries
//   12 combined mixed scalars, pairs, triples, union, long double and promotions

#include <stdarg.h>

#ifndef BUSTER_CASE
#error "Define BUSTER_CASE to a number from 1 through 12."
#endif

#if BUSTER_CASE < 1 || BUSTER_CASE > 12
#error "BUSTER_CASE must be a number from 1 through 12."
#endif

#if defined(CALLER) && defined(CALLEE)
#error "CALLER and CALLEE are mutually exclusive."
#endif

typedef struct IntPair IntPair;
struct IntPair
{
    int first;
    int second;
};

typedef struct DoublePair DoublePair;
struct DoublePair
{
    double first;
    double second;
};

typedef struct Triple Triple;
struct Triple
{
    long first;
    long second;
    long third;
};

typedef union Word Word;
union Word
{
    long integer;
    double real;
};

/* Caller side: prototypes, then main(). Emitted for -DCALLER and unsplit builds. */
#if defined(CALLER) || !defined(CALLEE)

#if BUSTER_CASE == 1
int case01_mixed(int count, ...);

int main(void)
{
    return case01_mixed(6, 7, 1.25, -9000000000L, -4.5, 4000000000U, 0.125);
}
#elif BUSTER_CASE == 2
int case02_many_gp(double marker, ...);

int main(void)
{
    return case02_many_gp(0.5, 0x100000001L, -2L, 0x200000003L, -4L, 0x300000005L,
                          -6L, 0x400000007L, -8L, 0x500000009L, -10L);
}
#elif BUSTER_CASE == 3
int case03_many_fp(int count, ...);

int main(void)
{
    return case03_many_fp(10, 1.0, 2.25, -3.5, 4.75, 5.0, -6.25, 7.5, 8.75, 9.0, -10.5);
}
#elif BUSTER_CASE == 4
int case04_mixed_overflow(int count, ...);

int main(void)
{
    return case04_mixed_overflow(20, 11, 0.5, 22L, 1.5, -33, -2.5, 44U, 3.5, 55L, 4.5,
                                 66, 5.5, 77L, 6.5, 88, 7.5, 99UL, 8.5, -101, -9.5);
}
#elif BUSTER_CASE == 5
int case05_pairs(int count, ...);

int main(void)
{
    const IntPair p0 =
    {
        1,
        2
    };
    const IntPair p1 =
    {
        3,
        4
    };
    const IntPair p2 =
    {
        5,
        6
    };
    const IntPair p3 =
    {
        7,
        8
    };
    const IntPair p4 =
    {
        9,
        10
    };
    const IntPair p5 =
    {
        11,
        12
    };
    const DoublePair d0 =
    {
        1.5,
        -2.5
    };
    const DoublePair d1 =
    {
        3.5,
        -4.5
    };
    const DoublePair d2 =
    {
        5.5,
        -6.5
    };
    const DoublePair d3 =
    {
        7.5,
        -8.5
    };

    return case05_pairs(12, p0, p1, p2, p3, p4, p5, 0.25, d0, d1, d2, d3, 9.5);
}
#elif BUSTER_CASE == 6
int case06_triples(int count, ...);

int main(void)
{
    const Triple t0 =
    {
        0x100000001L,
        -0x200000002L,
        0x300000003L
    };
    const Triple t1 =
    {
        0x400000004L,
        -0x500000005L,
        0x600000006L
    };
    const Triple t2 =
    {
        0x700000007L,
        -0x800000008L,
        0x900000009L
    };

    return case06_triples(13, 1, 2, 3, 4, 5, 6, t0, 2.5, t1, 3.5, 7, t2, 4.5);
}
#elif BUSTER_CASE == 7
int case07_union(int count, ...);

int main(void)
{
    const Word u0 =
    {
        .integer = 0x123456789ABCDEFL
    };
    const Word u1 =
    {
        .real = 2.5
    };
    const Word u2 =
    {
        .real = -3.75
    };
    const Word u3 =
    {
        .integer = -99L
    };
    const Word u4 =
    {
        .real = 4.5
    };
    const Word u5 =
    {
        .integer = 77L
    };

    return case07_union(10, u0, 1.25, u1, u2, 42, u3, u4, 5.25, u5, 6.75);
}
#elif BUSTER_CASE == 8
int case08_x87(int g0, int g1, int g2, int g3, int g4, int g5, long double base, ...);

int main(void)
{
    return case08_x87(1, 2, 3, 4, 5, 6, 10.5L,
                      100, 1.25L, 2.5, -3.75L, 200, 4.5,
                      0.125L, 300U, 0x1.0000000000000002p0L);
}
#elif BUSTER_CASE == 9
int case09_promotions(int count, ...);

int main(void)
{
    const signed char sc = -120;
    const unsigned char uc = 250;
    const short sh = -32000;
    const unsigned short us = 65000;
    const _Bool b_false = 0;
    const _Bool b_true = 1;
    const float f0 = 1.25f;
    const float f1 = -3.5f;
    const float f2 = 0.125f;
    const float f3 = 6.5f;
    const short s2 = 12345;

    return case09_promotions(11, sc, f0, uc, f1, sh, b_true, us, b_false, f2, s2, f3);
}
#elif BUSTER_CASE == 10
typedef int (*Case10Variadic)(int, ...);

int case10_target(int, ...);

int main(void)
{
    Case10Variadic const call = case10_target;

    return call(6, 10, 0.5, 0x100000002L, -1.5, 7U, 2.25);
}
#elif BUSTER_CASE == 11
int case11_va_copy(int count, ...);

int main(void)
{
    return case11_va_copy(12, 1, 0.5, 2, 3L, 4, 5, 1.5, 6, 2.5, 7, 3.5, 4.5);
}
#elif BUSTER_CASE == 12
int case12_combined(int count, ...);

int main(void)
{
    const signed char sc = -7;
    const unsigned short us = 65000;
    const float f0 = 1.5f;
    const IntPair ip0 =
    {
        11,
        -12
    };
    const IntPair ip1 =
    {
        19,
        -20
    };
    const DoublePair dp0 =
    {
        3.25,
        -4.5
    };
    const DoublePair dp1 =
    {
        6.5,
        -7.5
    };
    const DoublePair dp2 =
    {
        9.5,
        -10.5
    };
    const Triple tr0 =
    {
        0x100000001L,
        -0x200000002L,
        0x300000003L
    };
    const Triple tr1 =
    {
        -0x500000005L,
        0x600000006L,
        -0x700000007L
    };
    const Word w0 =
    {
        .real = -2.25
    };
    const Word w1 =
    {
        .integer = 0x400000004L
    };
    const long double ld0 = 5.75L;
    const long double ld1 = 0x1.0000000000000002p0L;
    const long double ld2 = 0.125L;

    return case12_combined(20, sc, ip0, 0.75, tr0, w0, f0, dp0, 17, ld0, ip1, us, dp1, w1, ld1, 8.25,
                           tr1, dp2, 11.25, -23, ld2);
}
#endif

#endif /* caller side */

/* Implementation side: emitted for -DCALLEE and unsplit builds. */
#if !defined(CALLER)

#if BUSTER_CASE == 1
int case01_mixed(int count, ...)
{
    va_list ap;
    int bad = 0;

    va_start(ap, count);
    bad |= (count != 6);
    bad |= (va_arg(ap, int) != 7);
    bad |= (va_arg(ap, double) != 1.25);
    bad |= (va_arg(ap, long) != -9000000000L);
    bad |= (va_arg(ap, double) != -4.5);
    bad |= (va_arg(ap, unsigned int) != 4000000000U);
    bad |= (va_arg(ap, double) != 0.125);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 2
int case02_many_gp(double marker, ...)
{
    va_list ap;
    int bad = 0;

    va_start(ap, marker);
    bad |= (marker != 0.5);
    bad |= (va_arg(ap, long) != 0x100000001L);
    bad |= (va_arg(ap, long) != -2L);
    bad |= (va_arg(ap, long) != 0x200000003L);
    bad |= (va_arg(ap, long) != -4L);
    bad |= (va_arg(ap, long) != 0x300000005L);
    bad |= (va_arg(ap, long) != -6L);
    bad |= (va_arg(ap, long) != 0x400000007L);
    bad |= (va_arg(ap, long) != -8L);
    bad |= (va_arg(ap, long) != 0x500000009L);
    bad |= (va_arg(ap, long) != -10L);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 3
int case03_many_fp(int count, ...)
{
    va_list ap;
    int bad = 0;

    va_start(ap, count);
    bad |= (count != 10);
    bad |= (va_arg(ap, double) != 1.0);
    bad |= (va_arg(ap, double) != 2.25);
    bad |= (va_arg(ap, double) != -3.5);
    bad |= (va_arg(ap, double) != 4.75);
    bad |= (va_arg(ap, double) != 5.0);
    bad |= (va_arg(ap, double) != -6.25);
    bad |= (va_arg(ap, double) != 7.5);
    bad |= (va_arg(ap, double) != 8.75);
    bad |= (va_arg(ap, double) != 9.0);
    bad |= (va_arg(ap, double) != -10.5);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 4
int case04_mixed_overflow(int count, ...)
{
    va_list ap;
    int bad = 0;

    va_start(ap, count);
    bad |= (count != 20);
    bad |= (va_arg(ap, int) != 11);
    bad |= (va_arg(ap, double) != 0.5);
    bad |= (va_arg(ap, long) != 22L);
    bad |= (va_arg(ap, double) != 1.5);
    bad |= (va_arg(ap, int) != -33);
    bad |= (va_arg(ap, double) != -2.5);
    bad |= (va_arg(ap, unsigned int) != 44U);
    bad |= (va_arg(ap, double) != 3.5);
    bad |= (va_arg(ap, long) != 55L);
    bad |= (va_arg(ap, double) != 4.5);
    bad |= (va_arg(ap, int) != 66);
    bad |= (va_arg(ap, double) != 5.5);
    bad |= (va_arg(ap, long) != 77L);
    bad |= (va_arg(ap, double) != 6.5);
    bad |= (va_arg(ap, int) != 88);
    bad |= (va_arg(ap, double) != 7.5);
    bad |= (va_arg(ap, unsigned long) != 99UL);
    bad |= (va_arg(ap, double) != 8.5);
    bad |= (va_arg(ap, int) != -101);
    bad |= (va_arg(ap, double) != -9.5);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 5
int case05_pairs(int count, ...)
{
    va_list ap;
    int bad = 0;
    IntPair pair;
    DoublePair dual;

    va_start(ap, count);
    bad |= (count != 12);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 1 || pair.second != 2);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 3 || pair.second != 4);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 5 || pair.second != 6);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 7 || pair.second != 8);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 9 || pair.second != 10);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 11 || pair.second != 12);
    bad |= (va_arg(ap, double) != 0.25);
    dual = va_arg(ap, DoublePair);
    bad |= (dual.first != 1.5 || dual.second != -2.5);
    dual = va_arg(ap, DoublePair);
    bad |= (dual.first != 3.5 || dual.second != -4.5);
    dual = va_arg(ap, DoublePair);
    bad |= (dual.first != 5.5 || dual.second != -6.5);
    dual = va_arg(ap, DoublePair);
    bad |= (dual.first != 7.5 || dual.second != -8.5);
    bad |= (va_arg(ap, double) != 9.5);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 6
int case06_triples(int count, ...)
{
    va_list ap;
    int bad = 0;
    Triple triple;

    va_start(ap, count);
    bad |= (count != 13);
    bad |= (va_arg(ap, int) != 1);
    bad |= (va_arg(ap, int) != 2);
    bad |= (va_arg(ap, int) != 3);
    bad |= (va_arg(ap, int) != 4);
    bad |= (va_arg(ap, int) != 5);
    bad |= (va_arg(ap, int) != 6);
    triple = va_arg(ap, Triple);
    bad |= (triple.first != 0x100000001L || triple.second != -0x200000002L || triple.third != 0x300000003L);
    bad |= (va_arg(ap, double) != 2.5);
    triple = va_arg(ap, Triple);
    bad |= (triple.first != 0x400000004L || triple.second != -0x500000005L || triple.third != 0x600000006L);
    bad |= (va_arg(ap, double) != 3.5);
    bad |= (va_arg(ap, int) != 7);
    triple = va_arg(ap, Triple);
    bad |= (triple.first != 0x700000007L || triple.second != -0x800000008L || triple.third != 0x900000009L);
    bad |= (va_arg(ap, double) != 4.5);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 7
int case07_union(int count, ...)
{
    va_list ap;
    int bad = 0;
    Word word;

    va_start(ap, count);
    bad |= (count != 10);
    word = va_arg(ap, Word);
    bad |= (word.integer != 0x123456789ABCDEFL);
    bad |= (va_arg(ap, double) != 1.25);
    word = va_arg(ap, Word);
    bad |= (word.real != 2.5);
    word = va_arg(ap, Word);
    bad |= (word.real != -3.75);
    bad |= (va_arg(ap, int) != 42);
    word = va_arg(ap, Word);
    bad |= (word.integer != -99L);
    word = va_arg(ap, Word);
    bad |= (word.real != 4.5);
    bad |= (va_arg(ap, double) != 5.25);
    word = va_arg(ap, Word);
    bad |= (word.integer != 77L);
    bad |= (va_arg(ap, double) != 6.75);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 8
int case08_x87(int g0, int g1, int g2, int g3, int g4, int g5, long double base, ...)
{
    va_list ap;
    int bad = 0;

    va_start(ap, base);
    bad |= (g0 != 1);
    bad |= (g1 != 2);
    bad |= (g2 != 3);
    bad |= (g3 != 4);
    bad |= (g4 != 5);
    bad |= (g5 != 6);
    bad |= (base != 10.5L);
    bad |= (va_arg(ap, int) != 100);
    bad |= (va_arg(ap, long double) != 1.25L);
    bad |= (va_arg(ap, double) != 2.5);
    bad |= (va_arg(ap, long double) != -3.75L);
    bad |= (va_arg(ap, int) != 200);
    bad |= (va_arg(ap, double) != 4.5);
    bad |= (va_arg(ap, long double) != 0.125L);
    bad |= (va_arg(ap, unsigned int) != 300U);
    bad |= (va_arg(ap, long double) != 0x1.0000000000000002p0L);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 9
int case09_promotions(int count, ...)
{
    va_list ap;
    int bad = 0;

    va_start(ap, count);
    bad |= (count != 11);
    bad |= (va_arg(ap, int) != -120);
    bad |= (va_arg(ap, double) != 1.25);
    bad |= (va_arg(ap, int) != 250);
    bad |= (va_arg(ap, double) != -3.5);
    bad |= (va_arg(ap, int) != -32000);
    bad |= (va_arg(ap, int) != 1);
    bad |= (va_arg(ap, int) != 65000);
    bad |= (va_arg(ap, int) != 0);
    bad |= (va_arg(ap, double) != 0.125);
    bad |= (va_arg(ap, int) != 12345);
    bad |= (va_arg(ap, double) != 6.5);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 10
int case10_target(int count, ...)
{
    va_list ap;
    int bad = 0;

    va_start(ap, count);
    bad |= (count != 6);
    bad |= (va_arg(ap, int) != 10);
    bad |= (va_arg(ap, double) != 0.5);
    bad |= (va_arg(ap, long) != 0x100000002L);
    bad |= (va_arg(ap, double) != -1.5);
    bad |= (va_arg(ap, unsigned int) != 7U);
    bad |= (va_arg(ap, double) != 2.25);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 11
int case11_va_copy(int count, ...)
{
    va_list ap;
    va_list copy_one;
    va_list copy_two;
    int bad = 0;

    va_start(ap, count);
    bad |= (count != 12);
    bad |= (va_arg(ap, int) != 1);
    bad |= (va_arg(ap, double) != 0.5);
    va_copy(copy_one, ap);
    bad |= (va_arg(ap, int) != 2);
    bad |= (va_arg(ap, long) != 3L);
    bad |= (va_arg(ap, int) != 4);
    bad |= (va_arg(ap, int) != 5);
    bad |= (va_arg(ap, double) != 1.5);
    bad |= (va_arg(ap, int) != 6);
    bad |= (va_arg(ap, double) != 2.5);
    bad |= (va_arg(ap, int) != 7);
    bad |= (va_arg(ap, double) != 3.5);
    bad |= (va_arg(ap, double) != 4.5);
    bad |= (va_arg(copy_one, int) != 2);
    bad |= (va_arg(copy_one, long) != 3L);
    bad |= (va_arg(copy_one, int) != 4);
    bad |= (va_arg(copy_one, int) != 5);
    bad |= (va_arg(copy_one, double) != 1.5);
    va_copy(copy_two, copy_one);
    bad |= (va_arg(copy_one, int) != 6);
    bad |= (va_arg(copy_one, double) != 2.5);
    bad |= (va_arg(copy_one, int) != 7);
    bad |= (va_arg(copy_one, double) != 3.5);
    bad |= (va_arg(copy_one, double) != 4.5);
    bad |= (va_arg(copy_two, int) != 6);
    bad |= (va_arg(copy_two, double) != 2.5);
    bad |= (va_arg(copy_two, int) != 7);
    bad |= (va_arg(copy_two, double) != 3.5);
    bad |= (va_arg(copy_two, double) != 4.5);
    va_end(copy_two);
    va_end(copy_one);
    va_end(ap);
    return bad != 0;
}
#elif BUSTER_CASE == 12
int case12_combined(int count, ...)
{
    va_list ap;
    int bad = 0;
    IntPair pair;
    DoublePair dual;
    Triple triple;
    Word word;

    va_start(ap, count);
    bad |= (count != 20);
    bad |= (va_arg(ap, int) != -7);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 11 || pair.second != -12);
    bad |= (va_arg(ap, double) != 0.75);
    triple = va_arg(ap, Triple);
    bad |= (triple.first != 0x100000001L || triple.second != -0x200000002L || triple.third != 0x300000003L);
    word = va_arg(ap, Word);
    bad |= (word.real != -2.25);
    bad |= (va_arg(ap, double) != 1.5);
    dual = va_arg(ap, DoublePair);
    bad |= (dual.first != 3.25 || dual.second != -4.5);
    bad |= (va_arg(ap, int) != 17);
    bad |= (va_arg(ap, long double) != 5.75L);
    pair = va_arg(ap, IntPair);
    bad |= (pair.first != 19 || pair.second != -20);
    bad |= (va_arg(ap, int) != 65000);
    dual = va_arg(ap, DoublePair);
    bad |= (dual.first != 6.5 || dual.second != -7.5);
    word = va_arg(ap, Word);
    bad |= (word.integer != 0x400000004L);
    bad |= (va_arg(ap, long double) != 0x1.0000000000000002p0L);
    bad |= (va_arg(ap, double) != 8.25);
    triple = va_arg(ap, Triple);
    bad |= (triple.first != -0x500000005L || triple.second != 0x600000006L || triple.third != -0x700000007L);
    dual = va_arg(ap, DoublePair);
    bad |= (dual.first != 9.5 || dual.second != -10.5);
    bad |= (va_arg(ap, double) != 11.25);
    bad |= (va_arg(ap, int) != -23);
    bad |= (va_arg(ap, long double) != 0.125L);
    va_end(ap);
    return bad != 0;
}
#endif

#endif /* implementation side */
