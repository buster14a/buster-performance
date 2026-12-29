// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* Select one independent ISO C99 case with -DBUSTER_CASE=1..16. */
#if BUSTER_CASE == 1
int main(void)
{
    union U { int i; unsigned u; } x = { .u = 99u };
    return x.u == 99u ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    union U { struct S { int x; int y; } s; long l; } u = { .s.y = 17 };
    return u.s.x == 0 && u.s.y == 17 ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    union U { int n; union V { int a; int b; } v; } u = { .v.b = 31 };
    return u.v.b == 31 ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    union U { struct S { short a; short b; } s; int i; } u = { { 4, 5 } };
    return u.s.a == 4 && u.s.b == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    union U { char c; unsigned short h; long l; } a = { .l = 1234L }, b;
    b = a;
    b.l += 1L;
    return a.l == 1234L && b.l == 1235L ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    union U { int i; struct S { int x; int y; } s; };
    union U *p = &(union U){ .s = { .x = 8, .y = 9 } };
    return p->s.x == 8 && p->s.y == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    union U { unsigned char b; long l; };
    static union U u = { .l = 123456L };
    return u.l == 123456L ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    union U { int i; long l; };
    union U a[3] = { [1] = { .l = 10L }, [2].i = 20 };
    return a[0].i == 0 && a[1].l == 10L && a[2].i == 20 ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    struct A { int x; long y; };
    struct B { int x; long y; char z; };
    union U { struct A a; struct B b; };
    union U u = { .a = { .x = 5, .y = 6L } };
    u.a.x = 7;
    return u.a.x == 7 && u.b.x == 7 && u.b.y == 6L ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    typedef int I;
    struct A { I x; unsigned char tag[3]; };
    struct B { int x; unsigned char tag[3]; int extra; };
    union U { struct A a; struct B b; };
    union U u = { .b = { .x = 11, .tag = { 1, 2, 3 }, .extra = 99 } };
    u.b.x = 12;
    return u.a.x == 12 && u.a.tag[2] == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    struct A { unsigned int lo : 3; unsigned int hi : 5; int tail; };
    struct B { unsigned int lo : 3; unsigned int hi : 5; long other; };
    union U { struct A a; struct B b; };
    union U u = { .a = { .lo = 5u, .hi = 17u, .tail = -2 } };
    u.a.lo = 6u;
    return u.a.lo == 6u && u.b.lo == 6u && u.b.hi == 17u ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    struct P { short x; short y; };
    struct A { struct P p; int n; };
    struct B { struct P p; unsigned long m; };
    union U { struct A a; struct B b; };
    union U u = { .a = { .p = { 7, 8 }, .n = 3 } };
    u.a.p.y = 9;
    return u.a.p.x == 7 && u.b.p.x == 7 && u.b.p.y == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int target = 42;
    struct A { int *p; unsigned short n; };
    struct B { int *p; unsigned short n; int tail; };
    union U { struct A a; struct B b; };
    union U u = { .a = { .p = &target, .n = 6 } };
    u.a.n = 7;
    return u.a.p == &target && u.b.p == &target && u.b.n == 7 && target == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    struct A { long x; unsigned char y; };
    struct B { long x; unsigned char y; int extra; };
    union U { struct A a; struct B b; };
    union U u = { .b = { .x = -5L, .y = 120u, .extra = 4 } };
    u.b.y = 121u;
    return u.a.x == -5L && u.a.y == 121u ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    struct A { int x; int y; };
    struct B { int x; int y; short z; };
    union U { struct A a; struct B b; };
    union U u = { .b = { .x = 3, .y = 4, .z = 5 } };
    u.b = (struct B){ .x = 8, .y = 9, .z = 10 };
    return u.a.x == 8 && u.a.y == 9 && u.b.z == 10 ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    struct A { int x; int y; };
    struct B { int x; int y; long tail; };
    union U { struct A a; struct B b; };
    union U u;
    u = (union U){ .b = { .x = 12, .y = 13, .tail = 14L } };
    u.b.x = 15;
    return u.a.x == 15 && u.a.y == 13 && u.b.y == 13 ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
