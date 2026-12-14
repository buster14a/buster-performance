struct S { volatile int a; int b; int c[4]; };
struct V { int a; int b; };
extern volatile struct V vs;
extern struct S gs;
extern volatile int va[4];
extern int *volatile vp;
extern volatile int *pv;
int g1(struct S *p) { return p->a; }
int g2(struct S *p) { return p->b; }
int g3(void) { return gs.a; }
int g4(void) { return vs.b; }
int g5(void) { return va[1]; }
int g6(void) { return *vp; }
int g7(void) { return *pv; }
int g8(void) { return pv[2]; }
void g9(volatile int *p) { *p = 1; }
void g10(volatile int *p) { *p += 1; }
void g11(volatile int *p) { (*p)++; }
void g12(volatile struct V *p) { p->a = 1; }
int g13(volatile struct V *p) { return p->b; }
int *g14(void) { return (int *)&va[1]; }
volatile int *g15(void) { return &vs.b; }
void g16(void) { vs.a = 3; }
void g17(void) { va[2] += 3; }
void g18(void) { gs.a++; }
long g19(volatile int *p, volatile int *q) { return p - q; }
volatile int *g20(volatile int *p) { return p + 1; }
void g21(int (*volatile *p)(void)) { (void)p; }
