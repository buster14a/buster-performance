struct V { int a; int b; int c; };
long h(long u, long v);
long r0(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    long y = b;
    y = (((b < y) | arr[1]) == (((((long)(p - q[(i + 0) & 3]) * arr[0]) * (long)(q[2] - q[i & 3])) + d) & p->a) ? (unsigned)(-46) : (unsigned)(h(a, c)));
    return y;
}
long r1(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    long y = b;
    y = (arr[1] == (d & p->a) ? (unsigned)(-46) : (unsigned)(h(a, c)));
    return y;
}
long r2(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    long y = (arr[1] == 12345 ? (unsigned)(-46) : (unsigned)(h(a, c)));
    return y;
}
long r3(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    return arr[1] == 12345 ? (unsigned)(-46) : (unsigned)(h(a, c));
}
long r4(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    return a == 12345 ? (unsigned)(-46) : (unsigned)(h(a, c));
}
long r5(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    return a == 12345 ? 7u : (unsigned)(h(a, c));
}
long r6(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    return a == 12345 ? (unsigned)(-46) : (unsigned)(a * c);
}
long r7(long a, long b, long c, long d, struct V* p, struct V** q, long i, int* arr)
{
    unsigned t = (unsigned)(h(a, c));
    return t;
}
