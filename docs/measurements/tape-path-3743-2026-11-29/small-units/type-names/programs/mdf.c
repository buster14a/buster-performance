/* musl's double and float library, and the other units the tape path newly writes, called over a set of arguments:
   the same program linked against a libc of the path's objects and against one clang built must print the same. */
#define _GNU_SOURCE
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>
#include <iconv.h>
#include <crypt.h>
#include <locale.h>
static const double args[] = { 0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 2.0, 3.0, 10.0, 0.1, 1e-10, 1e10, 1e-300, 1e300, 0.7853981633974483, 1.5707963267948966, 3.141592653589793,
                               -3.141592653589793, 100.5, -100.5, 709.0, -745.0, 1e-320, 123456.789, 0.9999999999999999, 1.0000000000000002, 37.0, -37.25, 0x1p-1022, 0x1p1023 };
static const float fargs[] = { 0.0f, -0.0f, 1.0f, -1.0f, 0.5f, -0.5f, 2.0f, 3.0f, 10.0f, 0.1f, 1e-10f, 1e10f, 1e-37f, 1e37f, 0.7853982f, 1.5707964f, 3.1415927f, -3.1415927f, 100.5f,
                               -100.5f, 88.0f, -103.0f, 1e-44f, 123456.79f, 0.99999994f, 1.0000001f, 37.0f, -37.25f };
static uint64_t bits(double d) { uint64_t u; memcpy(&u, &d, 8); return d != d ? 0x7ff8000000000000ull : u; }
static uint32_t fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return f != f ? 0x7fc00000u : u; }
#define ONE(f) for (unsigned i = 0; i < sizeof(args) / sizeof(args[0]); i++) printf(#f " %a %016llx\n", args[i], (unsigned long long)bits(f(args[i])));
#define ONEF(f) for (unsigned i = 0; i < sizeof(fargs) / sizeof(fargs[0]); i++) printf(#f " %a %08x\n", (double)fargs[i], fbits(f(fargs[i])));
#define TWO(f) for (unsigned i = 0; i < sizeof(args) / sizeof(args[0]); i++) for (unsigned j = 0; j < sizeof(args) / sizeof(args[0]); j += 3) printf(#f " %a %a %016llx\n", args[i], args[j], (unsigned long long)bits(f(args[i], args[j])));
#define TWOF(f) for (unsigned i = 0; i < sizeof(fargs) / sizeof(fargs[0]); i++) for (unsigned j = 0; j < sizeof(fargs) / sizeof(fargs[0]); j += 3) printf(#f " %a %a %08x\n", (double)fargs[i], (double)fargs[j], fbits(f(fargs[i], fargs[j])));
int main(void)
{
    ONE(acos) ONE(asin) ONE(atan) ONE(cos) ONE(erf) ONE(erfc) ONE(exp) ONE(exp2) ONE(j0) ONE(j1) ONE(y0) ONE(y1) ONE(log) ONE(log2) ONE(sin) ONE(sqrt) ONE(tan) ONE(cosh) ONE(sinh) ONE(tanh)
    ONE(log10) ONE(log1p) ONE(expm1) ONE(cbrt) ONE(lgamma) ONE(tgamma) ONE(asinh) ONE(acosh) ONE(atanh) ONE(ceil) ONE(floor) ONE(trunc) ONE(round) ONE(rint) ONE(fabs)
    ONEF(acosf) ONEF(asinf) ONEF(atanf) ONEF(cosf) ONEF(erff) ONEF(expf) ONEF(exp2f) ONEF(j0f) ONEF(j1f) ONEF(logf) ONEF(log2f) ONEF(sinf) ONEF(sqrtf) ONEF(tanf) ONEF(coshf) ONEF(sinhf)
    ONEF(tanhf) ONEF(log10f) ONEF(log1pf) ONEF(expm1f) ONEF(cbrtf) ONEF(ceilf) ONEF(floorf) ONEF(fabsf)
    TWO(atan2) TWO(pow) TWO(fmod) TWO(hypot) TWO(nextafter) TWO(fmax) TWO(copysign) TWO(remainder)
    TWOF(atan2f) TWOF(powf) TWOF(fmodf) TWOF(hypotf) TWOF(nextafterf)
    for (unsigned i = 0; i < sizeof(args) / sizeof(args[0]); i++)
    {
        double s, c; float sf, cf;
        sincos(args[i], &s, &c); sincosf((float)args[i], &sf, &cf);
        printf("sincos %a %016llx %016llx %08x %08x\n", args[i], (unsigned long long)bits(s), (unsigned long long)bits(c), fbits(sf), fbits(cf));
        for (int n = -2; n < 5; n += 2) printf("jn %d %a %016llx %08x %016llx\n", n, args[i], (unsigned long long)bits(jn(n, args[i])), fbits(jnf(n, (float)args[i])), (unsigned long long)bits(ldexp(args[i], n * 7)));
        int e; double ip;
        printf("frexp %a %016llx %d %016llx %016llx %ld %lld\n", args[i], (unsigned long long)bits(frexp(args[i], &e)), e, (unsigned long long)bits(modf(args[i], &ip)), (unsigned long long)bits(ip),
               fabs(args[i]) < 1e15 ? lrint(args[i]) : 0L, fabs(args[i]) < 1e15 ? llround(args[i]) : 0LL);
    }
    /* stdio's scanf and the wide printf, the multibyte conversions, iconv and crypt's Blowfish. */
    int a = 0; unsigned b = 0; double d = 0; float f = 0; char word[32] = { 0 }; long long ll = 0; char ch = 0;
    int n = sscanf("  -42 0x1F 3.25e2 -0.5 tape 123456789012 ! tail", "%d %x %lf %f %31s %lld %c", &a, &b, &d, &f, word, &ll, &ch);
    printf("sscanf %d: %d %u %a %a %s %lld %c\n", n, a, b, d, (double)f, word, ll, ch);
    wchar_t wide[64];
    int w = swprintf(wide, 64, L"%d|%5.2f|%ls|%x|%c", -7, 3.14159, L"wide", 255u, 'z');
    char narrow[128];
    size_t m = wcstombs(narrow, wide, sizeof(narrow));
    printf("swprintf %d wcstombs %zu: %s\n", w, m, narrow);
    const wchar_t* source = L"grüße 世界";
    m = wcstombs(narrow, source, sizeof(narrow));
    printf("wcstombs in the C locale %ld\n", (long)m);
    setlocale(LC_CTYPE, "C.UTF-8");
    m = wcstombs(narrow, source, sizeof(narrow));
    printf("wcstombs %ld:", (long)m);
    for (size_t i = 0; m != (size_t)-1 && i < m; i++) printf(" %02x", (unsigned char)narrow[i]);
    printf("\n");
    iconv_t cd = iconv_open("UTF-16LE", "UTF-8");
    char in[] = "caf\xc3\xa9 \xe2\x82\xac \xf0\x9f\x98\x80", out[64];
    char* ip = in; char* op = out; size_t il = strlen(in), ol = sizeof(out);
    size_t r = iconv(cd, &ip, &il, &op, &ol);
    printf("iconv %zu left %zu wrote %zu:", r, il, sizeof(out) - ol);
    for (size_t i = 0; i < sizeof(out) - ol; i++) printf(" %02x", (unsigned char)out[i]);
    printf("\n");
    iconv_close(cd);
    printf("crypt %s\n", crypt("tape path", "$2b$04$abcdefghijklmnopqrstuu"));
    FILE* file = tmpfile();
    for (int i = 0; i < 300; i++) putc_unlocked('a' + i % 26, file);
    rewind(file);
    long total = 0; int c;
    while ((c = getc_unlocked(file)) != EOF) total = total * 31 + c;
    printf("unlocked %ld\n", total);
    return 0;
}
