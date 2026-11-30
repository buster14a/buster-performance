/* immintrin.h's types: a vector is as aligned as it is large, and goes to a function in a vector register. */
typedef long long v4di __attribute__((__vector_size__(32), __aligned__(32)));
typedef double v4df __attribute__((__vector_size__(32), __aligned__(32)));
typedef long long v8di __attribute__((__vector_size__(64), __aligned__(64)));
static inline v4di __attribute__((__always_inline__, __nodebug__)) add4(v4di a, v4di b) { return a + b; }
static v4di mix4(long k, v4di a, v4di b, double scale, v4df f) { v4di r = a - b; return r + (v4di){ k, 0, 0, (long)(f[1] * scale) }; }
static v8di twice8(v8di a, int k) { v8di r = a + a; return r - (v8di){ 0, 0, 0, 0, 0, 0, 0, k }; }
long run(long x)
{
    v4di a = { x, 2, 3, 4 };
    v4di b = { 10, 20, 30, x * 3 };
    v4di c = add4(a, b);
    v4di d = mix4(x, c, a, 2.5, (v4df){ 1.5, (double)x, 3.5, 4.5 });
    v8di z = { x, 1, 2, 3, 4, 5, 6, 7 };
    v8di w = twice8(z, (int)x);
    return c[0] + c[3] * 3 + d[0] * 5 + d[2] * 7 + d[3] * 9 + w[0] * 11 + w[7] * 13;
}
