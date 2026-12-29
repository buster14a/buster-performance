// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C23 empty-initializer controls (#6739), selected by -DBUSTER_CASE=1..16. Each main returns 0 only when every named
// member and array element holds its required value; padding and inactive union members are never read.
// 1-4 scalar integers, floating and static storage; 5 null pointers; 6 bitfields; 7-8 nested aggregates; 9-10 union
// first member; 11-12 lexical and static arrays; 13 designated nested subaggregates; 14 VLA; 15-16 compound literals.

#if BUSTER_CASE == 1
int main(void)
{
    _Bool b = {};
    char c = {};
    signed char sc = {};
    short s = {};
    int i = {};
    return b || c || sc || s || i;
}
#elif BUSTER_CASE == 2
int main(void)
{
    unsigned char uc = {};
    unsigned short us = {};
    unsigned int ui = {};
    unsigned long ul = {};
    unsigned long long ull = {};
    return uc || us || ui || ul || ull;
}
#elif BUSTER_CASE == 3
int main(void)
{
    float f = {};
    double d = {};
    long double ld = {};
    return f || d || ld;
}
#elif BUSTER_CASE == 4
static long sl = {};
static long long sll = {};
static float sf = {};
static long double sld = {};
int main(void)
{
    static double sd = {};
    return sl || sll || sf || sld || sd;
}
#elif BUSTER_CASE == 5
static int *gap = {};
int main(void)
{
    void *vp = {};
    char **cpp = {};
    int (*fp)(void) = {};
    return gap != 0 || vp != 0 || cpp != 0 || fp != 0;
}
#elif BUSTER_CASE == 6
struct Bits { unsigned int u : 3; signed int s : 5; _Bool b : 1; int tail; };
static struct Bits gb = {};
int main(void)
{
    struct Bits b = {};
    return b.u || b.s || b.b || b.tail || gb.u || gb.s || gb.b || gb.tail;
}
#elif BUSTER_CASE == 7
struct Inner { int i; long l[2]; };
struct Outer { struct Inner in; double d[2]; int tail; };
int main(void)
{
    struct Outer o = {};
    return o.in.i || o.in.l[0] || o.in.l[1] || o.d[0] || o.d[1] || o.tail;
}
#elif BUSTER_CASE == 8
struct Leaf { int y; long z[2]; };
struct Node { int x; struct Leaf leaf; int a[2]; };
static struct Node n = {};
int main(void)
{
    return n.x || n.leaf.y || n.leaf.z[0] || n.leaf.z[1] || n.a[0] || n.a[1];
}
#elif BUSTER_CASE == 9
union U { unsigned long long first; double other; void *ptr; };
static union U gu = {};
int main(void)
{
    union U u = {};
    return u.first != 0 || gu.first != 0;
}
#elif BUSTER_CASE == 10
struct Payload { int x; long y[2]; };
union V { struct Payload first; double other; };
int main(void)
{
    union V v = {};
    return v.first.x || v.first.y[0] || v.first.y[1];
}
#elif BUSTER_CASE == 11
int main(void)
{
    int a[3] = {};
    long b[2][2] = {};
    int *p[2] = {};
    return a[0] || a[1] || a[2] || b[0][0] || b[0][1] || b[1][0] || b[1][1] || p[0] != 0 || p[1] != 0;
}
#elif BUSTER_CASE == 12
static int ga[3] = {};
static short gs[2][2] = {};
int main(void)
{
    static double sd[2] = {};
    return ga[0] || ga[1] || ga[2] || gs[0][0] || gs[0][1] || gs[1][0] || gs[1][1] || sd[0] || sd[1];
}
#elif BUSTER_CASE == 13
struct Leaf { int x; int y[2]; };
struct Mid { struct Leaf leaf; int arr[2]; };
struct Root { int tag; struct Mid mid; int tail[2]; };
int main(void)
{
    struct Root r = { .tag = 3, .mid = { .leaf = {}, .arr[1] = 5 }, .tail = {} };
    return r.tag != 3 || r.mid.leaf.x || r.mid.leaf.y[0] || r.mid.leaf.y[1] || r.mid.arr[0] || r.mid.arr[1] != 5 || r.tail[0] || r.tail[1];
}
#elif BUSTER_CASE == 14
int main(void)
{
    int n = 4;
    int r = 0;
    for (int k = 0; k < 2; k++)
    {
        int a[n] = {};
        r |= a[0] | a[1] | a[2] | a[3];
        a[0] = a[1] = a[2] = a[3] = 7;
    }
    return r != 0;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int i = (int){};
    double d = (double){};
    int *p = (int *){};
    return i || d || p != 0;
}
#elif BUSTER_CASE == 16
struct Pair { int x; long y[2]; };
int main(void)
{
    struct Pair p = (struct Pair){};
    int *a = (int[3]){};
    return p.x || p.y[0] || p.y[1] || a[0] || a[1] || a[2];
}
#else
#error "BUSTER_CASE must be defined as 1 through 16"
#endif
