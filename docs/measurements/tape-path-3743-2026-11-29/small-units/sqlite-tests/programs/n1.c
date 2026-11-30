/* glibc's isnan: __builtin_isnan of a float, a double and a long double (one name for the three), as a condition, as a value, negated, in
   && and ?:, and under values waiting in registers. The NaN is made at run time. */
static long count_nan(const double* values, long n)
{
    long total = 0;
    for (long i = 0; i < n; i++)
    {
        if (__builtin_isnan(values[i]))
        {
            total += 1;
        }
    }
    return total;
}
static int is_nan_long_double(long double v) { return __builtin_isnan(v); }
static int is_nan_float(float v) { return __builtin_isnan(v) ? 7 : 3; }
long run(long x)
{
    double zero = (double)(x - x);
    double nan = zero / zero;
    double inf = (double)x / zero;
    float nanf = (float)nan;
    long double nanl = (long double)zero / (long double)zero;
    double values[6] = { 1.5, nan, inf, -nan, (double)x, inf - inf };
    long r = count_nan(values, 6);
    r = r * 10 + __builtin_isnan(nan) + __builtin_isnan(inf) * 2 + __builtin_isnan((double)x * 0.5) * 4;
    r = r * 10 + is_nan_float(nanf) + is_nan_float((float)x);
    r = r * 10 + is_nan_long_double(nanl) + is_nan_long_double((long double)x) * 2 + __builtin_isnan(nanl * 2.0L) * 4;
    r = r * 10 + (!__builtin_isnan(nan)) + (!__builtin_isnan(zero)) * 2;
    r = r * 10 + (__builtin_isnan(nan) && x > 3 ? 5 : 1) + (__builtin_isnan(inf) || __builtin_isnan(nanf) ? 2 : 0);
    r = r * 10 + ((x * 3) + __builtin_isnan(nan + (double)x)) % 7;
    int flag = __builtin_isnan(values[x % 6]);
    r = r * 10 + flag + (long)sizeof(__builtin_isnan(nan));
    return r;
}
