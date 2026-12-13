long double g = 1.5L;
static const long double h = 2.25L;
struct S { int a; long double x; };
long double b1(void) { return h + 0x1p-3f; }
long double b2(void) { return 0x1p-3f + h; }
long double b3(void) { g += 1.0; return g; }
long double b4(struct S* p) { p->x += 0.5f; return p->x; }
long double b5(struct S* p) { p->x = p->x * 3; return p->x; }
int b6(void) { return h > 1.0; }
int b7(void) { return 1.0 < h; }
long double b8(long double* q, int i) { q[i] -= 2; return q[i] * 0.5; }
long double b9(void) { return h * g; }
long double b10(void) { long double t = h; return t - 1; }
long double b11(void) { g = 0.5; return g; }
long double b12(struct S* p, double d) { p->x = d; p->x -= d * 4; return p->x; }
