/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* Supplemental differential controls for C99 array designators and mixed
   structure initializers. Compile one case with -DBUSTER_CASE=N (N=1..16). */

#if BUSTER_CASE == 1
int main(void)
{
    int a[6] = { [1] = 10, [4] = 20 };
    if (sizeof a != 6 * sizeof(int)) return 1;
    if (a[0] != 0 || a[1] != 10 || a[2] != 0) return 1;
    if (a[3] != 0 || a[4] != 20 || a[5] != 0) return 1;
    return 0;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int a[] = { [3] = 7, [1] = 4 };
    if (sizeof a / sizeof a[0] != 4) return 1;
    if (a[0] != 0 || a[1] != 4 || a[2] != 0 || a[3] != 7) return 1;
    return 0;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int a[] = { 1, 2, [5] = 6 };
    if (sizeof a / sizeof a[0] != 6) return 1;
    if (a[0] != 1 || a[1] != 2 || a[2] != 0 || a[3] != 0) return 1;
    if (a[4] != 0 || a[5] != 6) return 1;
    return 0;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int a[7] = { 1, 2, [4] = 5, 6, 7 };
    if (a[0] != 1 || a[1] != 2 || a[2] != 0 || a[3] != 0) return 1;
    if (a[4] != 5 || a[5] != 6 || a[6] != 7) return 1;
    return 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int m[2][4] = { [1][2] = 7, [0][3] = 5 };
    if (m[0][0] != 0 || m[0][1] != 0 || m[0][2] != 0 || m[0][3] != 5) return 1;
    if (m[1][0] != 0 || m[1][1] != 0 || m[1][2] != 7 || m[1][3] != 0) return 1;
    return 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int m[2][3] = { [0][1] = 4, 5, [1][2] = 6 };
    if (m[0][0] != 0 || m[0][1] != 4 || m[0][2] != 5) return 1;
    if (m[1][0] != 0 || m[1][1] != 0 || m[1][2] != 6) return 1;
    return 0;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int a[2][2][3] = { [1][0][2] = 9, [0][1][0] = 3 };
    if (a[0][0][0] != 0 || a[0][0][2] != 0 || a[0][1][0] != 3) return 1;
    if (a[0][1][1] != 0 || a[1][0][0] != 0 || a[1][0][2] != 9) return 1;
    if (a[1][1][2] != 0) return 1;
    return 0;
}
#elif BUSTER_CASE == 8
int main(void)
{
    struct P { int x, y; } p[4] = { [2].y = 8, [0].x = 1, 2 };
    if (sizeof p / sizeof p[0] != 4) return 1;
    if (p[0].x != 1 || p[0].y != 2 || p[1].x != 0 || p[1].y != 0) return 1;
    if (p[2].x != 0 || p[2].y != 8 || p[3].x != 0 || p[3].y != 0) return 1;
    return 0;
}
#elif BUSTER_CASE == 9
int main(void)
{
    struct P { int x, y; } p[] = { [3].y = 7, [1] = { 2, 3 } };
    if (sizeof p / sizeof p[0] != 4) return 1;
    if (p[0].x != 0 || p[0].y != 0 || p[1].x != 2 || p[1].y != 3) return 1;
    if (p[2].x != 0 || p[2].y != 0 || p[3].x != 0 || p[3].y != 7) return 1;
    return 0;
}
#elif BUSTER_CASE == 10
int main(void)
{
    struct S { int tag; int a[3]; int tail; } s = { .a[1] = 5, 6, .tail = 9 };
    if (s.tag != 0 || s.a[0] != 0 || s.a[1] != 5 || s.a[2] != 6) return 1;
    if (s.tail != 9) return 1;
    return 0;
}
#elif BUSTER_CASE == 11
int main(void)
{
    struct In { int v[3]; int w; };
    struct Out { int id; struct In in; int last; };
    struct Out o = { .in.v[2] = 7, .id = 1, .last = 4 };
    if (o.id != 1 || o.in.v[0] != 0 || o.in.v[1] != 0 || o.in.v[2] != 7) return 1;
    if (o.in.w != 0 || o.last != 4) return 1;
    return 0;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int a[2][3] = { { 1, 2 }, [1] = { [1] = 5, 6 } };
    if (a[0][0] != 1 || a[0][1] != 2 || a[0][2] != 0) return 1;
    if (a[1][0] != 0 || a[1][1] != 5 || a[1][2] != 6) return 1;
    return 0;
}
#elif BUSTER_CASE == 13
int main(void)
{
    struct U { int tag; union { int i; struct { short lo, hi; } s; } u; };
    struct U x = { .tag = 3, .u.s = { .hi = 7 } };
    if (x.tag != 3 || x.u.s.lo != 0 || x.u.s.hi != 7) return 1;
    return 0;
}
#elif BUSTER_CASE == 14
int main(void)
{
    struct S { int a[2]; int b; } v[] = {
        [2] = { .a[1] = 4, .b = 5 }, [0].b = 1
    };
    if (sizeof v / sizeof v[0] != 3) return 1;
    if (v[0].a[0] != 0 || v[0].a[1] != 0 || v[0].b != 1) return 1;
    if (v[1].a[0] != 0 || v[1].a[1] != 0 || v[1].b != 0) return 1;
    if (v[2].a[0] != 0 || v[2].a[1] != 4 || v[2].b != 5) return 1;
    return 0;
}
#elif BUSTER_CASE == 15
int main(void)
{
    struct S { int a; int b[2]; int c; int d; } s = { 1, .b[1] = 3, .d = 4 };
    if (s.a != 1 || s.b[0] != 0 || s.b[1] != 3) return 1;
    if (s.c != 0 || s.d != 4) return 1;
    return 0;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int a[][2] = { [2][1] = 5, [0][0] = 1 };
    if (sizeof a / sizeof a[0] != 3) return 1;
    if (a[0][0] != 1 || a[0][1] != 0 || a[1][0] != 0) return 1;
    if (a[1][1] != 0 || a[2][0] != 0 || a[2][1] != 5) return 1;
    return 0;
}
#else
#error "BUSTER_CASE must be set to an integer from 1 through 16"
#endif
