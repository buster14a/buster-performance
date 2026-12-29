// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// External pragma behavior cases for GCC and Clang, C17/GNU17, x86-64 Linux.
// Compile one case at a time with -DBUSTER_CASE=1 ... -DBUSTER_CASE=12.
//
// Every case is self-contained and checks only observable offsets, sizes,
// alignments, macro expansion results, or linked symbol addresses/values.
// STDC FP_CONTRACT is not used: GCC ignores it, and contraction is not
// observable here without target- or flag-dependent assumptions.
// No GCC/Clang runtime divergence is expected in these cases.

#ifndef BUSTER_CASE
#error "compile with -DBUSTER_CASE=1..12"
#endif

#include <stddef.h>

#if BUSTER_CASE == 1

// Case 1: basic pack(push, 1) and pop. GCC and Clang both cap member and
// aggregate alignment to 1, then restore the x86-64 Linux default.
#pragma pack(push, 1)
struct P1Packed { char c; int i; short s; };
#pragma pack(pop)
struct P1Natural { char c; int i; short s; };

int main(void)
{
    int bad = 0;
    bad |= offsetof(struct P1Packed, c) != 0;
    bad |= offsetof(struct P1Packed, i) != 1;
    bad |= offsetof(struct P1Packed, s) != 5;
    bad |= sizeof(struct P1Packed) != 7;
    bad |= _Alignof(struct P1Packed) != 1;
    bad |= offsetof(struct P1Natural, c) != 0;
    bad |= offsetof(struct P1Natural, i) != 4;
    bad |= offsetof(struct P1Natural, s) != 8;
    bad |= sizeof(struct P1Natural) != 12;
    bad |= _Alignof(struct P1Natural) != 4;
    return bad != 0;
}

#elif BUSTER_CASE == 2

// Case 2: nested unlabelled pack pushes and pops. Each pop restores the
// alignment saved by its matching push; GCC and Clang agree.
#pragma pack(push, 2)
struct P2Two { char c; int i; short s; };
#pragma pack(push, 4)
struct P2Four { char c; double d; int i; };
#pragma pack(push, 1)
struct P2One { char c; short s; int i; };
#pragma pack(pop)
struct P2FourAgain { char c; double d; int i; };
#pragma pack(pop)
struct P2TwoAgain { char c; int i; short s; };
#pragma pack(pop)
struct P2Default { char c; double d; };

int main(void)
{
    int bad = 0;
    bad |= offsetof(struct P2Two, c) != 0;
    bad |= offsetof(struct P2Two, i) != 2;
    bad |= offsetof(struct P2Two, s) != 6;
    bad |= sizeof(struct P2Two) != 8;
    bad |= _Alignof(struct P2Two) != 2;
    bad |= offsetof(struct P2Four, c) != 0;
    bad |= offsetof(struct P2Four, d) != 4;
    bad |= offsetof(struct P2Four, i) != 12;
    bad |= sizeof(struct P2Four) != 16;
    bad |= _Alignof(struct P2Four) != 4;
    bad |= offsetof(struct P2One, c) != 0;
    bad |= offsetof(struct P2One, s) != 1;
    bad |= offsetof(struct P2One, i) != 3;
    bad |= sizeof(struct P2One) != 7;
    bad |= _Alignof(struct P2One) != 1;
    bad |= offsetof(struct P2FourAgain, d) != 4;
    bad |= offsetof(struct P2FourAgain, i) != 12;
    bad |= sizeof(struct P2FourAgain) != 16;
    bad |= _Alignof(struct P2FourAgain) != 4;
    bad |= offsetof(struct P2TwoAgain, i) != 2;
    bad |= offsetof(struct P2TwoAgain, s) != 6;
    bad |= sizeof(struct P2TwoAgain) != 8;
    bad |= _Alignof(struct P2TwoAgain) != 2;
    bad |= offsetof(struct P2Default, c) != 0;
    bad |= offsetof(struct P2Default, d) != 8;
    bad |= sizeof(struct P2Default) != 16;
    bad |= _Alignof(struct P2Default) != 8;
    return bad != 0;
}

#elif BUSTER_CASE == 3

// Case 3: labelled pack pushes. GCC and Clang both search for the named push
// on pop; pop(outer) discards the later skipped push and restores the startup
// default, so the final double returns to offset 8.
#pragma pack(push, outer, 2)
struct P3Outer { char c; int i; };
#pragma pack(push, inner, 4)
struct P3Inner { char c; double d; };
#pragma pack(pop, inner)
struct P3AfterInner { char c; int i; };
#pragma pack(push, skipped, 1)
struct P3Skipped { char c; int i; };
#pragma pack(pop, outer)
struct P3AfterOuter { char c; double d; };

int main(void)
{
    int bad = 0;
    bad |= offsetof(struct P3Outer, c) != 0;
    bad |= offsetof(struct P3Outer, i) != 2;
    bad |= sizeof(struct P3Outer) != 6;
    bad |= _Alignof(struct P3Outer) != 2;
    bad |= offsetof(struct P3Inner, c) != 0;
    bad |= offsetof(struct P3Inner, d) != 4;
    bad |= sizeof(struct P3Inner) != 12;
    bad |= _Alignof(struct P3Inner) != 4;
    bad |= offsetof(struct P3AfterInner, i) != 2;
    bad |= sizeof(struct P3AfterInner) != 6;
    bad |= _Alignof(struct P3AfterInner) != 2;
    bad |= offsetof(struct P3Skipped, i) != 1;
    bad |= sizeof(struct P3Skipped) != 5;
    bad |= _Alignof(struct P3Skipped) != 1;
    bad |= offsetof(struct P3AfterOuter, c) != 0;
    bad |= offsetof(struct P3AfterOuter, d) != 8;
    bad |= sizeof(struct P3AfterOuter) != 16;
    bad |= _Alignof(struct P3AfterOuter) != 8;
    return bad != 0;
}

#elif BUSTER_CASE == 4

// Case 4: pack() resets to the translation-start default without touching the
// push stack. The following pop restores the value 2 saved by push. GCC and
// Clang agree when no -fpack-struct option changes the startup default.
#pragma pack(2)
struct P4Two { char c; int i; };
#pragma pack(push)
#pragma pack(1)
struct P4One { char c; int i; };
#pragma pack()
struct P4Default { char c; int i; };
#pragma pack(pop)
struct P4TwoAgain { char c; int i; };

int main(void)
{
    int bad = 0;
    bad |= offsetof(struct P4Two, c) != 0;
    bad |= offsetof(struct P4Two, i) != 2;
    bad |= sizeof(struct P4Two) != 6;
    bad |= _Alignof(struct P4Two) != 2;
    bad |= offsetof(struct P4One, i) != 1;
    bad |= sizeof(struct P4One) != 5;
    bad |= _Alignof(struct P4One) != 1;
    bad |= offsetof(struct P4Default, i) != 4;
    bad |= sizeof(struct P4Default) != 8;
    bad |= _Alignof(struct P4Default) != 4;
    bad |= offsetof(struct P4TwoAgain, i) != 2;
    bad |= sizeof(struct P4TwoAgain) != 6;
    bad |= _Alignof(struct P4TwoAgain) != 2;
    return bad != 0;
}

#elif BUSTER_CASE == 5

// Case 5: pack push/pop inside a compound statement. GCC and Clang apply the
// pragma lexically to the local struct definitions and restore the file default
// before the declarations that follow the function.
static int p5_local(void)
{
#pragma pack(push, 1)
    struct P5LocalPacked { char c; int i; };
#pragma pack(pop)
    struct P5LocalDefault { char c; int i; };
    int bad = 0;
    bad |= offsetof(struct P5LocalPacked, i) != 1;
    bad |= sizeof(struct P5LocalPacked) != 5;
    bad |= _Alignof(struct P5LocalPacked) != 1;
    bad |= offsetof(struct P5LocalDefault, i) != 4;
    bad |= sizeof(struct P5LocalDefault) != 8;
    bad |= _Alignof(struct P5LocalDefault) != 4;
    return bad != 0;
}

struct P5AfterBody { char c; int i; };

int main(void)
{
    int bad = p5_local();
    bad |= offsetof(struct P5AfterBody, i) != 4;
    bad |= sizeof(struct P5AfterBody) != 8;
    bad |= _Alignof(struct P5AfterBody) != 4;
    return bad != 0;
}

#elif BUSTER_CASE == 6

// Case 6: push_macro/pop_macro restores a replaced definition. If pop is
// ignored, the after value remains 29 and main returns nonzero. GCC and Clang
// both restore the exact saved replacement list.
#define PM6_VALUE 11
enum { pm6_before = PM6_VALUE };
#pragma push_macro("PM6_VALUE")
#undef PM6_VALUE
#define PM6_VALUE 29
enum { pm6_during = PM6_VALUE };
#pragma pop_macro("PM6_VALUE")
#ifdef PM6_VALUE
enum { pm6_after = PM6_VALUE };
#else
enum { pm6_after = -1 };
#endif

int main(void)
{
    int bad = 0;
    bad |= pm6_before != 11;
    bad |= pm6_during != 29;
    bad |= pm6_after != 11;
    return bad != 0;
}

#elif BUSTER_CASE == 7

// Case 7: nested push_macro/pop_macro for one name is LIFO, separately from
// every other macro name. GCC and Clang both maintain one stack per macro.
#define PM7_VALUE 10
enum { pm7_before = PM7_VALUE };
#pragma push_macro("PM7_VALUE")
#undef PM7_VALUE
#define PM7_VALUE 20
enum { pm7_once = PM7_VALUE };
#pragma push_macro("PM7_VALUE")
#undef PM7_VALUE
#define PM7_VALUE 30
enum { pm7_twice = PM7_VALUE };
#pragma pop_macro("PM7_VALUE")
#ifdef PM7_VALUE
enum { pm7_after_once = PM7_VALUE };
#else
enum { pm7_after_once = -1 };
#endif
#pragma pop_macro("PM7_VALUE")
#ifdef PM7_VALUE
enum { pm7_after_twice = PM7_VALUE };
#else
enum { pm7_after_twice = -1 };
#endif

int main(void)
{
    int bad = 0;
    bad |= pm7_before != 10;
    bad |= pm7_once != 20;
    bad |= pm7_twice != 30;
    bad |= pm7_after_once != 20;
    bad |= pm7_after_twice != 10;
    return bad != 0;
}

#elif BUSTER_CASE == 8

// Case 8: push_macro on an undefined name records that it is undefined; pop
// restores undefined even after a definition was added in between. GCC and
// Clang both save and restore the undefined state.
#pragma push_macro("PM8_UNDEFINED")
#ifdef PM8_UNDEFINED
enum { pm8_after_push = 1 };
#else
enum { pm8_after_push = 0 };
#endif
#define PM8_UNDEFINED 73
enum { pm8_defined = PM8_UNDEFINED };
#pragma pop_macro("PM8_UNDEFINED")
#ifdef PM8_UNDEFINED
enum { pm8_after_pop = 1 };
#else
enum { pm8_after_pop = 0 };
#endif

int main(void)
{
    int bad = 0;
    bad |= pm8_after_push != 0;
    bad |= pm8_defined != 73;
    bad |= pm8_after_pop != 0;
    return bad != 0;
}

#elif BUSTER_CASE == 9

// Case 9: _Pragma produced through macro replacement, with both the _Pragma
// token pasted together and its operand stringized after argument expansion.
// C17 6.10.9 makes this equivalent to the matching #pragma lines in GCC/Clang.
#define PM9_CAT_(a, b) a##b
#define PM9_CAT(a, b) PM9_CAT_(a, b)
#define PM9_STR_(x) #x
#define PM9_STR(x) PM9_STR_(x)
#define PM9_PRAGMA(text) PM9_CAT(_Pra, gma)(text)
#define PM9_PACK_PUSH(n) PM9_PRAGMA(PM9_STR(pack(push, n)))
#define PM9_PACK_POP() PM9_PRAGMA("pack(pop)")

#define PM9_ALIGN 1
PM9_PACK_PUSH(PM9_ALIGN)
struct P9One { char c; int i; };
PM9_PACK_PUSH(2)
struct P9Two { char c; int i; };
PM9_PACK_POP()
struct P9OneAgain { char c; int i; };
PM9_PACK_POP()
struct P9Default { char c; int i; };

int main(void)
{
    int bad = 0;
    bad |= offsetof(struct P9One, i) != 1;
    bad |= sizeof(struct P9One) != 5;
    bad |= _Alignof(struct P9One) != 1;
    bad |= offsetof(struct P9Two, i) != 2;
    bad |= sizeof(struct P9Two) != 6;
    bad |= _Alignof(struct P9Two) != 2;
    bad |= offsetof(struct P9OneAgain, i) != 1;
    bad |= sizeof(struct P9OneAgain) != 5;
    bad |= _Alignof(struct P9OneAgain) != 1;
    bad |= offsetof(struct P9Default, i) != 4;
    bad |= sizeof(struct P9Default) != 8;
    bad |= _Alignof(struct P9Default) != 4;
    return bad != 0;
}

#elif BUSTER_CASE == 10

// Case 10: _Pragma generated by a function-like macro for push_macro/pop_macro.
// The inner quotes are escaped by stringizing, then destringized by _Pragma.
// GCC and Clang both apply the macro-state pragma at this point.
#define PM10_DO_PRAGMA(x) _Pragma(#x)
#define PM10_VALUE 17
enum { pm10_before = PM10_VALUE };
PM10_DO_PRAGMA(push_macro("PM10_VALUE"))
#undef PM10_VALUE
#define PM10_VALUE 41
enum { pm10_during = PM10_VALUE };
PM10_DO_PRAGMA(pop_macro("PM10_VALUE"))
#ifdef PM10_VALUE
enum { pm10_after = PM10_VALUE };
#else
enum { pm10_after = -1 };
#endif

int main(void)
{
    int bad = 0;
    bad |= pm10_before != 17;
    bad |= pm10_during != 41;
    bad |= pm10_after != 17;
    return bad != 0;
}

#elif BUSTER_CASE == 11

// Case 11: #pragma weak alias = target creates an ELF weak alias for a
// function when the target is defined in this translation unit. GCC and Clang
// both make calls and the function address equal to the target's.
int pm11_target(int x)
{
    return x * 3 + 1;
}

extern int pm11_alias(int x);
#pragma weak pm11_alias = pm11_target

int main(void)
{
    int bad = 0;
    int (*alias_fn)(int) = pm11_alias;
    int (*target_fn)(int) = pm11_target;
    bad |= pm11_alias(4) != 13;
    bad |= alias_fn != target_fn;
    return bad != 0;
}

#elif BUSTER_CASE == 12

// Case 12: the same #pragma weak alias = target form for an object symbol.
// GCC and Clang both bind pm12_alias and pm12_target to one address and value.
int pm12_target = 37;
extern int pm12_alias;
#pragma weak pm12_alias = pm12_target

int main(void)
{
    int bad = 0;
    int* alias_addr = &pm12_alias;
    int* target_addr = &pm12_target;
    bad |= pm12_alias != 37;
    bad |= alias_addr != target_addr;
    return bad != 0;
}

#else
#error "BUSTER_CASE must be 1..12"
#endif
