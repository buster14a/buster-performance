// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Verify the packing state and signed directed rounding at the same time.
#include <fenv.h>
#if BUSTER_CASE < 1 || BUSTER_CASE > 8
#error Select BUSTER_CASE
#endif

#if BUSTER_CASE & 1
#define PACK_BEGIN _Pragma("pack(push, outer, 1)")
#define PACK_INNER _Pragma("pack(push, inner, 2)")
#define PACK_POP _Pragma("pack(pop, outer)")
PACK_BEGIN
#else
#pragma pack(push, outer, 1)
#endif

#if BUSTER_CASE & 2
_Pragma("STDC FENV_ACCESS ON")
#else
#pragma STDC FENV_ACCESS ON
#endif

struct One { char a; int b; };
_Static_assert(sizeof(struct One) == 5 && _Alignof(struct One) == 1, "outer");

#if BUSTER_CASE & 1
PACK_INNER
#else
#pragma pack(push, inner, 2)
#endif
#pragma STDC FP_CONTRACT OFF
struct Two { char a; int b; };
_Static_assert(sizeof(struct Two) == 6 && _Alignof(struct Two) == 2, "inner");

#if BUSTER_CASE & 4
static inline double add(double x, double y)
{
    _Pragma("STDC FENV_ACCESS ON")
    return x + y;
}
#else
double add(double x, double y)
{
#pragma STDC FENV_ACCESS ON
    return x + y;
}
#endif

#if BUSTER_CASE & 1
PACK_POP
#else
#pragma pack(pop, outer)
#endif
struct Four { char a; int b; };
_Static_assert(sizeof(struct Four) == 8 && _Alignof(struct Four) == 4, "restored");

int main(void)
{
    volatile double a = 1.0, b = 0x1p-53;
    int saved = fegetround();
    int up = fesetround(FE_UPWARD);
    volatile double above = add(a, b);
    int down = fesetround(FE_DOWNWARD);
    volatile double below = add(a, b);
    int reset = saved >= 0 ? fesetround(saved) : -1;
    return up || down || reset || above != 0x1.0000000000001p0 || below != 1.0;
}
