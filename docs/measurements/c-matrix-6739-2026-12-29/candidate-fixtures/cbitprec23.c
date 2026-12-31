// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* ISO C23 _BitInt controls: compile with -DBUSTER_CASE=1..16. */
#if BUSTER_CASE == 1
int main(void)
{
    unsigned _BitInt(1) z = 0, o = 1;
    unsigned _BitInt(1) wrap = o + o;
    _Static_assert((unsigned _BitInt(1))1 == 1, "one");
    return z != 0 || o != 1 || wrap != 0 || (o & o) != 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    signed _BitInt(2) lo = -2, hi = 1;
    signed _BitInt(2) sum = lo + hi, prod = lo * hi;
    _Static_assert((signed _BitInt(2))-2 < 1, "range");
    return lo != -2 || hi != 1 || sum != -1 || prod != -2 || (hi * hi) != 1;
}
#elif BUSTER_CASE == 3
typedef _BitInt(17) S17;
int main(void)
{
    S17 lo = (S17)(-65536), hi = (S17)65535;
    S17 wrapped = (S17)((unsigned _BitInt(17))hi + (unsigned _BitInt(17))1);
    _Static_assert((S17)65535 == 65535, "max");
    return lo != -65536 || hi != 65535 || wrapped != -65536;
}
#elif BUSTER_CASE == 4
int main(void)
{
    unsigned _BitInt(64) top = (unsigned _BitInt(64))1 << 63;
    signed _BitInt(64) max = (signed _BitInt(64))(top - 1);
    signed _BitInt(64) min = -max - 1;
    unsigned _BitInt(64) all = ~(unsigned _BitInt(64))0;
    return max + min != -1 || (unsigned _BitInt(64))max != top - 1
        || (unsigned _BitInt(64))min != top || all != (unsigned _BitInt(64))-1 || all + 1 != 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    signed _BitInt(6) neg = -3;
    unsigned _BitInt(3) a = (unsigned _BitInt(3))10;
    unsigned _BitInt(5) b = (unsigned _BitInt(5))-1;
    unsigned _BitInt(4) c = (unsigned _BitInt(4))neg;
    unsigned _BitInt(6) d = (unsigned _BitInt(6))257;
    return a != 2 || b != 31 || c != 13 || d != 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    signed _BitInt(3) a = (signed _BitInt(3))4;
    signed _BitInt(4) b = (signed _BitInt(4))15, c = (signed _BitInt(4))-9;
    unsigned _BitInt(4) u = 13;
    signed _BitInt(4) d = (signed _BitInt(4))u;
    signed _BitInt(8) e = (signed _BitInt(8))-100;
    return a != -4 || b != -1 || c != 7 || d != -3 || e != -100;
}
#elif BUSTER_CASE == 7
int main(void)
{
    unsigned _BitInt(5) a = 31, one = 1, zero = 0, c = 17, two = 2;
    unsigned _BitInt(5) s = a + one, d = zero - one, p = c * two;
    _Static_assert((unsigned _BitInt(5))31 + (unsigned _BitInt(5))1 == 0, "wrap");
    return s != 0 || d != 31 || p != 2 || ++a != 0 || a != 0;
}
#elif BUSTER_CASE == 8
int main(void)
{
    signed _BitInt(10) a = -300, b = 7, c = 2, hundred = 100;
    signed _BitInt(10) q = a / b, r = a % b, m = a + c * hundred;
    return q != -42 || r != -6 || m != -100 || b * c != 14;
}
#elif BUSTER_CASE == 9
int main(void)
{
    signed _BitInt(7) a = 10;
    signed _BitInt(12) b = 200;
    int sum_type = _Generic(a + b, _BitInt(12): 1, default: 0);
    int mul_type = _Generic(a * b, _BitInt(12): 1, default: 0);
    return !sum_type || !mul_type || (a + b) != 210 || (a * b) != 2000;
}
#elif BUSTER_CASE == 10
int main(void)
{
    unsigned _BitInt(6) u = 60;
    signed _BitInt(9) s = -20;
    unsigned _BitInt(10) v = 1000;
    signed _BitInt(8) t = -1;
    return !_Generic(u + s, _BitInt(9): 1, default: 0)
        || !_Generic(v + t, unsigned _BitInt(10): 1, default: 0) || (u + s) != 40 || (v + t) != 999;
}
#elif BUSTER_CASE == 11
int main(void)
{
    unsigned _BitInt(8) u = 3;
    signed _BitInt(8) s = 5;
    unsigned _BitInt(64) w = 1;
    _Static_assert(((unsigned _BitInt(8))1 << 7) == 128, "shift");
    return (u << 5) != 96 || (u >> 1) != 1 || (s << 2) != 20 || (s >> 1) != 2
        || (w << 63) != ((unsigned _BitInt(64))1 << 63) || ((w << 63) >> 63) != 1;
}
#elif BUSTER_CASE == 12
enum E { E3 = 3, E7 = 7 };
int main(void)
{
    enum E e = E7;
    signed _BitInt(3) s = E3;
    unsigned _BitInt(4) u = e;
    e = (enum E)(u - 4);
    return u != 7 || s != 3 || e != E3;
}
#elif BUSTER_CASE == 13
struct S { unsigned _BitInt(1) c : 1; unsigned _BitInt(5) a : 3; signed _BitInt(5) b : 4; };
int main(void)
{
    struct S x = { 1, 7, -8 };
    int bad = x.c != 1 || x.a != 7 || x.b != -8;
    x.c = 0; x.a = 5; x.b = 3;
    return bad || x.c != 0 || x.a != 5 || x.b != 3;
}
#elif BUSTER_CASE == 14
int main(void)
{
    unsigned _BitInt(4) u[3] = { 0, 9, 15 };
    signed _BitInt(5) s[2] = { -16, 15 };
    unsigned _BitInt(4) *p = &u[1];
    *p = (unsigned _BitInt(4))20;
    return u[0] != 0 || u[1] != 4 || u[2] != 15 || s[0] != -16 || s[1] != 15 || *p != 4;
}
#elif BUSTER_CASE == 15
static unsigned _BitInt(5) mix(signed _BitInt(5) a, unsigned _BitInt(5) b)
{
    return (unsigned _BitInt(5))a + b;
}
int main(void)
{
    unsigned _BitInt(5) r = mix(-1, 30);
    return r != 29 || mix(15, 1) != 16 || mix(-16, 31) != 15;
}
#elif BUSTER_CASE == 16
int main(void)
{
    long l = 5;
    return !_Generic((unsigned _BitInt(7))127 + 1, int: 1, default: 0)
        || !_Generic((unsigned _BitInt(40))100 + (-1), unsigned _BitInt(40): 1, default: 0)
        || !_Generic((signed _BitInt(40))100 + l, long: 1, default: 0)
        || ((unsigned _BitInt(7))127 + 1) != 128 || ((unsigned _BitInt(40))100 + (-1)) != 99
        || ((signed _BitInt(40))100 + l) != 105;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
