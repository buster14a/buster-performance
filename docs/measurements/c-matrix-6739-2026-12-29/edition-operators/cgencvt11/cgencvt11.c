// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// ISO C11 _Generic conversion controls for #6739, selected by BUSTER_CASE=1..16.

#if BUSTER_CASE == 1
int main(void)
{
    int a[4] = { 0 };
    int r = _Generic(a, int *: 0, default: 1);
    return r;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int r = _Generic("abc", char *: 0, const char *: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int m[2][3] = { { 0 } };
    int r = _Generic(m, int (*)[3]: 0, default: 1);
    return r;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int a[4] = { 0 };
    int r = _Generic(&a, int (*)[4]: 0, int *: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 5
int main(void)
{
    const char s[] = "hi";
    int r = _Generic(s, const char *: 0, char *: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 6
int f(int x) { return x; }
int main(void)
{
    int r = _Generic(f, int (*)(int): 0, default: 1);
    return r;
}
#elif BUSTER_CASE == 7
int f(int x) { return x == 2 ? 0 : 1; }
int g(int x) { return x == 2 ? 1 : 0; }
int main(void)
{
    return _Generic(f, int (*)(int): f, default: g)(2);
}
#elif BUSTER_CASE == 8
int main(void)
{
    int v = 0;
    int *p = &v;
    int r = _Generic(p, int *: 0, const int *: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 9
int main(void)
{
    const int v = 0;
    const int *p = &v;
    int r = _Generic(p, const int *: 0, int *: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile int v = 0;
    volatile int *p = &v;
    int r = _Generic(p, volatile int *: 0, int *: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 11
int main(void)
{
    const volatile int *p = 0;
    int r = _Generic(p, const volatile int *: 0, volatile int *: 1, const int *: 2, int *: 3, default: 4);
    return r;
}
#elif BUSTER_CASE == 12
int main(void)
{
    enum { E0 = 3 };
    int r = _Generic(+E0, int: 0, unsigned int: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 13
enum E { E0 = 1 };
int main(void)
{
    enum E v = E0;
    int r = _Generic(v, enum E: 0, default: 1);
    return r;
}
#elif BUSTER_CASE == 14
enum signed_enum { NEG = -1, POS = 1 };
int main(void)
{
    enum signed_enum v = NEG;
    int r = _Generic(+v, int: 0, unsigned int: 1, default: 2);
    return r;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int x = 0;
    int r = _Generic(x++, int: 0, default: 1);
    return (r == 0 && x == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int x = 0;
    int r = _Generic(0, int: (x = 1), default: (x = 2));
    return (r == 1 && x == 1) ? 0 : 1;
}
#else
#error BUSTER_CASE must be in 1..16
#endif
