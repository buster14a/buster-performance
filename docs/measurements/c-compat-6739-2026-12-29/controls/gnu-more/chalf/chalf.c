/*
 * Scalar _Float16 conformance examples for Linux x86-64 LP64 under GNU17.
 * Select one independent program with -DBUSTER_CASE=1..16.
 * Cases 5, 6 and 16 check round-to-nearest-even at exact binary ties.
 */
#if BUSTER_CASE == 1
int main(void)
{
    _Float16 a = (_Float16)1.5f;
    _Float16 b = (_Float16)-2.25f;
    return !(a > (_Float16)0.0f && b < a && a != b);
}
#elif BUSTER_CASE == 2
int main(void)
{
    _Float16 a = (_Float16)1.5f;
    _Float16 b = (_Float16)0.25f;
    _Float16 c = a + b;
    _Float16 d = (a - b) * (_Float16)2.0f;
    _Float16 e = a / b;
    return !(c == (_Float16)1.75f && d == (_Float16)2.5f && e == (_Float16)6.0f && -a == (_Float16)-1.5f);
}
#elif BUSTER_CASE == 3
int main(void)
{
    _Float16 one = (_Float16)0.0f;
    _Float16 four[4] = { one, one, one, one };
    _Static_assert(sizeof(_Float16) == 2, "half size");
    return !(sizeof one == 2 && sizeof four == 8 && sizeof(_Float16) == sizeof(one));
}
#elif BUSTER_CASE == 4
struct HalfPair
{
    char tag;
    _Float16 value;
};
int main(void)
{
    struct HalfPair p = { 7, (_Float16)2.0f };
    return !(_Alignof(_Float16) == 2 && sizeof p == 4 && p.tag == 7 && p.value == (_Float16)2.0f);
}
#elif BUSTER_CASE == 5
int main(void)
{
    volatile float a = 2049.0f, b = 2051.0f;
    volatile float c = 1.0f + 1.0f / 2048.0f, d = 1.0f + 3.0f / 2048.0f;
    _Float16 ha = (_Float16)a, hb = (_Float16)b, hc = (_Float16)c, hd = (_Float16)d;
    return !(ha == (_Float16)2048.0f && hb == (_Float16)2052.0f && hc == (_Float16)1.0f && hd == (_Float16)1.001953125f);
}
#elif BUSTER_CASE == 6
int main(void)
{
    volatile float e = 1.0f / 16384.0f, sub = 1023.0f / 16777216.0f;
    volatile float tie = e - 1.0f / 33554432.0f;
    _Float16 s = (_Float16)sub, n = (_Float16)e, t = (_Float16)tie;
    return !((float)s == 1023.0f / 16777216.0f && (float)n == 1.0f / 16384.0f && (float)t == 1.0f / 16384.0f);
}
#elif BUSTER_CASE == 7
int main(void)
{
    _Float16 h = (_Float16)42.75f;
    int i = (int)h, j = (int)(_Float16)-3.5f;
    unsigned u = (unsigned)(_Float16)7.0f;
    double d = (double)h;
    float f = (float)(_Float16)-2.5f;
    return !(i == 42 && j == -3 && u == 7u && d == 42.75 && f == -2.5f && (_Float16)d == h);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile _Float16 a = (_Float16)1.5f;
    _Float16 x = a;
    a = (_Float16)-2.25f;
    _Float16 y = a;
    return !(x == (_Float16)1.5f && y == (_Float16)-2.25f);
}
#elif BUSTER_CASE == 9
int main(void)
{
    _Float16 a[4] = { (_Float16)1.0f, (_Float16)2.0f, (_Float16)4.0f, (_Float16)8.0f };
    _Static_assert(sizeof(a) == 8, "half array size");
    _Float16 s = a[0] + a[1] + a[2] + a[3];
    a[2] = a[3] - a[1];
    return !(s == (_Float16)15.0f && a[2] == (_Float16)6.0f && a[3] == (_Float16)8.0f);
}
#elif BUSTER_CASE == 10
int main(void)
{
    _Float16 a = (_Float16)1.5f, b = (_Float16)-2.25f;
    int flag = 1;
    _Float16 x = flag ? a : b;
    _Float16 y = !flag ? a : b;
    _Float16 z = (a < b) ? a : b;
    return !(x == a && y == b && z == b);
}
#elif BUSTER_CASE == 11
int main(void)
{
    _Float16 h = (_Float16)1.5f;
    float f = h + 2.5f;
    double d = h * 2.0;
    _Float16 g = h + 2;
    int i = (int)(h + (_Float16)2.5f);
    return !(f == 4.0f && d == 3.0 && g == (_Float16)3.5f && i == 4);
}
#elif BUSTER_CASE == 12
static _Float16 half_add(_Float16 a, _Float16 b)
{
    return (_Float16)(a + b);
}
int main(void)
{
    _Float16 a = (_Float16)1.5f, b = (_Float16)2.25f;
    return !(half_add(a, b) == (_Float16)3.75f);
}
#elif BUSTER_CASE == 13
static _Float16 half_mix(_Float16 a, _Float16 b, _Float16 c)
{
    return (_Float16)((a * b) - c);
}
int main(void)
{
    _Float16 a = (_Float16)3.0f, b = (_Float16)5.0f, c = (_Float16)1.25f;
    return !(half_mix(a, b, c) == (_Float16)13.75f);
}
#elif BUSTER_CASE == 14
#define BUSTER_HALF_KIND(x) _Generic((x), _Float16: 1, float: 2, double: 3, default: 0)
int main(void)
{
    _Float16 h = (_Float16)1.0f;
    float f = (float)h;
    double d = (double)h;
    return !(BUSTER_HALF_KIND(h) == 1 && BUSTER_HALF_KIND(f) == 2 && BUSTER_HALF_KIND(d) == 3);
}
#elif BUSTER_CASE == 15
int main(void)
{
    _Float16 h = (_Float16)1.25f;
    h += (_Float16)0.5f;
    h *= (_Float16)2.0f;
    h -= (_Float16)0.25f;
    h /= (_Float16)0.5f;
    return !(h == (_Float16)6.5f);
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile _Float16 a = (_Float16)2048.0f, c = (_Float16)2050.0f, b = (_Float16)1.0f;
    _Float16 down = a + b;
    _Float16 up = c + b;
    return !(down == (_Float16)2048.0f && up == (_Float16)2052.0f);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
