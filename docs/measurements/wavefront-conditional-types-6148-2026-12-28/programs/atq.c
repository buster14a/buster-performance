#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef struct { int a, b; } S8; typedef struct { long a, b; } S16; typedef struct { int a, b, c; } S12;
typedef _Atomic(int *) AP; typedef _Atomic(double *) ADP; typedef _Atomic S8 AS8; typedef _Atomic S16 AS16; typedef _Atomic S12 AS12;
typedef _Atomic __int128 AI; typedef _Atomic long double AL; typedef _Atomic(AP *) APP;
#define F __attribute__((noinline))
#ifdef __clang__
#define ADD(p, n) ({ AP *p_ = (p); int *n_ = *p_ + (n); *p_ = n_; n_; })
#else
#define ADD(p, n) (*(p) += (n))
#endif
/* pointers to atomic pointers */
F int *f1(int c, AP *x, AP *y) { return (*(c ? x : y))++; }
F int *f2(int c, AP *x) { return ++*(c ? x : (void *)0); }
F int *f3(int c, AP *x) { return ADD(c ? 0 : x, 3); }
F void f4(int c, AP *x, AP *y, int *v) { *(c ? x : y) = v; }
F int *f5(int c, AP *x, volatile AP *y) { return (*(c ? x : y))--; }
F int *f6(AP *x, AP *y) { return ADD(x ?: y, -1); }
F int *f7(int c, AP *x, AP *y) { return *(c ? x + 1 : y); }
F int f8(int c, AP *x, AP *y) { return **(c ? x : y); }
F long f9(int c, AP *x, AP *y) { return (char *)((c ? x : y) + 1) - (char *)(c ? x : y); }
/* values of atomic pointers as arms */
F long g1(int c, AP *x, AP *y) { int *r = c ? *x : *y; return *(r + 1); }
F long g2(int c, AP *x) { return *((c ? *x : (void *)0) + 1); }
F long g3(int c, AP *x, void *v) { return (char *)((c ? *x : v) + 1) - (char *)(c ? *x : v); }
F long g4(int c, AP *x, const int *v) { return *((c ? *x : v) + 1); }
F long g5(int c, AP *x) { return sizeof *(c ? *x : (void *)0) * 100 + sizeof(c ? *x : (void *)0); }
F double g6(int c, ADP *x, double *y) { return (c ? *x : y)[1]; }
/* deeper */
F int *h1(int c, APP *x, APP *y) { return (**(c ? x : y))++; }
F AP *h2(int c, APP *x, APP *y) { return (*(c ? x : y))++; }
F int *h3(int c, AP (*x)[2], AP (*y)[2]) { return (*(c ? x : y))[1]++; }
struct M { char k; AP p; AS16 s; AI i; };
F int *h4(int c, struct M *x, struct M *y) { return (c ? x : y)->p++; }
F int *h5(int c, struct M *x, struct M *y) { return (*(c ? &x->p : &y->p))++; }
F S16 h6(int c, struct M *x, struct M *y) { return *(c ? &x->s : &y->s); }
/* structs and 16 byte types */
F S8 i1(int c, AS8 *x, AS8 *y) { return *(c ? x : y); }
F void i2(int c, AS8 *x, AS8 *y, S8 v) { *(c ? x : y) = v; }
F S16 i3(int c, AS16 *x) { return *(c ? x : (void *)0); }
F void i4(int c, AS16 *x, AS16 *y, S16 v) { *(c ? x : y) = v; }
F S12 i5(int c, AS12 *x, AS12 *y) { return *(c ? x : y); }
F __int128 i6(int c, AI *x, AI *y) { return (*(c ? x : y))++; }
F __int128 i7(int c, AI *x) { return *(c ? (void *)0 : x) += 5; }
F long double i8(int c, AL *x, AL *y) { return *(c ? x : y) += 1; }
F long i9(int c, AS16 *x, AS16 *y) { return (char *)((c ? x : y) + 1) - (char *)(c ? x : y); }
/* & and __typeof__ */
F int *j1(int c, AP *x, AP *y) { AP *p = &*(c ? x : y); return (*p)++; }
F int *j2(int c, AP *x, AP *y) { __typeof__(c ? x : y) p = c ? x : y; return (*p)++; }
F int *j3(int c, AP *x, AP *y) { __auto_type p = c ? x : y; return ++*p; }
F int *j4(int c, AP *x) { AP z = *x; return (*(c ? &z : x))++; }
/* taken and not taken in constant conditions */
F int *k1(AP *x, AP *y) { return (*(1 ? x : y))++; }
F int *k2(AP *x) { return (*(0 ? (void *)0 : x))++; }
F int *k3(int c, AP *x, AP *y, AP *z) { return (*(c ? x : c + 1 ? y : z))++; }
int A[64]; double D[4] = { 1.5, 2.5, 3.5, 4.5 };
#define P(n, e) printf(n " %ld\n", (long)(e))
int main(void)
{
    for (int i = 0; i < 64; i++) A[i] = i * 7;
    for (int c = 0; c < 2; c++)
    {
        AP a[3] = { A + 5, A + 6, A + 7 }, b[3] = { A + 25, A + 26, A + 27 }; ADP d = D; APP pa = a, pb = b;
#define ST printf("   %ld %ld %ld %ld %ld %ld %ld %ld\n", (long)(a[0] - A), (long)(a[1] - A), (long)(a[2] - A), (long)(b[0] - A), (long)(b[1] - A), (long)(b[2] - A), (long)((AP *)pa - a), (long)((AP *)pb - b))
        P("f1", f1(c, a, b) - A); ST; P("f2", f2(1, a) - A); ST; P("f3", f3(0, a) - A); ST; f4(c, a, b, A + 40 + c); ST;
        P("f5", f5(c, a, b) - A); ST; P("f6", f6(c ? a : 0, b) - A); ST; P("f7", f7(c, a, b) - A); P("f8", f8(c, a, b)); P("f9", f9(c, a, b));
        P("g1", g1(c, a, b)); P("g2", g2(1, a)); P("g3", g3(c, a, A)); P("g4", g4(c, a, A + 9)); P("g5", g5(c, a)); P("g6", g6(c, &d, D + 2) * 10);
        P("h1", h1(c, &pa, &pb) - A); ST; P("h2", c ? h2(c, &pa, &pb) - a : h2(c, &pa, &pb) - b); ST; P("h3", h3(c, (AP (*)[2])a, (AP (*)[2])b) - A); ST;
        struct M m = { .k = 1, .p = A + 11, .i = 9 }, n = { .k = 2, .p = A + 12, .i = 10 }; m.s = (S16){ 3, 4 }; n.s = (S16){ 5, 6 };
        P("h4", h4(c, &m, &n) - A); P("h5", h5(c, &m, &n) - A); P("  ", (m.p - A) * 100 + (n.p - A)); S16 r = h6(c, &m, &n); P("h6", r.a * 10 + r.b);
        AS8 s = (S8){ 1, 2 }, t = (S8){ 3, 4 }; S8 u = i1(c, &s, &t); P("i1", u.a * 10 + u.b); i2(c, &s, &t, (S8){ 7, 8 }); S8 sv = s, tv = t; P("i2", sv.a * 1000 + sv.b * 100 + tv.a * 10 + tv.b);
        AS16 v = (S16){ 1, 2 }, w = (S16){ 3, 4 }; r = i3(1, &v); P("i3", r.a * 10 + r.b); i4(c, &v, &w, (S16){ 5, 6 }); S16 vv = v, wv = w; P("i4", vv.a * 1000 + vv.b * 100 + wv.a * 10 + wv.b);
        AS12 x = (S12){ 1, 2, 3 }, y = (S12){ 4, 5, 6 }; S12 z = i5(c, &x, &y); P("i5", z.a * 100 + z.b * 10 + z.c);
        AI o = ((__int128)1 << 64) - 1, q = ((__int128)5 << 64) - 1; __int128 e = i6(c, &o, &q); P("i6", (e >> 64) * 1000 + (long)(o >> 64) * 10 + (long)(q >> 64)); e = i7(0, &o); P("i7", (long)(e >> 64) * 100 + (long)e);
        AL l = 1.5L, k = 2.5L; P("i8", i8(c, &l, &k) * 10); P("  ", l * 100 + k * 10); P("i9", i9(c, &v, &w));
        P("j1", j1(c, a, b) - A); P("j2", j2(c, a, b) - A); P("j3", j3(c, a, b) - A); P("j4", j4(c, a) - A); ST;
        P("k1", k1(a, b) - A); P("k2", k2(a) - A); P("k3", k3(c, a, b, a + 1) - A); P("k3", k3(-1 + c, a, b, a + 1) - A); ST;
    }
}
