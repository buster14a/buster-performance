// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Buster #6739 supplemental differential controls: 16 independent ISO C99
// bit-field examples selected by -DBUSTER_CASE=1..16. Each main returns 0 iff
// its check holds. Cases: 1 unsigned, 2 signed, 3 _Bool, 4/5 promotions,
// 6/7 designated init, 8/9 compound assignment, 10 adjacent fields, 11
// zero-width fields, 12/13 unsigned truncation, 14/15 _Bool conversion,
// 16 struct copy.

#if BUSTER_CASE == 1
struct S { unsigned int u : 3; };
int main(void)
{
    struct S s = { 7 };
    return s.u != 7u;
}
#elif BUSTER_CASE == 2
struct S { signed int s : 4; };
int main(void)
{
    struct S x = { -8 };
    int ok = x.s == -8;
    x.s = 7;
    return !(ok && x.s == 7);
}
#elif BUSTER_CASE == 3
struct S { _Bool b : 1; };
int main(void)
{
    struct S x = { 1 };
    int ok = x.b == 1;
    x.b = 0;
    return !(ok && x.b == 0);
}
#elif BUSTER_CASE == 4
struct S { unsigned int u : 3; };
int main(void)
{
    struct S s = { 5 };
    return !((s.u - 6) < 0 && (~s.u) < 0 && (s.u + 2) == 7);
}
#elif BUSTER_CASE == 5
struct S { unsigned int u : 31; };
int main(void)
{
    struct S s = { 1 };
    return !((s.u - 2) < 0 && s.u > -1);
}
#elif BUSTER_CASE == 6
struct S { unsigned int u : 3; signed int s : 4; _Bool b : 1; };
int main(void)
{
    struct S x = { .s = -5, .b = 1, .u = 6 };
    return !(x.u == 6u && x.s == -5 && x.b == 1);
}
#elif BUSTER_CASE == 7
struct S { _Bool b : 1; unsigned int u : 3; signed int s : 4; };
int main(void)
{
    struct S x = { .u = 5 };
    return !(x.u == 5u && x.b == 0 && x.s == 0);
}
#elif BUSTER_CASE == 8
struct S { unsigned int u : 3; };
int main(void)
{
    struct S x = { 2 };
    x.u += 3;
    int ok = x.u == 5u;
    x.u ^= 1u;
    return !(ok && x.u == 4u);
}
#elif BUSTER_CASE == 9
struct S { signed int s : 5; };
int main(void)
{
    struct S x = { -4 };
    x.s *= 3;
    int ok = x.s == -12;
    x.s += 12;
    return !(ok && x.s == 0);
}
#elif BUSTER_CASE == 10
struct S { unsigned int a : 3; signed int b : 5; };
int main(void)
{
    struct S x = { 5, -6 };
    x.a = 2;
    int ok = x.b == -6;
    x.b = 9;
    return !(ok && x.a == 2u && x.b == 9);
}
#elif BUSTER_CASE == 11
struct S { unsigned int a : 3; unsigned int : 0; signed int b : 5; unsigned int : 0; };
int main(void)
{
    struct S x = { 5, -6 };
    x.a = 2;
    return !(x.a == 2u && x.b == -6);
}
#elif BUSTER_CASE == 12
struct S { unsigned int u : 3; };
int main(void)
{
    struct S x = { 0 };
    unsigned int v = 13u;
    x.u = v;
    return x.u != 5u;
}
#elif BUSTER_CASE == 13
struct S { unsigned int u : 3; };
int main(void)
{
    struct S x = { 0 };
    unsigned int v = ~0u;
    x.u = v;
    return x.u != 7u;
}
#elif BUSTER_CASE == 14
struct S { _Bool b : 1; };
int main(void)
{
    struct S x = { 0 };
    unsigned int v = 42u;
    x.b = v;
    int ok = x.b == 1;
    x.b = 0u;
    return !(ok && x.b == 0);
}
#elif BUSTER_CASE == 15
struct S { _Bool b : 1; };
int main(void)
{
    struct S x = { 0 };
    int v = -10;
    x.b = v;
    return x.b != 1;
}
#elif BUSTER_CASE == 16
struct S { unsigned int u : 3; signed int s : 5; unsigned int w : 31; _Bool b : 1; };
int main(void)
{
    struct S a = { 6, -5, 0x40000000u, 1 };
    struct S b;
    b = a;
    return !(b.u == 6u && b.s == -5 && b.w == 0x40000000u && b.b == 1);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
