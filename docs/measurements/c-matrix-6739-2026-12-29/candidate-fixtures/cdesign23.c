// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 empty-initializer differential controls (#6739): build with
// -DBUSTER_CASE=1..16; each selected case is a standalone program that exits 0
// when its empty-initialization checks hold and nonzero otherwise.

#if BUSTER_CASE == 1
int main(void)
{
    static int si = {};
    int i = {};
    double d = {};
    char c = {};
    return si != 0 || i != 0 || d != 0.0 || c != 0;
}
#elif BUSTER_CASE == 2
int main(void)
{
    static int *sp = {};
    int *p = {};
    void (*fp)(void) = {};
    return sp != 0 || p != 0 || fp != 0;
}
#elif BUSTER_CASE == 3
int main(void)
{
    static int a[4] = {};
    int b[3] = {};
    return a[0] != 0 || a[1] != 0 || a[2] != 0 || a[3] != 0 ||
        b[0] != 0 || b[1] != 0 || b[2] != 0;
}
#elif BUSTER_CASE == 4
int main(void)
{
    static int a[2][3] = {};
    int b[2][2] = {};
    return a[0][0] != 0 || a[0][1] != 0 || a[0][2] != 0 ||
        a[1][0] != 0 || a[1][1] != 0 || a[1][2] != 0 ||
        b[0][0] != 0 || b[0][1] != 0 || b[1][0] != 0 || b[1][1] != 0;
}
#elif BUSTER_CASE == 5
struct S { int i; int *p; int a[2][2]; };
int main(void)
{
    static struct S s = {};
    struct S t = {};
    return s.i != 0 || s.p != 0 || s.a[0][0] != 0 || s.a[0][1] != 0 ||
        s.a[1][0] != 0 || s.a[1][1] != 0 || t.i != 0 || t.p != 0 ||
        t.a[0][0] != 0 || t.a[0][1] != 0 || t.a[1][0] != 0 || t.a[1][1] != 0;
}
#elif BUSTER_CASE == 6
struct In { int *p; int a[2]; };
struct Out { struct In in[2]; long n; };
int main(void)
{
    struct Out o = {};
    return o.n != 0 || o.in[0].p != 0 || o.in[1].p != 0 ||
        o.in[0].a[0] != 0 || o.in[0].a[1] != 0 ||
        o.in[1].a[0] != 0 || o.in[1].a[1] != 0;
}
#elif BUSTER_CASE == 7
struct Leaf { int x; int *p; };
struct Mid { struct Leaf leaf; int a[2]; };
struct Top { struct Mid mid; int y; };
int main(void)
{
    struct Top t = { { { {}, {} }, {} }, {} };
    return t.mid.leaf.x != 0 || t.mid.leaf.p != 0 ||
        t.mid.a[0] != 0 || t.mid.a[1] != 0 || t.y != 0;
}
#elif BUSTER_CASE == 8
struct A { int x; struct { int y; int *p; int z[2]; }; };
int main(void)
{
    struct A a = {};
    return a.x != 0 || a.y != 0 || a.p != 0 || a.z[0] != 0 || a.z[1] != 0;
}
#elif BUSTER_CASE == 9
struct A { int x; union { struct { int y; int *p; } s; long u; }; };
int main(void)
{
    struct A a = {};
    return a.x != 0 || a.s.y != 0 || a.s.p != 0;
}
#elif BUSTER_CASE == 10
union U { struct { int *p; int a[2][2]; } s; long l; };
int main(void)
{
    static union U u = {};
    union U v = {};
    return u.s.p != 0 || u.s.a[0][0] != 0 || u.s.a[0][1] != 0 ||
        u.s.a[1][0] != 0 || u.s.a[1][1] != 0 || v.s.p != 0 ||
        v.s.a[0][0] != 0 || v.s.a[0][1] != 0 || v.s.a[1][0] != 0 ||
        v.s.a[1][1] != 0;
}
#elif BUSTER_CASE == 11
struct S { int x; int *p; int a[2]; };
int main(void)
{
    struct S s = { .a = {}, .p = {}, .x = {} };
    return s.x != 0 || s.p != 0 || s.a[0] != 0 || s.a[1] != 0;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int x = (int){};
    int *p = (int *){};
    double d = (double){};
    return x != 0 || p != 0 || d != 0.0;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int *p = (int[3]){};
    int (*q)[2] = (int[2][2]){};
    return p[0] != 0 || p[1] != 0 || p[2] != 0 ||
        q[0][0] != 0 || q[0][1] != 0 || q[1][0] != 0 || q[1][1] != 0;
}
#elif BUSTER_CASE == 14
struct S { int x; int *p; int a[2]; };
int main(void)
{
    struct S *q = &(struct S){};
    return q->x != 0 || q->p != 0 || q->a[0] != 0 || q->a[1] != 0;
}
#elif BUSTER_CASE == 15
struct In { int x; int *p; };
struct Out { struct In in; int a[2]; };
int main(void)
{
    struct Out *o = &(struct Out){ .in = { .x = {}, .p = {} }, .a = { {}, {} } };
    return o->in.x != 0 || o->in.p != 0 || o->a[0] != 0 || o->a[1] != 0;
}
#elif BUSTER_CASE == 16
struct Leaf { int x; int *p; };
struct Mid { struct Leaf leaf; int a[2]; };
int main(void)
{
    struct Mid *q = &(struct Mid){ .leaf = { {}, {} }, .a = {} };
    struct Mid *r = &(struct Mid){ { {}, {} }, {} };
    return q->leaf.x != 0 || q->leaf.p != 0 || q->a[0] != 0 || q->a[1] != 0 ||
        r->leaf.x != 0 || r->leaf.p != 0 || r->a[0] != 0 || r->a[1] != 0;
}
#else
#error "define BUSTER_CASE to a value from 1 to 16"
#endif
