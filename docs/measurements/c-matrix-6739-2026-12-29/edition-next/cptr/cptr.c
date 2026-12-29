/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* Select one case with -DBUSTER_CASE=N, N in 1..16. */
#if BUSTER_CASE == 1
static int pick(const int *p, int i);
int main(void)
{
    int a[3] = { 4, 5, 6 };
    return pick(a, 1) != 5 || pick(a + 2, 0) != 6;
}
static int pick(const int *p, int i)
{
    return p[i];
}
#elif BUSTER_CASE == 2
int main(void)
{
    int a[4] = { 2, 4, 6, 8 };
    int *end = a + 4;
    int *last = end - 1;
    return end != last + 1 || last != &a[3] || *last != 8 || end - a != 4;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int a[6] = { 0, 1, 2, 3, 4, 5 };
    int *p = a + 1;
    int *q = a + 5;
    long d = q - p;
    return d != 4 || p - q != -4 || !(p < q) || p >= q || q[-1] != 4;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int a[5] = { 10, 20, 30, 40, 50 };
    int *p = a + 3;
    int *q = 2 + a;
    return p[-1] != 30 || q[2] != 50 || (a + 4)[0] != 50;
}
#elif BUSTER_CASE == 5
static int add(int a, int b)
{
    return a + b;
}
int main(void)
{
    int (*fn)(int, int) = add;
    return fn(3, 4) != 7 || (*fn)(5, 6) != 11;
}
#elif BUSTER_CASE == 6
static int flip(int x)
{
    return -x;
}
int main(void)
{
    int (*ops[2])(int) = { flip, 0 };
    return ops[0](4) != -4 || ops[1] != 0;
}
#elif BUSTER_CASE == 7
static int (*get(void))(void);
int main(void)
{
    int (*(*p)(void))(void) = get;
    return p() != main;
}
static int (*get(void))(void)
{
    return main;
}
#elif BUSTER_CASE == 8
static int bump(int x)
{
    return x + 1;
}
int main(void)
{
    int (*f)(int) = bump;
    int (**pp)(int) = &f;
    return (*pp)(4) != 5 || (**pp)(4) != 5;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int a[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
    int (*row)[3] = a;
    return row[0][2] != 3 || row[1][0] != 4 || row[1][2] != 6 || (*row)[1] != 2;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int a[3][2] = { { 1, 2 }, { 3, 4 }, { 5, 6 } };
    int (*row)[2] = a + 1;
    return row[-1][1] != 2 || row[0][1] != 4 || row[1][0] != 5 || row + 1 - row != 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int a[3] = { 7, 8, 9 };
    int (*whole)[3] = &a;
    int (*past)[3] = whole + 1;
    return (*whole)[2] != 9 || whole[0][1] != 8 || past != &a + 1 || past - whole != 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int x = 1, y = 2, z = 3;
    int *row[3];
    int **pp = row;
    row[0] = &x;
    row[1] = &y;
    row[2] = &z;
    return pp[2] != &z || *pp[1] != 2 || pp + 3 - pp != 3;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int a[4][2] = { { 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8 } };
    int (*r)[2] = a;
    return r[2][1] != 6 || r + 4 != a + 4 || r + 4 - r != 4 || &r[2] - &r[0] != 2;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int a[2][4] = { { 1, 2, 3, 4 }, { 5, 6, 7, 8 } };
    int (*rows)[4] = a;
    int *p = a[1];
    return rows[1][3] != 8 || rows[0][2] != 3 || p[2] != 7 || p + 4 - a[1] != 4;
}
#elif BUSTER_CASE == 15
static int zero(void)
{
    return 0;
}
int main(void)
{
    int (*f)(void) = zero;
    int (*g)(void) = &zero;
    return f != g || f == 0 || f() != 0;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int a[3] = { 5, 6, 7 };
    long i = 2;
    long d = (a + i) - a;
    return d != 2 || (a + i)[0] != 7 || sizeof(a) != 3 * sizeof(int) || sizeof(void *) != sizeof(long);
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
