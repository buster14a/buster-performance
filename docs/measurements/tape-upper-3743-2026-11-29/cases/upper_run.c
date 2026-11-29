static long wide(long u, long v)
{
    return u * 3 - v;
}
/* The second arm a long narrowed, already in the result's register. */
static long stored(long a, long b, int k)
{
    long y = (k == 12345 ? (unsigned)-46 : (unsigned)wide(a, b));
    return y;
}
/* The first arm a negative constant, the result 32 bits. */
static long negative_first(int k, unsigned u)
{
    long y = k == -9 ? -46 : u;
    return y;
}
static unsigned long int_result(int k, int i)
{
    return (unsigned long)(unsigned)(k == -9 ? -1 : i);
}
static long int_second(long a, long b, int k)
{
    return (long)(unsigned long)(unsigned)(k == -9 ? 5 : (int)wide(a, b));
}
static long narrowed_sum(long a, long b, int k, unsigned u)
{
    long y = k == -9 ? u : (unsigned)(a + b);
    return y;
}
static long compared(int k, unsigned u)
{
    return (k == -9 ? -46 : u) > 4000000000L;
}
static long both_calls(long a, long b, int k)
{
    long y = 0;
    y = k == -9 ? (unsigned)wide(a, b) : (unsigned)wide(b, a);
    return y * 2;
}
long run(long x)
{
    unsigned long r = 0;
    r = r * 31 + (unsigned long)stored(-x, -13, -9);
    r = r * 31 + (unsigned long)stored(x, 5, 12345);
    r = r * 31 + (unsigned long)negative_first(-9, (unsigned)x);
    r = r * 31 + (unsigned long)negative_first(4, 3000000000u + (unsigned)x);
    r = r * 31 + int_result(-9, (int)x);
    r = r * 31 + int_result(3, (int)-x);
    r = r * 31 + (unsigned long)int_second(-x, x, 3);
    r = r * 31 + (unsigned long)narrowed_sum(-2 * x, x / 2, 4, 0);
    r = r * 31 + (unsigned long)compared(-9, 1);
    r = r * 31 + (unsigned long)both_calls(x, -x, 3);
    return (long)(r % 1000000007ul);
}
