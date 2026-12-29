// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C11 aggregate, anonymous-member and flexible-array controls; build with -DBUSTER_CASE=1..16.
#include <stddef.h>

#if defined(BUSTER_CASE) && BUSTER_CASE == 1
struct S { int tag; struct { short x; short y; }; };
_Static_assert(offsetof(struct S, x) == sizeof(int) && offsetof(struct S, y) == offsetof(struct S, x) + sizeof(short), "anon struct layout");
int main(void)
{
    struct S s = { .tag = 7, .x = 3, .y = 9 };
    return s.tag != 7 || s.x != 3 || s.y != 9;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 2
struct S { int kind; union { int i; double d; }; };
_Static_assert(offsetof(struct S, i) == offsetof(struct S, d), "anon union offsets");
_Static_assert(_Alignof(struct S) >= _Alignof(double), "anon union alignment");
int main(void)
{
    struct S s = { .kind = 4, .d = 2.5 };
    return s.kind != 4 || s.d != 2.5 || sizeof s < offsetof(struct S, d) + sizeof(double);
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 3
struct S { struct { int a; union { int b; unsigned u; }; }; };
_Static_assert(offsetof(struct S, b) == offsetof(struct S, u), "nested anonymous offsets");
_Static_assert(_Alignof(struct S) == _Alignof(int), "nested anonymous alignment");
int main(void)
{
    struct S s = { .a = 1, .b = 2 };
    return s.a != 1 || s.b != 2;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 4
struct S { int a; union { int b; long c; }; };
static struct S s;
_Static_assert(offsetof(struct S, b) == offsetof(struct S, c), "static anonymous union");
int main(void)
{
    s.a = 2;
    s.b = 5;
    return s.a != 2 || s.b != 5;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 5
struct F { int n; double d[]; };
struct One { int n; double d[1]; };
_Static_assert(sizeof(struct F) == offsetof(struct F, d), "fam size");
_Static_assert(offsetof(struct F, d) == offsetof(struct One, d), "fam offset");
_Static_assert(_Alignof(struct F) == _Alignof(double), "fam alignment");
int main(void)
{
    return sizeof(struct F) != offsetof(struct F, d) || offsetof(struct F, d) != offsetof(struct One, d) || _Alignof(struct F) != _Alignof(double);
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 6
struct F { char n; long a[]; };
_Static_assert(_Alignof(struct F) == _Alignof(long), "fam align");
_Static_assert(offsetof(struct F, a) % _Alignof(long) == 0, "fam offset alignment");
static struct F f = { .n = 5 };
int main(void)
{
    return f.n != 5 || sizeof f != offsetof(struct F, a);
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 7
struct F { short n; double a[]; };
_Static_assert(sizeof(struct F) == offsetof(struct F, a), "fam static size");
_Static_assert(offsetof(struct F, a) % _Alignof(double) == 0, "fam static offset");
static struct F f;
int main(void)
{
    return f.n != 0 || sizeof f != offsetof(struct F, a) || _Alignof(struct F) < _Alignof(double);
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 8
struct S { int a; struct { int x; int y; } p; int arr[2]; };
static struct S s = { .p = { .y = 4 }, .arr = { [1] = 6 } };
int main(void)
{
    return s.a != 0 || s.p.x != 0 || s.p.y != 4 || s.arr[0] != 0 || s.arr[1] != 6;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 9
struct S { int tag; union { int i; struct { short a; short b; } p; } u; };
static struct S s = { .tag = 3, .u.p = { .b = 9 } };
int main(void)
{
    return s.tag != 3 || s.u.p.a != 0 || s.u.p.b != 9;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 10
struct S { int a[2][2]; struct { int x; int y; } p; };
static struct S s = { .a[1][0] = 5, .p.y = 7 };
int main(void)
{
    return s.a[1][0] != 5 || s.p.y != 7 || s.a[0][1] != 0 || s.p.x != 0;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 11
struct S { int a; int b[3]; struct { int x; int y; } p; };
static struct S s = { 4, { 6 }, { 7 } };
int main(void)
{
    return s.a != 4 || s.b[0] != 6 || s.b[1] != 0 || s.b[2] != 0 || s.p.x != 7 || s.p.y != 0;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 12
union U { struct { int a; int b; } s; long z; };
struct S { int x; struct { long y; int z[2]; } in; };
int main(void)
{
    union U u = { .s = { .a = 5 } };
    struct S v = { 0 };
    return u.s.a != 5 || u.s.b != 0 || v.x != 0 || v.in.y != 0 || v.in.z[0] != 0 || v.in.z[1] != 0;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 13
struct A { int tag; int a; };
struct B { int tag; long b; };
union U { struct A a; struct B b; };
_Static_assert(offsetof(struct A, tag) == offsetof(struct B, tag), "cis tag offset");
static union U u = { .a = { .tag = 7, .a = 2 } };
int main(void)
{
    return u.b.tag != 7 || u.a.tag != 7 || u.a.a != 2;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 14
struct A { short tag; char name[4]; int a; };
struct B { short tag; char name[4]; long b; };
union U { struct A a; struct B b; };
_Static_assert(offsetof(struct A, name) == offsetof(struct B, name), "cis array offset");
static union U u = { .b = { .tag = 3, .name = { 1, 2, 3, 4 }, .b = 9 } };
int main(void)
{
    return u.a.tag != 3 || u.a.name[0] != 1 || u.a.name[3] != 4 || u.b.b != 9;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 15
struct S { int n; struct { short s; long l; }; };
int main(void)
{
    struct S x = { .n = 1, .s = 2, .l = 3 };
    return !_Generic(x.s, short: 1, default: 0) || !_Generic(x.l, long: 1, default: 0) || x.n != 1 || x.s != 2 || x.l != 3;
}
#elif defined(BUSTER_CASE) && BUSTER_CASE == 16
struct S { int n; struct { int x; int y; }; };
static struct S s = { .n = 4, .x = 5, .y = 6 };
_Static_assert(offsetof(struct S, x) == sizeof(int), "pointer anon layout");
int main(void)
{
    struct S *p = &s;
    return p->n != 4 || p->x != 5 || p->y != 6;
}
#else
#error "BUSTER_CASE must be from 1 to 16"
#endif
