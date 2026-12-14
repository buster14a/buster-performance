typedef struct { const char* s; unsigned long n; } Str;
typedef struct { double x; long y; } M;
typedef struct { float a, b; } F2;
static long show(int count, ...)
{
    __builtin_va_list va;
    __builtin_va_start(va, count);
    long t = 0;
    for (int i = 0; i < count; i++)
    {
        Str s = __builtin_va_arg(va, Str);
        M m = __builtin_va_arg(va, M);
        F2 f = __builtin_va_arg(va, F2);
        t = t * 7 + (long)s.n + s.s[0] + (long)(m.x * 4) + m.y + (long)(f.a * 2) + (long)(f.b * 8);
    }
    __builtin_va_end(va);
    return t;
}
long run(long x)
{
    Str a = { "hello", 5 }, b = { "world!!", (unsigned long)x };
    M m1 = { 1.5, 7 }, m2 = { -2.25, x };
    F2 f1 = { 0.5f, 1.5f }, f2 = { 3.0f, 4.0f };
    return show(1, a, m1, f1) + show(2, a, m1, f1, b, m2, f2) * 3 + show(3, a, m1, f1, b, m2, f2, a, m2, f1) * 5;
}
