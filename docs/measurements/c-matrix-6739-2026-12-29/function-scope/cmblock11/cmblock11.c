// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Ordinary ISO C11 differential controls for #6739: lvalue conversion, qualified and compatible
// types, and array and function conversions in _Generic. BUSTER_CASE selects one independent example.

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#elif BUSTER_CASE == 1
int main(void)
{
    int ok = _Generic("abc", char *: 1, const char *: 2, default: 0) == 1;
    ok &= _Generic(&"abc", char (*)[4]: 1, const char (*)[4]: 2, default: 0) == 1;
    return ok && sizeof("abc") == sizeof(char[4]) && "abc"[2] == 'c' ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    char buf[4] = "abc";
    int ok = _Generic(buf, char *: 1, const char *: 2, default: 0) == 1;
    ok &= _Generic(&buf, char (*)[4]: 1, char *: 2, default: 0) == 1;
    buf[0] = 'A';
    return ok && buf[0] == 'A' && &buf[1] == buf + 1 && sizeof buf == sizeof(char[4]) ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    const int ca[3] = { 1, 2, 3 };
    int ok = _Generic(ca, const int *: 1, int *: 2, default: 0) == 1;
    ok &= _Generic(&ca, const int (*)[3]: 1, int (*)[3]: 2, default: 0) == 1;
    ok &= _Generic(ca[1], int: 1, const int: 2, default: 0) == 1;
    return ok && ca[2] == 3 && sizeof ca == 3 * sizeof(ca[0]) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int x = 4;
    int * const arr[2] = { &x, &x };
    int ok = _Generic(arr, int * const *: 1, int **: 2, default: 0) == 1;
    ok &= _Generic(arr[0], int *: 1, int * const: 2, default: 0) == 1;
    *arr[1] += 3;
    return ok && x == 7 && arr[0] == &x ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int * const cp = &(int){ 1 };
    const int *pc = cp;
    int ok = _Generic(pc, const int *: 1, int *: 2, default: 0) == 1;
    ok &= _Generic(cp, int *: 1, int * const: 2, default: 0) == 1;
    *cp = 2;
    return ok && *pc == 2 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    const volatile int cv = 5;
    volatile int v = 6;
    int ok = _Generic(cv, int: 1, const volatile int: 2, default: 0) == 1;
    ok &= _Generic(v, int: 1, volatile int: 2, default: 0) == 1;
    ok &= _Generic(cv + 0, int: 1, default: 0) == 1;
    return ok && cv == 5 && v == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int a[3] = { 1, 2, 3 };
    int (*pa)[3] = &a;
    int ok = _Generic(a, int *: 1, int (*)[3]: 2, default: 0) == 1;
    ok &= _Generic(&a, int (*)[3]: 1, int **: 2, default: 0) == 1;
    ok &= _Generic(&a[0], int *: 1, int (*)[3]: 2, default: 0) == 1;
    return ok && sizeof *pa == sizeof a && (*pa)[2] == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    typedef int Row[4];
    Row row = { 1, 2, 3, 4 };
    int ok = _Generic(0, Row: 0, int: 1, default: 0) == 1;
    ok &= _Generic(row, int *: 1, Row: 2, default: 0) == 1;
    ok &= _Generic(&row, int (*)[4]: 1, default: 0) == 1;
    return ok && sizeof row == 4 * sizeof(int) && row[0] == 1 && row[3] == 4 ? 0 : 1;
}
#elif BUSTER_CASE == 9
static int bump(int x) { return x + 1; }
int main(void)
{
    int (*p)(int) = bump;
    int ok = _Generic(bump, int (*)(int): 1, default: 0) == 1;
    ok &= _Generic(&bump, int (*)(int): 1, default: 0) == 1;
    ok &= _Generic(*p, int (*)(int): 1, default: 0) == 1;
    return ok && p == &bump && (*p)(4) == 5 && (&bump)(5) == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int ok = _Generic(+(char)1, int: 1, char: 2, default: 0) == 1;
    ok &= _Generic(+(signed char)1, int: 1, signed char: 2, default: 0) == 1;
    ok &= _Generic(+(unsigned char)1, int: 1, unsigned: 2, default: 0) == 1;
    ok &= _Generic(+(unsigned short)1, int: 1, unsigned: 2, default: 0) == 1;
    ok &= _Generic(+(_Bool)1, int: 1, _Bool: 2, default: 0) == 1;
    return ok && +(unsigned char)200 == 200 && +(short)(-3) == -3 ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int m[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
    int ok = _Generic(m, int (*)[3]: 1, int **: 2, default: 0) == 1;
    ok &= _Generic(m[1], int *: 1, int (*)[3]: 2, default: 0) == 1;
    ok &= _Generic(&m[0], int (*)[3]: 1, int **: 2, default: 0) == 1;
    ok &= _Generic(&m, int (*)[2][3]: 1, default: 0) == 1;
    return ok && m[1][2] == 6 && sizeof *m == sizeof(int[3]) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int row[3] = { 1, 2, 3 };
    int (*complete)[3] = &row;
    int (*unknown)[] = &row;
    int ok = _Generic(complete, int (*)[3]: 1, int (*)[4]: 2, default: 0) == 1;
    ok &= _Generic(unknown, int (*)[3]: 1, default: 0) == 1;
    return ok && (void *)complete == (void *)unknown && sizeof *complete == sizeof row && (*complete)[1] == 2 ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int x = 1;
    int y = 2;
    int ok = _Generic(0, int: x, default: y) == 1;
    _Generic(0, int: x, default: y) = 7;
    ok &= _Generic(1, long: y, default: x) == 7;
    return ok && x == 7 && y == 2 ? 0 : 1;
}
#elif BUSTER_CASE == 14
static int deref(const int *p) { return *p; }
int main(void)
{
    int x = 5;
    int (*fp)(const int *) = deref;
    int ok = _Generic(deref, int (*)(const int *): 1, int (*)(int *): 2, default: 0) == 1;
    ok &= _Generic(fp, int (*)(const int *): 1, int (*)(int *): 2, default: 0) == 1;
    return ok && deref(&x) == 5 && fp(&x) == 5 && (*fp)(&x) == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 15
static int add1(int x) { return x + 1; }
static int zero(int x) { return x; }
int main(void)
{
    int (*fp)(int) = _Generic(0, int: add1, default: zero);
    int ok = (_Generic(0, int: add1, default: zero))(4) == 5;
    ok &= zero(0) == 0 && fp == add1 && fp(5) == 6;
    return ok ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    const char * const words[2] = { "ab", "cd" };
    int ok = _Generic(words, const char * const *: 1, const char **: 2, default: 0) == 1;
    ok &= _Generic(words[1], const char *: 1, char *: 2, default: 0) == 1;
    ok &= _Generic(&words[1], const char * const *: 1, const char **: 2, default: 0) == 1;
    return ok && words[0][1] == 'b' && sizeof words == 2 * sizeof(char *) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
