// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE == 1
struct P { int x, y; };
struct Q { struct P p; int z; };
int main(void) {
    static const struct Q q = { .p.y = 4, .z = 9 };
    return q.p.x || q.p.y != 4 || q.z != 9;
}
#elif BUSTER_CASE == 2
struct P { int x, y; };
struct Q { struct P p; int z; };
int main(void) {
    struct Q q = { .p = { .y = 4 } };
    return q.p.x || q.p.y != 4 || q.z;
}
#elif BUSTER_CASE == 3
struct P { int x, y; };
struct S { int a; struct P p; int b; };
int main(void) {
    static const struct S s = { 1, .p.y = 2 };
    return s.a != 1 || s.p.x || s.p.y != 2 || s.b;
}
#elif BUSTER_CASE == 4
struct P { int x, y; };
struct S { struct P p; int z; };
int main(void) {
    struct S s = { .p = { .y = 2 }, 3 };
    return s.p.x || s.p.y != 2 || s.z != 3;
}
#elif BUSTER_CASE == 5
int main(void) {
    static const int a[6] = { [4] = 9, [1] = 3 };
    return a[0] || a[1] != 3 || a[2] || a[3] || a[4] != 9 || a[5];
}
#elif BUSTER_CASE == 6
int main(void) {
    int a[5] = { [2] = 7, [4] = 8 };
    return a[0] || a[1] || a[2] != 7 || a[3] || a[4] != 8;
}
#elif BUSTER_CASE == 7
int main(void) {
    int a[5] = { [2] = 1, 2, 3 };
    return a[0] || a[1] || a[2] != 1 || a[3] != 2 || a[4] != 3;
}
#elif BUSTER_CASE == 8
struct S { int tag; int a[4]; };
int main(void) {
    struct S s = { .a[2] = 5, .tag = 1 };
    return s.tag != 1 || s.a[0] || s.a[1] || s.a[2] != 5 || s.a[3];
}
#elif BUSTER_CASE == 9
struct P { int x, y; };
struct S { int tag; struct P p[3]; };
int main(void) {
    static struct S s = { .p[2].y = 6 };
    return s.tag || s.p[0].x || s.p[0].y || s.p[1].x || s.p[1].y || s.p[2].x || s.p[2].y != 6;
}
#elif BUSTER_CASE == 10
struct P { int x, y; };
struct S { struct P p[2]; int z; };
int main(void) {
    struct S s = { .p[1].x = 4, .z = 8 };
    return s.p[0].x || s.p[0].y || s.p[1].x != 4 || s.p[1].y || s.z != 8;
}
#elif BUSTER_CASE == 11
struct P { int a, b; };
union U { int raw; struct P p; };
int main(void) {
    static const union U u = { .p = { .b = 5 } };
    return u.p.a || u.p.b != 5;
}
#elif BUSTER_CASE == 12
struct P { int a, b; };
union U { int raw; struct P p; };
int main(void) {
    union U u = { .p.b = 6 };
    return u.p.a || u.p.b != 6;
}
#elif BUSTER_CASE == 13
struct P { int lo, hi; };
union U { int raw; struct P p; };
struct S { int tag; union U u; };
int main(void) {
    struct S s = { .u.p.hi = 9 };
    return s.tag || s.u.p.lo || s.u.p.hi != 9;
}
#elif BUSTER_CASE == 14
static int n;
static int f(void) { return ++n + 5; }
int main(void) {
    int a[3] = { [1] = f(), 9 };
    return n != 1 || a[0] || a[1] != 6 || a[2] != 9;
}
#elif BUSTER_CASE == 15
struct S { int a, b; };
static int n;
static int f(void) { return ++n + 10; }
int main(void) {
    struct S s = { .b = f(), .a = 2 };
    return n != 1 || s.a != 2 || s.b != 11;
}
#elif BUSTER_CASE == 16
struct P { int x, y; };
int main(void) {
    static const struct P a[3] = { [2] = { .y = 3 }, [0].x = 1, [1] = { .x = 2, 4 } };
    return a[0].x != 1 || a[0].y || a[1].x != 2 || a[1].y != 4 || a[2].x || a[2].y != 3;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
