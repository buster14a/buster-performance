volatile int gg; volatile int ga[4]; struct S { volatile int v; int n; }; struct S gs; volatile struct S vs; int plain;
volatile int *fa(int);
int y1(void) { int a = *&gg; return 1; }
int y2(void) { int a = *(&gg + 0); return 1; }
int y3(void) { int a = *&ga[1]; return 1; }
int y4(void) { int a = (&gs)->v; return 1; }
int y5(void) { int a = (&vs)->n; return 1; }
int y6(void) { int a = *&vs.n; return 1; }
int y7(void) { int a = (*&ga)[1]; return 1; }
int y8(void) { volatile int l = 1; int a = *&l; return 1; }
int y9(volatile int *p) { int a = *&*p; return 1; }
int ya(volatile int *p) { int a = *&p[2]; return 1; }
int yb(struct S *p) { int a = *&p->v; return 1; }
int yc(void) { int a = (&gg)[0]; return 1; }
int yd(void) { *&gg = 1; *&gg = 2; return 1; }
int ye(void) { int a = *(&fa)(1); return 1; }
int yf(void) { int a = *(*fa)(1); return 1; }
int yg(void) { int a = *(0, &gg); return 1; }
int yh(void) { int a = *fa(1); return 1; }
int yi(int c) { int a = *(c ? fa : (void *)0)(1); return 1; }
int yj(volatile int *const *p) { int a = **&*p; return 1; }
int yk(void) { int a = *(1 ? &ga[1] : (volatile int *)0); return 1; }
int yl(void) { int a = *(1 ? &gg : &plain); return 1; }
int ym(void) { int a = *(1 ? &gs.v : &gg); return 1; }
int yn(int i) { int a = *(1 ? &ga[i] : &gg); return 1; }
int yo(void) { __typeof__(&gg) p = &gg; int a = *p; return 1; }
int yp(void) { while (*&gg) {} return 1; }
int yq(void) { __typeof__(volatile int (*)[4]) p = &ga; int a = (*p)[1]; return 1; }
int yr(void) { __typeof__(gg) *p = &gg; int a = *p; return 1; }
int ys(volatile int *q) { __typeof__(q) p = q; int a = *p; return 1; }
int yt(volatile int *q) { __typeof__(*q) *p = q; int a = *p; return 1; }
int yu(volatile int *q) { __typeof__(q + 1) p = q; int a = *p; return 1; }
int yv(volatile int *q) { __typeof__(1 ? q : q) p = q; int a = *p; return 1; }
int yw(volatile int *q) { __typeof__(&q[1]) p = q; int a = *p; return 1; }
int yx(volatile int *q) { __auto_type p = q; int a = *p; return 1; }
int yy(volatile int *q) { __auto_type p = &q[1]; int a = *p; return 1; }
int yz(volatile int *q) { int a = *(__typeof__(&q[1]))q; return 1; }
typedef volatile int *VP; int za(VP p) { int a = *p; VP q = p; int b = *q; return 1; }
int zb(volatile int *q) { __typeof__(&gg) *pp = (void *)&q; int a = **pp; return 1; }
