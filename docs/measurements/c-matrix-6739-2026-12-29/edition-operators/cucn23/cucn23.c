// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* ISO C23 Unicode identifier controls for #5915.
   Build one case with -DBUSTER_CASE=1..16; the active main returns 0 on success. */

#if BUSTER_CASE == 1
int main(void)
{
    int café = 40;
    caf\u00e9 += 2;
    return café == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 2
static int \u00fcber(int é)
{
    return \u00e9 + 2;
}
int main(void)
{
    return über(40) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int αβ = 20;
    α\u03b2 += 22;
    return \u03b1\u03b2 == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 4
typedef long 漢字;
int main(void)
{
    \u6f22\u5b57 值 = 0;
    return _Generic(值, 漢字: 0, int: 1, default: 2);
}
#elif BUSTER_CASE == 5
int main(void)
{
    int _7é = 40;
    int _42 = 2;
    _7\u00e9 += _42;
    return _7é == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int x́ = 40;
    x\u0301 += 2;
    return x́ == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 7
#define café 1
#ifdef caf\u00e9
#undef café
#define caf\u00e9 42
#endif
int main(void)
{
    return café == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 8
#define π 20
#if defined(π) && defined(\u03c0) && (π + \u03c0 == 40)
#define GOOD 1
#else
#define GOOD 0
#endif
int main(void)
{
    return GOOD ? 0 : 1;
}
#elif BUSTER_CASE == 9
#define MIX(α, β) ((\u03b1) * 10 + β)
int main(void)
{
    int π = 2;
    return MIX(4, π) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 10
#define CAT(a, b) a##b
int main(void)
{
    int café = 20;
    int naïve = 21;
    CAT(caf, é) += 1;
    CAT(na\u00ef, ve) += 1;
    return (café == 21 && naïve == 22) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int ok = 0;
    int é = 1;
    {
        int \u00e9 = 40;
        ok = é == 40;
    }
    return (ok && é == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 12
struct état { int été; int hiver; };
int main(void)
{
    struct état e = { 0, 0 };
    e.\u00e9t\u00e9 = 20;
    e.hiver = 22;
    return (e.été == 20 && e.hiver == 22) ? 0 : 1;
}
#elif BUSTER_CASE == 13
enum météo { pluie = 20, \u00e9t\u00e9 = 22 };
int main(void)
{
    enum météo m = été;
    int n = m + pluie;
    return (n == 42 && \u00e9t\u00e9 == 22) ? 0 : 1;
}
#elif BUSTER_CASE == 14
struct état { int été; int über; };
int main(void)
{
    struct état s = { .\u00fcber = 20, .été = 22 };
    s.über += 22;
    return (s.été == 22 && s.\u00fcber == 42) ? 0 : 1;
}
#elif BUSTER_CASE == 15
#define été(x) ((x) + 2)
int main(void)
{
    return \u00e9t\u00e9(40) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 16
#ifndef δ
#define δ 42
#endif
typedef int 字;
_Static_assert(sizeof(字) == sizeof(int), "Unicode typedef");
int main(void)
{
    return \u03b4 == 42 ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
