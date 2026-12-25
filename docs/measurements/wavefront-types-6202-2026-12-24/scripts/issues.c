int printf(const char *, ...);
#define N __attribute__((noinline))
#define P(e) printf("%s: %lx\n", #e, (long)(e))
// 6148
struct S { int a, b; };
N int load(int c, int *ip) { return *(c ? (void *)0 : ip); }
N int member(int c, struct S *s) { return (c ? (void *)0 : s)->b; }
N int store(int c, int *ip) { *(c ? (void *)0 : ip) = 0x55667788; return *ip; }
N int step(int c, int *ip, void *vp) { return (char *)((c ? ip : vp) + 1) - (char *)(c ? ip : vp); }
N int row(int c, char *(*r)[5]) { return (char *)((c ? r : (void *)0) + 1) - (char *)(c ? r : (void *)0); }
int c, *ip; long *lp;
int s1 = _Generic(c ? ip : lp, int *: 1, void *: 2, default: 3);
int s2 = sizeof(*(c ? ip : lp));
// 6153
typedef int U1 __attribute__((aligned(1))); struct M1 { char c; U1 x; };
typedef int U2 __attribute__((aligned(2))); struct M2 { char c; U2 x; };
typedef long U3 __attribute__((aligned(4))); struct M3 { int c; U3 x; };
typedef struct { int a; } U4 __attribute__((aligned(1))); struct M4 { char c; U4 x; };
typedef int T6 __attribute__((aligned(64))); typedef int T6; int s3 = _Alignof(T6);
typedef int T7 __attribute__((aligned(64))); extern T7 *p7; int s4 = _Alignof(*p7);
typedef int T8; typedef int T8 __attribute__((aligned(1))); int s5 = _Alignof(T8);
char buf[8] = { 9, 1, 0, 0, 0, 7, 7, 7 };
N int rd(char *b) { return ((struct M1 *)b)->x; }
// 6156
enum A { X }; enum B { Y }; extern enum A a;
int g1 = _Generic(&a, enum B *: 1, default: 2);
extern int (*pa)[]; int g2 = _Generic(pa, int (*)[3]: 1, default: 2);
extern int (*pf)(); int g3 = _Generic(pf, int (*)(int): 1, default: 2);
int g4 = _Generic(&a, unsigned *: 1, default: 2);
int xf(); int g5 = _Generic(&xf, int (*)(): 1, default: 2);
extern int (*xa)[]; int g6 = _Generic(&xa, int (**)[]: 1, default: 2);
N int vl(int n) { int (*p)[n] = 0; int (*q)[3] = 0; return _Generic(p, int (*)[3]: 1, default: 2) * 100 + _Generic(p, int (*)[]: 1, default: 2) * 10 + _Generic(q, int (*)[]: 1, default: 2); }
// 6157
extern void *vp; int v1 = _Generic(&*vp, void *: 1, char *: 2, default: 3); int v2 = _Generic(&vp[1], void *: 1, char *: 2, default: 3);
N int cp(int c, int (*fp)(int), int x) { return (c ? fp : (void *)0)(x); }
N int inc(int x) { return x + 1; }
// 6160
extern int *_Atomic ap; int at1 = _Generic(&ap, int **: 1, default: 2); int at2 = _Generic(ap, int *_Atomic: 1, default: 2);
// 6165
extern double d; extern _Complex float z; extern long double ld; extern _Complex double zd;
int cx1 = sizeof(c ? d : z), cx2 = sizeof(c ? ld : zd), cx3 = _Generic(c ? z : zd, _Complex double: 1, default: 2);
// 6169
N int fstep(int (*fp)(int)) { return (char *)(fp + 1) - (char *)fp; }
double dd(void) { return 3; } int ai(int x) { return x; }
N long f1(long k) { return (long)(dd + k); } N long f2(int k) { return (long)(ai + k); }
// 6177
struct E {}; struct E ae[4]; N long ge(int i) { return (char *)&ae[i] - (char *)ae; }
static struct { struct E m[2]; int x; } w; N long gw(void) { return (char *)&w.m[1] - (char *)&w; }
// 6193
typedef long long V __attribute__((vector_size(16))); typedef long long UU __attribute__((vector_size(16), aligned(1))); extern UU u; typedef V W __attribute__((aligned(1))); extern W wv;
int ve1 = _Generic(u, V: 1, default: 2), ve2 = _Generic(&u, V *: 1, default: 2), ve3 = _Generic(wv, V: 1, default: 2);
// 6225
enum EE; struct SS { enum EE *m; }; enum EE { EA = 1L << 40, EB }; enum EE ev = EB;
enum EF; extern enum EF *ef; enum EF { EFA }; int en = _Generic(ef, unsigned *: 1, default: 2);
int main(void)
{
    int v = 0x01020304; struct S s = { 5, 6 };
    P(load(0, &v)); P(member(0, &s)); P(store(0, &v)); P(step(1, &v, &v)); P(row(1, (void *)&v)); P(s1); P(s2);
    P(sizeof(struct M1)); P(__builtin_offsetof(struct M1, x)); P(sizeof(struct M2)); P(sizeof(struct M3)); P(sizeof(struct M4)); P(_Alignof(U1)); P(s3); P(s4); P(s5); P(rd(buf));
    P(g1); P(g2); P(g3); P(g4); P(g5); P(g6); P(vl(3)); P(v1); P(v2); P(cp(1, inc, 4)); P(at1); P(at2); P(cx1); P(cx2); P(cx3);
    P(fstep(inc)); P(f1(0) == (long)dd); P(f2(0) == (long)ai); P(f1(3) - (long)dd); P(ge(3)); P(gw()); P(ve1); P(ve2); P(ve3); P(en);
    struct SS ss = { &ev }; P(*ss.m); P(sizeof(*ss.m));
    return 0;
}
