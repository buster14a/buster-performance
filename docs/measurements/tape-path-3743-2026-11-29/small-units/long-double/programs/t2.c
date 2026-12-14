#include <stdio.h>
#include <string.h>

typedef unsigned long long u64;
static void show(const char* what, long double x)
{
    unsigned char b[16];
    memset(b, 0, 16);
    memcpy(b, &x, 10);
    printf("%s:", what);
    for (int i = 9; i >= 0; i--) printf("%02x", b[i]);
    printf("\n");
}
long double tab[8] = { 0.5L, 1.L, .5L, 1e4000L, 0x1.8p0L, 1e-4940L, -0.0L, 3.14159265358979323846264338327950288L };
struct P { long double x, y; int n; };
struct Q { struct P p[3]; long double* q; };
long double add(long double a, long double b) { return a + b; }
long double mul(long double a, long double b) { return a * b; }
long double rfact(int n) { return n <= 1 ? 1.0L : n * rfact(n - 1); }
long double sumidx(int i, int j) { return tab[i] + tab[j] * tab[i ^ 1]; }
long double viaptr(struct Q* q, int i) { q->p[i].x += q->p[i - 1].y; q->p[i].y = q->p[i].x * *q->q; return q->p[i].y - q->p[i].n; }
long double statics(void) { static long double acc = 0.25L; acc = acc * 2 + 1; return acc; }
long double old();
long double old(long double a, int b) { return a * b; }
int conds(long double a)
{
    int r = 0;
    if (a) r |= 1;
    if (a > 1.5L) r |= 2;
    if (a > 1.5L && a < 10) r |= 4;
    if (!(a == 2) || a != a) r |= 8;
    while (a > 0.5L) { a /= 2; r += 16; }
    do { a = a * 3 + 1; r += 256; } while (a < 5);
    for (; a; a = 0) r += 4096;
    return r;
}
long double flagstore(long double a, long double b) { long double r = a < b; r += (a == b) + (a > b) * 2; return r; }
long double deep(long double* p, int* idx, long double (*f)(long double, long double))
{
    return p[idx[0]] * p[idx[1]] + f(p[idx[2]], p[idx[3]] - p[idx[0]]) / (p[idx[1]] + f(p[idx[2]] * 2, mul(p[idx[3]], p[idx[0]] + idx[1])));
}
int dead(long double x) { return (0 ? (int)add(x, 1) : 3) + (int)sizeof(x + 1) + (1 ? 4 : (int)mul(x, x)) + (int)sizeof(add(x, x)); }
long double tern(int c, long double a, int i, double d)
{
    long double r = c ? a : a + 1;
    r += c ? a : i;
    r += c ? a : d;
    r += (1 ? a : i) + (0 ? a : i) + (1 ? i : a) + (0 ? i : a);
    r += c > 1 ? (c > 2 ? a * 2 : a * 3) : (c > 0 ? a * 5 : a * 7);
    return r;
}
int generic(void) { long double l = 0; double d = 0; return _Generic(l, long double: 1, default: 0) + _Generic(l + d, long double: 2, default: 0) + _Generic(1.0L, long double: 4, double: 0) + _Generic(l * 2, long double: 8, default: 0); }
_Bool tobool(long double x) { return x; }
char tochar(long double x) { return (char)x; }
long double frombool(_Bool b, char c, unsigned char uc) { return (long double)b + c + uc; }
long double neg0(long double x) { return -x; }
u64 big(long double x) { return (u64)x; }
long double arr2[2][2] = { { 1, 2 }, { 3, 4 } };
long double trace(void) { return arr2[0][0] + arr2[1][1]; }
long double init_local(int n) { long double a[4] = { n, 2.5L }; struct P p = { 1.5L, n }; long double z = a[0] + a[1] + a[2] + a[3] + p.x + p.y + p.n; return z; }
void out(long double* r, long double v) { *r = v; }
long double chain(long double a) { long double b, c; b = c = a * 2; return b + c; }
long double comma(long double a) { return (a += 1, a * 2); }
long double addr(void) { long double x = 3; long double* p = &x; *p *= *p; return x; }
int cmpconst(void) { return (1.0L < 2.0L) + (2.0L <= 1) * 2 + (1.5L == 1.5) * 4 + (0.1L != 0.25) * 8 + !0.0L * 16 + !!1e-4940L * 32 + (1.0L && 0.0L) * 64 + (0.0L || 2.0L) * 128; }
long double folded = (1.0L + 2) * 3 - 4 / 8.0L + (long double)(int)2.9L + (double)1.1L + -(-2.5L) + (1.0L < 2.0L);
double fd = 1.1L; float ff = 1.1L; int fi = 2.9L; unsigned char fu = 250.5L; long double fl = 7; long double fx = 1.5f; long double fy = 2.25; _Bool fb = 0.1L;
int main(void)
{
    for (int i = 0; i < 8; i++) show("tab", tab[i]);
    show("rfact", rfact(20)); show("sumidx", sumidx(0, 7)); show("sumidx", sumidx(4, 2));
    long double m = 1.5L; struct Q q = { { { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 } }, &m };
    show("viaptr", viaptr(&q, 1)); show("viaptr", viaptr(&q, 2)); show("qx", q.p[2].x);
    show("statics", statics()); show("statics", statics());
    show("old", old(2.5L, 4));
    printf("conds %d %d %d %d\n", conds(0), conds(1), conds(2), conds(7.5L));
    show("flag", flagstore(1, 2)); show("flag", flagstore(2, 2)); show("flag", flagstore(3, 2));
    long double p[4] = { 1.5L, 2.5L, -3.5L, 4.25L }; int idx[4] = { 3, 1, 2, 0 };
    show("deep", deep(p, idx, add)); show("deep", deep(p, idx, mul));
    printf("dead %d generic %d cmpconst %d\n", dead(1), generic(), cmpconst());
    show("tern", tern(0, 1.5L, 3, 2.5)); show("tern", tern(1, 1.5L, 3, 2.5)); show("tern", tern(2, 1.5L, 3, 2.5)); show("tern", tern(3, 1.5L, 3, 2.5));
    printf("bool %d %d %d char %d\n", tobool(0), tobool(0.001L), tobool(-0.0L), tochar(-65.7L));
    show("frombool", frombool(1, -3, 200)); show("neg0", neg0(0)); show("neg0", neg0(-0.0L));
    printf("big %llu %llu %llu\n", big(1.8446744073709551615e19L), big(9223372036854775807.0L), big(0.99L));
    show("trace", trace()); show("init_local", init_local(3));
    long double o; out(&o, 6.5L); show("out", o); show("chain", chain(1.25L)); show("comma", comma(1)); show("addr", addr());
    show("folded", folded); show("fl", fl); show("fx", fx); show("fy", fy);
    printf("%a %a %d %d %d\n", fd, (double)ff, fi, fu, fb);
    return 0;
}
