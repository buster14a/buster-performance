struct wide { _Alignas(32) long a; int b; };
static long take(int n, ...)
{
    __builtin_va_list ap;
    __builtin_va_start(ap, n);
    long a = __builtin_va_arg(ap, struct wide).a;
    __builtin_va_end(ap);
    return a + n;
}
long run(long x)
{
    return take(1, x);
}
