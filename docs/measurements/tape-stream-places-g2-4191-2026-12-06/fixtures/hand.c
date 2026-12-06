int g_c;
int arr_c[8];
struct S_c { int a; int b; long c; };
struct S_c gs_c;
extern int f_c(int);
extern long fl_c(long);
int c1_c(int a) { return (f_c(a), g_c); }
int c2_c(int a, int b) { return (g_c = a, b); }
int c3_c(int a, int i) { return (f_c(a), arr_c[i]); }
int *c4_c(int a, int *p, int *q) { return (*p = a, q); }
int c5_c(int a, int b) { return (f_c(a), g_c = b, a + b); }
long c6_c(int a, long b) { return (f_c(a), b) + 1; }
long c7_c(int a, int b) { return (f_c(a), b); }
int c8_c(int a, int b) { int x; x = (g_c = a, b); return x; }
int c9_c(int a, struct S_c *s) { return (s->a = a, s->b); }
int c10_c(int a, int *p) { return (++*p, *p + a); }
int c11_c(int a, int b) { for (a = 0, b = 1; a < 10; a++, b += 2) g_c += b; return b; }
int c12_c(int *p, int n) { int s = 0; for (int i = 0, j = n; i < j; i++, j--) s += p[i] - p[j]; return s; }
int c13_c(int a, int b) { if ((f_c(a), b)) return 1; return 2; }
int c14_c(int a, int b) { return (f_c(a), b) ? a : b; }
int c15_c(int a, int b, int c) { return (f_c(a), b) && c; }
long c16_c(int a, int b, int c) { return (long)(f_c(a), b || c); }
int c17_c(int a) { while ((a = f_c(a)), a > 3) g_c++; return a; }
int c18_c(int a, int b) { return a ? (f_c(b), b) : (g_c = b, a); }
void c19_c(int a) { gs_c.c = (f_c(a), gs_c.a); }
long c20_c(long a) { return (fl_c(a), a) * 2; }
