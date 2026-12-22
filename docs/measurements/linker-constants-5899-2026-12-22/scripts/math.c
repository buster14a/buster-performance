#include <math.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <locale.h>
#include <stdlib.h>
typedef double (*F)(double); typedef float (*G)(float); typedef long double (*H)(long double);
static const struct { const char* n; F f; G g; H h; } T[] = {
#define X(NAME) { #NAME, NAME, NAME##f, NAME##l },
X(sin) X(cos) X(tan) X(asin) X(acos) X(atan) X(sinh) X(cosh) X(tanh) X(asinh) X(acosh) X(atanh) X(exp) X(exp2) X(exp10) X(expm1) X(log) X(log2) X(log10) X(log1p) X(sqrt) X(cbrt) X(erf) X(erfc) X(tgamma) X(lgamma) X(j0) X(j1) X(y0) X(y1) X(floor) X(ceil) X(rint) X(trunc) X(round) X(nearbyint) X(fabs) X(logb)
};
int main(void)
{
    for (unsigned i = 0; i < sizeof(T) / sizeof(T[0]); i += 1)
    {
        unsigned long long a = 0, b = 0; long double c = 0;
        for (int k = -400; k < 400; k += 1)
        {
            const double x = k * 0.37 + 0.011; double y = T[i].f(x); float z = T[i].g((float)x); long double w = T[i].h(x); unsigned long long u = 0; unsigned v = 0;
            memcpy(&u, &y, 8); memcpy(&v, &z, 4); a = a * 31 + (y != y ? 7 : u); b = b * 31 + (z != z ? 7 : v); if (w == w && fabsl(w) < 1e100L) c += w;
        }
        printf("%s %016llx %016llx %.18Lg\n", T[i].n, a, b, c);
    }
    wchar_t w[200]; swprintf(w, 200, L"%ls|%d|%.17g|%a", L"wide text", 42, pow(3.7, 11.3), 0.1); printf("%ls %.20g %.10Lf\n", w, strtod("1.2345678901234567e-300", 0), strtold("3.14159265358979323846", 0));
    return 0;
}
