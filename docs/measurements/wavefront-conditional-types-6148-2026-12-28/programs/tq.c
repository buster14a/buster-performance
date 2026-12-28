volatile int gg; volatile int *gp; volatile int ga[4];
extern __typeof__(gg) gh; extern __typeof__(gg) *gi; extern __typeof__(gp) gj;
int t1(void) { int a = gh; return 1; }
int t2(void) { int a = *gi; return 1; }
int t3(void) { int a = *gj; return 1; }
int t4(__typeof__(gg) *p) { int a = *p; return 1; }
int t5(__typeof__(&gg) p) { int a = *p; return 1; }
struct S { __typeof__(gg) m; __typeof__(gp) q; }; 
int t6(struct S *p) { int a = p->m; return 1; }
int t7(struct S *p) { int a = *p->q; return 1; }
int t8(void) { extern __typeof__(gg) gk; int a = gk; return 1; }
int t9(void) { __typeof__(ga) *p = &ga; int a = (*p)[1]; return 1; }
__typeof__(&gg) ta(void); int tb(void) { int a = *ta(); return 1; }
typedef __typeof__(gg) VT; int tc(VT *p) { int a = *p; return 1; }
int td(void *p) { typedef __typeof__(gg) VV; int a = *(VV *)p; return 1; }
int te(void *p) { int a = *(__typeof__(ga[0]) *)p; return 1; }
int tf(int **p) { const __typeof__(gg) *q = (void *)p; int a = *q; return 1; }
int tg(volatile int **p) { __typeof__(*p) *q = p; int a = **q; return 1; }
int th(int *p) { __typeof__(volatile int) *q = p; int a = *q; return 1; }
int ti(int *p) { __typeof__(volatile int *) q = p; int a = *q; return 1; }
int tj(int *p) { __typeof__(int *volatile) q = p; int a = *q; return 1; }
