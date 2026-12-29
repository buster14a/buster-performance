// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Compile one case with -DBUSTER_CASE=1..16; every main returns 0 only on success.

#if BUSTER_CASE == 1
int main(void)
{
    int zero = 0, pos = 17, neg = -9;
    _Bool a = zero, b = pos, c = neg;
    return !(a == 0 && b == 1 && c == 1 && (int)a == 0 && b + c == 2);
}
#elif BUSTER_CASE == 2
int main(void)
{
    double dz = -0.0, dn = -3.5;
    float fz = 0.0f, fn = 0.25f;
    long double lz = -0.0L, ln = -4.0L;
    _Bool a = dz, b = dn, c = fz, d = fn, e = lz, f = ln;
    return !(a == 0 && b == 1 && c == 0 && d == 1 && e == 0 && f == 1 && d + f == 2);
}
#elif BUSTER_CASE == 3
int main(void)
{
    int object = 3;
    int *p = &object, *q = 0;
    _Bool a = p, b = q;
    int n = a * 4;
    return !(a == 1 && b == 0 && n == 4 && p == &object && q == 0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    int array[3] = { 0, 0, 0 };
    int (*p)[3] = &array, (*q)[3] = 0;
    _Bool one = p, zero = q;
    int n = one + zero;
    return !(one == 1 && zero == 0 && n == 1 && p == &array && q == 0);
}
#elif BUSTER_CASE == 5
static int f(int x)
{
    return x + 1;
}

int main(void)
{
    int (*p)(int) = f, (*q)(int) = 0;
    _Bool one = p, zero = q;
    int n = one * 6;
    return !(one == 1 && zero == 0 && n == 6 && p == f && q == 0);
}
#elif BUSTER_CASE == 6
int main(void)
{
    double _Complex d = 2.0;
    float _Complex f = -0.0f;
    long double _Complex l = 3.0L;
    d = d - 2.0;
    l = l - 3.0L;
    _Bool a = d, b = f, c = l;
    return !(a == 0 && b == 0 && c == 0 && a + b + c == 0);
}
#elif BUSTER_CASE == 7
int main(void)
{
    double imag_value = -2.5;
    double _Complex z = 0.0;
    unsigned char *bytes = (unsigned char *)&z, *source = (unsigned char *)&imag_value;
    unsigned i;
    // C99 represents complex as two corresponding reals: real first, imaginary second.
    for (i = 0; i < sizeof imag_value; i += 1)
    {
        bytes[sizeof(double) + i] = source[i];
    }
    _Bool b = z;
    z = z + 4.0;
    _Bool both = z;
    return !(b == 1 && both == 1 && b + both == 2);
}
#elif BUSTER_CASE == 8
int main(void)
{
    double _Complex d = -6.0;
    float _Complex f = 0.25f;
    long double _Complex l = -2.0L;
    _Bool a = d, b = f, c = l;
    return !(a == 1 && b == 1 && c == 1 && a * 4 + b * 2 + c == 7);
}
#elif BUSTER_CASE == 9
int main(void)
{
    _Bool a = 7, b = -3, c = 0;
    int p = a * b, q = 5 * a + 2 * b + 9 * c;
    double r = b * 1.5;
    _Bool d = 6 * 7;
    return !(p == 1 && q == 7 && r == 1.5 && d == 1 && a * 0 == 0 && sizeof(a * b) == sizeof(int));
}
#elif BUSTER_CASE == 10
int main(void)
{
    _Bool a = 0, b = 0, c = 0;
    int x = (a = 17), y = (b = 0.25), z = (c = 0.0);
    _Bool d = (b = -4);
    return !(x == 1 && y == 1 && z == 0 && a == 1 && b == 1 && c == 0 && d == 1);
}
#elif BUSTER_CASE == 11
int main(void)
{
    _Bool a = 0, b = 1;
    int x = ++a, y = ++b;
    return !(x == 1 && a == 1 && y == 1 && b == 1);
}
#elif BUSTER_CASE == 12
int main(void)
{
    _Bool a = 0, b = 1;
    int x = a++, y = b++;
    return !(x == 0 && a == 1 && y == 1 && b == 1);
}
#elif BUSTER_CASE == 13
int main(void)
{
    _Bool a = 0, b = 1;
    int x = --a, y = --b;
    return !(x == 1 && a == 1 && y == 0 && b == 0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    _Bool a = 0, b = 1;
    int x = a--, y = b--;
    return !(x == 0 && a == 1 && y == 1 && b == 0);
}
#elif BUSTER_CASE == 15
struct Bits { _Bool flag : 1; unsigned int u : 3; signed int s : 3; };
int main(void)
{
    struct Bits bits = { 0, 6, -2 };
    bits.flag = 5;
    _Bool f = bits.flag, u = bits.u, s = bits.s;
    bits.flag = 2;
    int keep = bits.flag;
    bits.flag = 0;
    bits.s = 0;
    _Bool clear = bits.flag, zero = bits.s;
    return !(f == 1 && u == 1 && s == 1 && keep == 1 && clear == 0 && zero == 0);
}
#elif BUSTER_CASE == 16
struct Mixed { unsigned int u : 3; signed int s : 3; _Bool b : 1; };
int main(void)
{
    struct Mixed m = { 5, -2, 1 };
    int a = (m.u - 8) < 0 && m.s == -2 && m.s + m.u == 3;
    int b = (m.b - 3) < 0 && m.u - m.b == 4;
    int c = ((_Bool)1 - 3) < 0;
    unsigned int d = (_Bool)1 - 2u;
    return !(a == 1 && b == 1 && c == 1 && d == -1u);
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
