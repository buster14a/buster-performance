volatile int *get(void);
volatile int gg; volatile int ga[4]; struct S { volatile int v; volatile int *p; int n; }; struct S gs;
int x1(volatile int *x, volatile int *y) { int a = *(1 ? x : y); return *(1 ? x : y); }
int x2(volatile int *x) { int a = *x; return *x; }
int x3(void) { int a = *get(); return 1; }
int x4(int *x) { int a = *(volatile int *)x; return *x; }
int x5(void) { int a = *(1 ? &gg : &gg); return 1; }
int x6(int c) { int a = (c ? ga : &gg)[1]; return 1; }
int x7(int c, struct S *s, struct S *t) { int a = (c ? s : t)->v; return 1; }
int x8(int c, struct S *s, struct S *t) { int a = *(c ? s : t)->p; return 1; }
int x9(int c, volatile struct S *s, struct S *t) { int a = (c ? s : t)->n; return 1; }
int xa(int c, struct S *s, volatile struct S *t) { int a = (c ? s : t)->n; return 1; }
int xb(int c, int *s, volatile int *t) { int a = *(c ? s : t); return 1; }
int xc(volatile int *x) { int a = *(x ?: x); return 1; }
int xd(volatile int *x, volatile int *y) { int a = *(0, x); return 1; }
int xe(volatile int *x, volatile int *y) { int a = *({ x; }); return 1; }
int xf(volatile int *x, volatile int *y) { volatile int *z; int a = *(z = x); return 1; }
int xg(volatile int *x) { int a = *(x + 1); int b = x[2]; int d = *x++; int e = *++x; return 1; }
int xh(int c, volatile int *x) { int a = *(c ? x : (void *)0); return 1; }
int xi(int c, volatile int *x) { int a = *(c ? x : 0); return 1; }
int xj(int c, volatile int *x) { int a = *(c ? (void *)0 : x); return 1; }
int xk(int c, volatile int **x, volatile int **y) { int a = **(c ? y : x); return 1; }
int xl(int c, volatile int (*x)[3], volatile int (*y)[3]) { int a = (*(c ? y : x))[1]; return 1; }
int xm(int c, struct S s, struct S t) { int a = (c ? s : t).v; return 1; }
volatile int *fa(int); volatile int *fb(int);
int xn(int c) { int a = *(c ? fa : fb)(1); return 1; }
int xo(int c, volatile int *(*p)(int)) { int a = *(c ? fa : p)(1); return 1; }
int xp(int c, int *q) { int a = *(c ? ga : q); return 1; }
int xq(int c, int *q) { int a = (c ? q : ga)[2]; return 1; }
int xr(int c, volatile struct S *s, struct S *t) { (c ? s : t)->n = 1; (c ? s : t)->n = 2; return 1; }
int xs(int c, struct S *s, volatile struct S *t) { (1 ? s : t)->n = 1; (1 ? s : t)->n = 2; return 1; }
int xt(const int *s, volatile int *t) { int a = *(1 ? s : t); return *(1 ? s : t); }
int xu(int d, int c, int *s, int *t, volatile int *u) { int a = *(d ? c ? s : t : u); return 1; }
int xv(int d, int c, int *s, int *t, volatile int *u) { int a = *(d ? u : c ? s : t); return 1; }
int xw(int c, volatile int *s, void *t) { int a = *(int *)(c ? s : t); return 1; }
int xx(int c, volatile int *s, void *t) { *(c ? s : t); return 1; }
