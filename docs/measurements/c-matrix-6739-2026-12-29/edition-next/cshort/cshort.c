/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* C90 short-circuit operator and conditional-expression conformance cases. */
#if BUSTER_CASE == 1
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int n = 0;
    return (0 && bump(&n)) != 0 || n != 0;
}
#elif BUSTER_CASE == 2
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int n = 0;
    return (1 || bump(&n)) != 1 || n != 0;
}
#elif BUSTER_CASE == 3
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int n = 0;
    return (1 && bump(&n)) != 1 || n != 1;
}
#elif BUSTER_CASE == 4
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int n = 0;
    return (0 || bump(&n)) != 1 || n != 1;
}
#elif BUSTER_CASE == 5
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int x = 0, y = 0;
    return (0 && (x = 1, bump(&y))) != 0 || x != 0 || y != 0;
}
#elif BUSTER_CASE == 6
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int x = 0, y = 0;
    return (1 || (x = 1, bump(&y))) != 1 || x != 0 || y != 0;
}
#elif BUSTER_CASE == 7
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int x = 0, y = 0;
    return ((bump(&x), 0) && (y = 1, bump(&y))) != 0 || x != 1 || y != 0;
}
#elif BUSTER_CASE == 8
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int x = 0, y = 0;
    return ((bump(&x), 1) || (y = 2, bump(&y))) != 1 || x != 1 || y != 0;
}
#elif BUSTER_CASE == 9
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int x = 0, y = 0;
    return (1 ? 7 : (x = 1, bump(&y))) != 7 || x != 0 || y != 0;
}
#elif BUSTER_CASE == 10
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int x = 0, y = 0;
    return (0 ? (x = 1, bump(&y)) : bump(&y)) != 1 || x != 0 || y != 1;
}
#elif BUSTER_CASE == 11
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int n = 0;
    return (bump(&n) ? bump(&n) : 0) != 2 || n != 2;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int a = 3, b = 4;
    return (1 ? &a : &b) != &a || (0 ? &a : 0) != 0 || a != 3 || b != 4;
}
#elif BUSTER_CASE == 13
int main(void)
{
    long x = 9;
    unsigned char c = 3;
    int r = (1 ? c : x) == 3;
    int w = sizeof(0 ? (char)1 : x) == sizeof(long);
    return r != 1 || !w;
}
#elif BUSTER_CASE == 14
int main(void)
{
    long l = 2;
    unsigned u = 0;
    int a = 5, *p = &a;
    int r = (p != 0) && (l > u);
    int s = (u || p) == 1;
    return r != 1 || s != 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    long l = 2;
    unsigned u = 2;
    int a = 0, *p = &a;
    int r = (l == u) ? (p != 0) : (l < u);
    int s = sizeof(1 ? (l > u) : (p == 0)) == sizeof(int);
    return r != 1 || !s;
}
#elif BUSTER_CASE == 16
static int bump(int *p)
{
    return ++*p;
}
int main(void)
{
    int n = 0;
    return ((0 || bump(&n)) ? &n : 0) != &n || (1 && (bump(&n), 0)) != 0 || n != 2;
}
#else
#error select BUSTER_CASE in 1 through 16
#endif
