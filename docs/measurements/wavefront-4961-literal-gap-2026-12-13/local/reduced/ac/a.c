static const long double pio2_hi = 1.57079632679489661926132;
static const long double pio2_lo = -2.50827880633416601173e-20L;
long double a1(long double x) { return 0/(x-x); }
long double a2(void) { return 2*pio2_hi + 0x1p-120f; }
long double a3(void) { return pio2_hi + 0x1p-120f; }
long double a4(long double x) { return pio2_hi - (x*x*x - pio2_lo + x); }
long double a5(long double x) { if (x == 1) return 0; return -1; }
