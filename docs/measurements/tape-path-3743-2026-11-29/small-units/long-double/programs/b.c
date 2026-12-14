static unsigned long compare(long double a, long double b)
{
    return (a < b) + (a <= b) * 2ul + (a > b) * 4ul + (a >= b) * 8ul + (a == b) * 16ul + (a != b) * 32ul;
}
static unsigned long branch(long double a, long double b)
{
    unsigned long r = 0;
    if (a < b) r += 1;
    if (a <= b) r += 2;
    if (a > b) r += 4;
    if (a >= b) r += 8;
    if (a == b) r += 16;
    if (a != b) r += 32;
    if (a) r += 64;
    if (!a) r += 128;
    if (a && b) r += 256;
    if (a || b) r += 512;
    if (!(a < b) && !(b < a)) r += 1024;
    int turns = 0;
    for (long double i = a; i > b && turns < 8; i -= 1.5L, turns += 1) r += 2048;
    r += (a ? 3ul : 5ul) * 65536 + (b > a ? 7ul : 11ul) * 1048576;
    return r;
}
long run(long x)
{
    long double a = x, zero = 0, nan = zero / zero, inf = 1 / zero;
    const long double values[6] = { a, 2.5L, -zero, nan, inf, -inf };
    unsigned long r = 0;
    for (int i = 0; i < 6; i += 1)
    {
        for (int j = 0; j < 6; j += 1)
        {
            r = r * 1099511628211ul + compare(values[i], values[j]) + branch(values[i], values[j]) * 64;
        }
    }
    r = r * 31 + (1.0L < 2.0L) + (2.0L <= 1) * 2 + (1.5L == 1.5) * 4 + (0.1L != 0.25) * 8 + !0.0L * 16 + !!1e-4940L * 32 + (1.0L && 0.0L) * 64 + (0.0L || 2.0L) * 128;
    r = r * 31 + (0.5L ? 3 : 5) + (0.0L ? 7 : 11) + (1.0L ? x : 2 * x) + (-0.0L ? 13 : 17) + !-0.0L * 512 + (-0.0L || 0.0L) * 1024;
    r = r * 31 + (2.0L < 2.0L) + (2.0L <= 2.0L) * 2 + (2.0L > 2.0L) * 4 + (2.0L >= 2.0L) * 8 + (2.0L == 2.0L) * 16 + (2.0L != 2.0L) * 32 + (3.0L < 2.0L) * 64 + (3.0L > 2) * 128 + (1 >= 2.0L) * 256;
    long double flag = a < 2.5L;
    flag += (a == 5) + (a > 2.5L) * 2;
    return (long)(r + (unsigned long)(flag * 1000));
}
