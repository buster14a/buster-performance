/* A record or an enum defined where a type name is read: musl's bit casts, a cast's, sizeof's, a compound literal's. */
typedef unsigned int u32;
typedef unsigned long u64;
#define asuint(f) ((union { float _f; u32 _i; }){ f })._i
#define asfloat(i) ((union { u32 _i; float _f; }){ i })._f
#define asuint64(f) ((union { double _f; u64 _i; }){ f })._i
#define asdouble(i) ((union { u64 _i; double _f; }){ i })._f
static float next_float(float f) { return asfloat(asuint(f) + 1); }
static double scale(double d, int k) { return asdouble(asuint64(d) + ((u64)k << 52)); }
static long tagged(long x)
{
    long n = (long)sizeof(struct pair { long a; char b; });
    struct pair p = { x, 3 };
    return n + p.a * 2 + p.b + (long)_Alignof(struct pair);
}
long run(long x)
{
    long r = asuint((float)x) % 1000;
    r = r * 31 + (long)(next_float((float)x) > (float)x);
    r = r * 31 + (long)scale((double)x, 3);
    r = r * 31 + (long)(asuint64(-0.0) >> 63);
    r = r * 31 + tagged(x);
    r = r * 31 + (long)sizeof(union { char c[7]; short s; });
    r = r * 31 + (long)(enum { low = 3, high = 9 })(x + high) + low;
    r = r * 31 + ((struct { int a, b; }){ (int)x, 4 }).b + ((struct point { short x, y; }){ 1, (short)x }).y;
    struct point q = { 5, 6 };
    return r + q.x * q.y;
}
