struct V { int a; int b; int c; };
static struct V records[100];
static long differences(long x1, long y1, long x2, long y2, long x3, long y3, struct V* p, struct V** q, long i, long x4)
{
    /* Five products held while p - q[i] is divided by 12: the division moved the first product into the registers q[i]'s load had used. */
    return x1 * y1 + (x2 * y2 + (x3 * y3 + (x4 * x4 + (x1 * x2 + (p - q[i])))));
}
long run(long x)
{
    struct V* q[4] = { records + 3, records + 17, records + 40, records + 71 };
    long r = 0;
    for (long k = 0; k < 4; k += 1)
    {
        r = r * 31 + differences(x, x + 2, x - 3, 5, 7, x + k, records + 90 - k, q, k, x + 1);
    }
    return r;
}
