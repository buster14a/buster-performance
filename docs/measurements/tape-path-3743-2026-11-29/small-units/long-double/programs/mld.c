#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <float.h>
#include <complex.h>

static unsigned long long acc;
static void show(const char* what, long double x)
{
    unsigned char b[16];
    memset(b, 0, 16);
    memcpy(b, &x, 10);
    printf("%-10s", what);
    for (int i = 9; i >= 0; i--) { printf("%02x", b[i]); acc = acc * 1099511628211ULL + b[i]; }
    printf("  %.21Lg %La\n", x, x);
}

int main(void)
{
    static const char* nums[] = { "0", "-0", "1", "-1.5", "3.14159265358979323846264338327950288", "1e4932", "1.18973149535723176502e+4932", "1e-4950", "3.6452e-4951", "0x1.8p-16400", "inf", "-inf", "nan",
                                  "123456789012345678901234567890", "1.7976931348623157e308", "4.9e-324", "0.1", "1e22", "1e23", "9007199254740993", "18446744073709551615", "18446744073709551616",
                                  "0.3333333333333333333333333333333333", "2.718281828459045235360287471352662498", "1e-5", "1e5", "0x1p63", "0x1.fffffffffffffffep63", "7.0e-10", "123.456e-3" };
    const int count = (int)(sizeof(nums) / sizeof(nums[0]));
    for (int i = 0; i < count; i++)
    {
        char* end;
        const long double x = strtold(nums[i], &end);
        const double d = strtod(nums[i], 0);
        const float f = strtof(nums[i], 0);
        show(nums[i], x);
        printf("   %Lg %Lf %Le %.3La | %.17g %a | %.9g | %d\n", x, x < 1e30L && x > -1e30L ? x : 0, x, x, d, d, (double)f, (int)(end - nums[i]));
        long double back = 0; double dback = 0; char buf[128];
        snprintf(buf, sizeof buf, "%.25Le %.20e", x, d);
        if (sscanf(buf, "%Lf %lf", &back, &dback) == 2) { show("  back", back); printf("   %a\n", dback); }
    }
    static const long double args[] = { 0.5L, 1.0L, 2.5L, -0.75L, 10.0L, 1e-10L, 123.456L, 0.1L, 3.0L, 1e10L, 0x1p-16400L, 700.5L, -3.5L, 1e300L };
    const int n = (int)(sizeof(args) / sizeof(args[0]));
    for (int i = 0; i < n; i++)
    {
        const long double x = args[i];
        const long double y = args[(i + 3) % n];
        printf("x = %Lg, y = %Lg\n", x, y);
        show("sinl", sinl(x)); show("cosl", cosl(x)); show("tanl", tanl(x)); show("atanl", atanl(x)); show("atan2l", atan2l(x, y));
        show("asinl", asinl(x > 1 || x < -1 ? 1 / x : x)); show("acosl", acosl(x > 1 || x < -1 ? 1 / x : x));
        show("expl", expl(x > 11000 ? 11000 : x)); show("exp2l", exp2l(x > 16000 ? 16000 : x)); show("expm1l", expm1l(x > 11000 ? 11000 : x)); show("logl", logl(fabsl(x))); show("log10l", log10l(fabsl(x))); show("log2l", log2l(fabsl(x))); show("log1pl", log1pl(fabsl(x)));
        show("powl", powl(fabsl(x), y > 100 || y < -100 ? 1.5L : y)); show("sqrtl", sqrtl(fabsl(x))); show("cbrtl", cbrtl(x)); show("hypotl", hypotl(x, y));
        show("fmodl", fmodl(x, y)); show("remaindl", remainderl(x, y)); show("floorl", floorl(x)); show("ceill", ceill(x)); show("truncl", truncl(x)); show("roundl", roundl(x)); show("rintl", rintl(x)); show("nearbyl", nearbyintl(x));
        if (fabsl(x) < 1e18L) printf("   lrintl %ld llrintl %lld lroundl %ld llroundl %lld\n", lrintl(x), llrintl(x), lroundl(x), llroundl(x));
        int e = 0; show("frexpl", frexpl(x, &e)); printf("   e %d ilogbl %d\n", e, ilogbl(x)); show("ldexpl", ldexpl(x, 7)); show("scalbnl", scalbnl(x, -9)); show("logbl", logbl(x));
        long double ip = 0; show("modfl", modfl(x, &ip)); show("modfl.i", ip); show("fabsl", fabsl(x)); show("copysignl", copysignl(x, y)); show("nextaftl", nextafterl(x, y)); show("nexttowd", (long double)nexttoward((double)x, y));
        show("fdiml", fdiml(x, y)); show("fmaxl", fmaxl(x, y)); show("fminl", fminl(x, y)); show("fmal", fmal(x, y, 1.5L));
        show("erfl", erfl(x)); show("erfcl", erfcl(x)); show("lgammal", lgammal(fabsl(x) > 1e5 ? 100.5L : x)); show("tgammal", tgammal(fabsl(x) > 1000 ? 20.5L : x));
        show("sinhl", sinhl(x > 11000 ? 11000 : x)); show("coshl", coshl(x > 11000 ? 11000 : x)); show("tanhl", tanhl(x)); show("asinhl", asinhl(x)); show("acoshl", acoshl(fabsl(x) + 1)); show("atanhl", atanhl(x > 1 || x < -1 ? 1 / x : x / 2));
        printf("   class %d %d %d %d %d | %d %d %d %d %d %d\n", fpclassify(x), isnan(x), isinf(x), isfinite(x), signbit(x) != 0, isless(x, y), isgreater(x, y), islessequal(x, y), isgreaterequal(x, y), islessgreater(x, y), isunordered(x, y));
        printf("   d: %.17g %.17g %.17g %.17g %.17g %.17g\n", sin((double)x), exp((double)(x > 700 ? 700 : x)), pow(fabs((double)x), 0.3), fmod((double)x, 0.7), tgamma((double)(fabsl(x) > 100 ? 5.5L : x)), cbrt((double)x));
        printf("   f: %.9g %.9g %.9g\n", (double)sinf((float)x), (double)expf((float)(x > 80 ? 80 : x)), (double)powf(fabsf((float)x), 0.3f));
    }
    printf("%.0Lf %.50Lf %#.3La %+Lg %020.5Lf %-20Le|\n", 1e30L, 1.0L / 3, 1.0L, 2.5L, -3.25L, 6.02214076e23L);
    printf("%g %.15g %e %a %.0f %5.2f %G\n", 0.1, 1.0 / 3, 6.02214076e23, 1.0, 0.5, 3.14159, 1e-10);
    printf("LDBL %d %d %d %Lg %Lg %Lg\n", LDBL_MANT_DIG, LDBL_MAX_EXP, LDBL_DIG, LDBL_MAX, LDBL_MIN, LDBL_EPSILON);
    printf("acc %llu\n", acc);
    return 0;
}
