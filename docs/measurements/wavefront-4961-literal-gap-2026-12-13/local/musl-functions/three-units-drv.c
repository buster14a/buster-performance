#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
float my_erff(float) __asm__("erff");
float my_erfcf(float) __asm__("erfcf");
long double my_sinl(long double) __asm__("sinl");
long double my_tanl(long double) __asm__("tanl");
static void pl(const char* n, long double x, long double v) { unsigned char b[16] = {0}, a[16] = {0}; memcpy(b, &v, 10); memcpy(a, &x, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", a[i]); printf(" -> "); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); }
static void pf(const char* n, float x, float v) { unsigned u, w; memcpy(&u, &x, 4); memcpy(&w, &v, 4); printf("%s %08x -> %08x\n", n, u, w); }
int main(void) {
  static const long double fixed[] = { 0.0L, -0.0L, 1e-4940L, 1e-4000L, 1e-300L, 0x1p-40L, 0x1p-33L, 0x1p-32L, 1e-10L, 1e-5L, 0.25L, 0.5L, 0.7853981633974483096L, 0.78539816339744830962L, 0.8L, 1.0L, 1.5L, 1.5707963267948966192L, 2.0L, 3.0L, 3.14159265358979323846L, 4.0L, 10.0L, 100.0L, 1e5L, 1e10L, 1e20L, 1e300L, 1e4000L, 1.18973149535723176502e+4932L, INFINITY, NAN };
  for (unsigned i = 0; i < sizeof fixed / sizeof fixed[0]; i++) for (int sg = 0; sg < 2; sg++) { long double x = sg ? -fixed[i] : fixed[i]; pl("sinl", x, my_sinl(x)); pl("tanl", x, my_tanl(x)); }
  srand(4961);
  for (int i = 0; i < 20000; i++) {
    long double m = (long double)rand() / RAND_MAX; int e = rand() % 160 - 120; long double x = ldexpl(m, e) * ((rand() & 1) ? -1 : 1);
    pl("sinl", x, my_sinl(x)); pl("tanl", x, my_tanl(x));
  }
  for (int i = 0; i < 20000; i++) {
    float x = (float)((double)rand() / RAND_MAX * 24.0 - 12.0); if (i % 7 == 0) x = ldexpf(x, -(rand() % 140));
    pf("erff", x, my_erff(x)); pf("erfcf", x, my_erfcf(x));
  }
  static const float ff[] = { 0.0f, -0.0f, 1e-30f, 0x1p-14f, 0x1p-28f, 0.84375f, 1.25f, 2.857143f, 6.0f, 9.0f, 10.0f, 28.0f, INFINITY, NAN };
  for (unsigned i = 0; i < sizeof ff / sizeof ff[0]; i++) for (int sg = 0; sg < 2; sg++) { float x = sg ? -ff[i] : ff[i]; pf("erff", x, my_erff(x)); pf("erfcf", x, my_erfcf(x)); }
  return 0;
}
