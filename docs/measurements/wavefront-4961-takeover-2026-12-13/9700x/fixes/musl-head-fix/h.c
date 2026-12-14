#include <stdio.h>
#include <string.h>
long double fmaxl(long double, long double); long double fminl(long double, long double); long double fdiml(long double, long double);
long double truncl(long double); long double modfl(long double, long double*); long double atan2l(long double, long double);
long double atanl(long double); long double asinhl(long double); long double atanhl(long double);
float erff(float); float exp10f(float); float hypotf(float, float); float scalbnf(float, int); double hypot(double, double);
double scalbn(double, int); float __math_uflowf(unsigned);
int main(int argc, char** argv)
{
    static const long double ld[] = { -3.75L, -0.5L, 0.0L, 0.25L, 2.5L, 1e30L, -1e-30L };
    static const float f[] = { -2.5f, -0.125f, 0.0f, 1e-7f, 0.75f, 3.0f, 38.0f };
    setvbuf(stdout, NULL, _IONBF, 0);
    const char* fn = argc > 1 ? argv[1] : "";
    for (int i = 0; i < 7; i++)
    {
        long double ip = 0;
        if (!strcmp(fn, "fmaxl")) printf("%La\n", fmaxl(ld[i], 0.5L));
        if (!strcmp(fn, "fminl")) printf("%La\n", fminl(ld[i], 0.5L));
        if (!strcmp(fn, "fdiml")) printf("%La\n", fdiml(ld[i], -1.0L));
        if (!strcmp(fn, "truncl")) printf("%La\n", truncl(ld[i]));
        if (!strcmp(fn, "modfl")) { const long double fr = modfl(ld[i], &ip); printf("%La %La\n", fr, ip); }
        if (!strcmp(fn, "atan2l")) printf("%La\n", atan2l(ld[i], 2.0L));
        if (!strcmp(fn, "atanl")) printf("%La\n", atanl(ld[i]));
        if (!strcmp(fn, "asinhl")) printf("%La\n", asinhl(ld[i]));
        if (!strcmp(fn, "atanhl")) printf("%La\n", atanhl(ld[i] / 8.0L));
        if (!strcmp(fn, "erff")) printf("%a\n", (double)erff(f[i]));
        if (!strcmp(fn, "exp10f")) printf("%a\n", (double)exp10f(f[i]));
        if (!strcmp(fn, "hypotf")) printf("%a\n", (double)hypotf(f[i], 1e-30f));
        if (!strcmp(fn, "scalbnf")) printf("%a\n", (double)scalbnf(f[i], -130));
        if (!strcmp(fn, "hypot")) printf("%a\n", hypot(f[i], 1e-300));
        if (!strcmp(fn, "scalbn")) printf("%a\n", scalbn(f[i], -1060));
        if (!strcmp(fn, "uflowf")) printf("%a\n", (double)__math_uflowf((unsigned)i & 1u));
    }
    return 0;
}
