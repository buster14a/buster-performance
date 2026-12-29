// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental C11 differential controls for #6739: unions, common initial sequences, bit-fields,
// aggregate copies, alignment, nested designators, selected member access and sizeof.
#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#elif BUSTER_CASE == 1
union U { int i; long l; };
int main(void)
{
    union U u;
    u.l = 123L;
    return u.l != 123L;
}
#elif BUSTER_CASE == 2
union U { struct A { int tag; int value; } a; struct B { int tag; long extra; } b; };
int main(void)
{
    union U u;
    u.a.tag = 7;
    u.a.value = 9;
    return u.b.tag != 7;
}
#elif BUSTER_CASE == 3
struct S { int tag; union { struct { int lo; int hi; }; long wide; }; };
int main(void)
{
    struct S s;
    s.tag = 5;
    s.lo = 3;
    s.hi = 4;
    return s.tag != 5 || s.lo != 3 || s.hi != 4;
}
#elif BUSTER_CASE == 4
struct Bits { unsigned int a : 3; unsigned int b : 5; };
int main(void)
{
    struct Bits x = { .a = 6, .b = 17 };
    x.a += 3;
    x.b = 31;
    return x.a != 1 || x.b != 31;
}
#elif BUSTER_CASE == 5
struct Bits { unsigned int a : 1; unsigned int b : 7; };
int main(void)
{
    struct Bits x = { .a = 1, .b = 100 };
    struct Bits y = x;
    y.b += 27;
    return x.a != 1 || x.b != 100 || y.a != 1 || y.b != 127;
}
#elif BUSTER_CASE == 6
union U { struct { int a; int b; } s; long l; };
int main(void)
{
    union U x = { .s = { 4, 9 } };
    union U y;
    y = x;
    return y.s.a != 4 || y.s.b != 9;
}
#elif BUSTER_CASE == 7
struct S { int head; union { unsigned int u; unsigned char c; } val; };
int main(void)
{
    struct S a = { .head = 6, .val.u = 50000u };
    struct S b;
    b = a;
    return b.head != 6 || b.val.u != 50000u;
}
#elif BUSTER_CASE == 8
union U { char c; long l; };
int main(void)
{
    union U u = { .l = 8L };
    return _Alignof(union U) != _Alignof(long) || u.l != 8L;
}
#elif BUSTER_CASE == 9
union U { int a[3]; char c[10]; long l; };
_Static_assert(sizeof(union U) >= sizeof(long), "union size");
int main(void)
{
    union U u;
    return sizeof u != sizeof(union U) || sizeof u.a != 3 * sizeof(int) || sizeof u < sizeof u.a;
}
#elif BUSTER_CASE == 10
struct S { int tag; union { struct { int x; int y; } p; long l; } u; };
int main(void)
{
    struct S s = { .u.p = { .y = 7, .x = 3 }, .tag = 5 };
    return s.tag != 5 || s.u.p.x != 3 || s.u.p.y != 7;
}
#elif BUSTER_CASE == 11
struct S { int tag; union { struct { int a[2]; int b; } s; long l; } u; };
int main(void)
{
    struct S x = { .u.s.a[1] = 7, .u.s.b = 4 };
    return x.tag != 0 || x.u.s.a[0] != 0 || x.u.s.a[1] != 7 || x.u.s.b != 4;
}
#elif BUSTER_CASE == 12
struct Pair { int x; int y; };
union U { struct Pair p; long l; };
int main(void)
{
    union U u = { .p = { .x = 2, .y = 5 } };
    union U *q = &u;
    q->p.x += 4;
    return q->p.x != 6 || q->p.y != 5;
}
#elif BUSTER_CASE == 13
union U { int i; long l; };
int main(void)
{
    union U u;
    u.l = 9L;
    int fail = u.l != 9L;
    u.i = 4;
    fail |= u.i != 4;
    return fail != 0;
}
#elif BUSTER_CASE == 14
union U { int i; long l; };
int main(void)
{
    union U u = { .i = 11 };
    int bad = _Generic(u, union U: 0, default: 1);
    bad |= _Generic(u.i, int: 0, default: 1);
    return bad != 0 || u.i != 11;
}
#elif BUSTER_CASE == 15
union U { char c[5]; int i; };
_Static_assert(sizeof(union U) >= sizeof(int), "union too small");
_Static_assert(_Alignof(union U) >= _Alignof(int), "union underaligned");
int main(void)
{
    union U u = { .i = 12 };
    return u.i != 12;
}
#elif BUSTER_CASE == 16
struct S { int tag; union { long l; int i; } value; };
static struct S make(int tag, long amount)
{
    struct S s = { .tag = tag, .value.l = amount };
    return s;
}
int main(void)
{
    struct S s = make(3, 900000L);
    return s.tag != 3 || s.value.l != 900000L;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
