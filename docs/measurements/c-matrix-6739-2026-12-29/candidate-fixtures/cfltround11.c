// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// ISO C11 dynamic FLT_ROUNDS checks: build one case with -DBUSTER_CASE=1..16.

#include <float.h>
#include <fenv.h>

#pragma STDC FENV_ACCESS ON

#if BUSTER_CASE == 1
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && fesetround(FE_TONEAREST) == 0
        && fegetround() == FE_TONEAREST && FLT_ROUNDS == 1;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && fesetround(FE_DOWNWARD) == 0
        && fegetround() == FE_DOWNWARD && FLT_ROUNDS == 3;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && fesetround(FE_UPWARD) == 0
        && fegetround() == FE_UPWARD && FLT_ROUNDS == 2;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && fesetround(FE_TOWARDZERO) == 0
        && fegetround() == FE_TOWARDZERO && FLT_ROUNDS == 0;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0
        && fesetround(FE_TONEAREST) == 0 && fegetround() == FE_TONEAREST && FLT_ROUNDS == 1
        && fesetround(FE_DOWNWARD) == 0 && fegetround() == FE_DOWNWARD && FLT_ROUNDS == 3;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0
        && fesetround(FE_DOWNWARD) == 0 && fegetround() == FE_DOWNWARD && FLT_ROUNDS == 3
        && fesetround(FE_UPWARD) == 0 && fegetround() == FE_UPWARD && FLT_ROUNDS == 2;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0
        && fesetround(FE_UPWARD) == 0 && fegetround() == FE_UPWARD && FLT_ROUNDS == 2
        && fesetround(FE_TOWARDZERO) == 0 && fegetround() == FE_TOWARDZERO && FLT_ROUNDS == 0;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0
        && fesetround(FE_TOWARDZERO) == 0 && fegetround() == FE_TOWARDZERO && FLT_ROUNDS == 0
        && fesetround(FE_TONEAREST) == 0 && fegetround() == FE_TONEAREST && FLT_ROUNDS == 1;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    return (ok && restored) ? 0 : 1;
}
#elif BUSTER_CASE == 9
static int check_round(int mode, int rounds)
{
    return fesetround(mode) == 0 && fegetround() == mode && FLT_ROUNDS == rounds;
}
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && check_round(FE_TONEAREST, 1) && check_round(FE_DOWNWARD, 3);
    return (saved >= 0 && fesetround(saved) == 0 && fegetround() == saved && ok) ? 0 : 1;
}
#elif BUSTER_CASE == 10
static int check_round(int mode, int rounds)
{
    return fesetround(mode) == 0 && fegetround() == mode && FLT_ROUNDS == rounds;
}
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && check_round(FE_DOWNWARD, 3) && check_round(FE_UPWARD, 2);
    return (saved >= 0 && fesetround(saved) == 0 && fegetround() == saved && ok) ? 0 : 1;
}
#elif BUSTER_CASE == 11
static int check_round(int mode, int rounds)
{
    return fesetround(mode) == 0 && fegetround() == mode && FLT_ROUNDS == rounds;
}
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && check_round(FE_UPWARD, 2) && check_round(FE_TOWARDZERO, 0);
    return (saved >= 0 && fesetround(saved) == 0 && fegetround() == saved && ok) ? 0 : 1;
}
#elif BUSTER_CASE == 12
static int check_round(int mode, int rounds)
{
    return fesetround(mode) == 0 && fegetround() == mode && FLT_ROUNDS == rounds;
}
int main(void)
{
    int saved = fegetround();
    int ok = saved >= 0 && check_round(FE_TOWARDZERO, 0) && check_round(FE_TONEAREST, 1);
    return (saved >= 0 && fesetround(saved) == 0 && fegetround() == saved && ok) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int saved = fegetround();
    int expect = saved == FE_TONEAREST ? 1 : (saved == FE_DOWNWARD ? 3 : (saved == FE_UPWARD ? 2 : (saved == FE_TOWARDZERO ? 0 : 9)));
    int ok = saved >= 0 && fesetround(FE_TONEAREST) == 0
        && fegetround() == FE_TONEAREST && FLT_ROUNDS == 1;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    int fresh = restored && _Generic(FLT_ROUNDS, int: 1, default: 0) && FLT_ROUNDS == expect;
    return (ok && fresh) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int saved = fegetround();
    int expect = saved == FE_TONEAREST ? 1 : (saved == FE_DOWNWARD ? 3 : (saved == FE_UPWARD ? 2 : (saved == FE_TOWARDZERO ? 0 : 9)));
    int ok = saved >= 0 && fesetround(FE_DOWNWARD) == 0
        && fegetround() == FE_DOWNWARD && FLT_ROUNDS == 3;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    int fresh = restored && _Generic(FLT_ROUNDS, int: 1, default: 0) && FLT_ROUNDS == expect;
    return (ok && fresh) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int saved = fegetround();
    int expect = saved == FE_TONEAREST ? 1 : (saved == FE_DOWNWARD ? 3 : (saved == FE_UPWARD ? 2 : (saved == FE_TOWARDZERO ? 0 : 9)));
    int ok = saved >= 0 && fesetround(FE_UPWARD) == 0
        && fegetround() == FE_UPWARD && FLT_ROUNDS == 2;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    int fresh = restored && _Generic(FLT_ROUNDS, int: 1, default: 0) && FLT_ROUNDS == expect;
    return (ok && fresh) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int saved = fegetround();
    int expect = saved == FE_TONEAREST ? 1 : (saved == FE_DOWNWARD ? 3 : (saved == FE_UPWARD ? 2 : (saved == FE_TOWARDZERO ? 0 : 9)));
    int ok = saved >= 0 && fesetround(FE_TOWARDZERO) == 0
        && fegetround() == FE_TOWARDZERO && FLT_ROUNDS == 0;
    int restored = saved >= 0 && fesetround(saved) == 0 && fegetround() == saved;
    int fresh = restored && _Generic(FLT_ROUNDS, int: 1, default: 0) && FLT_ROUNDS == expect;
    return (ok && fresh) ? 0 : 1;
}
#else
#error "BUSTER_CASE must select a case from 1 to 16"
#endif
