int g;
int arr[8];
long larr[4];
struct S { int a; int b; long c; int arr[4]; };
struct A { int x; struct { int y; int z; }; union { int u; long w; }; };
union U { int i; long l; char c[8]; };
struct N { struct S s; struct S *p; struct N *next; int m[2][3]; };
struct S gs;
struct A ga;
union U gu;
struct N gn;
int m2[3][4];
int *gp;
extern int f(int);
extern int *fp(int);
int d1(struct A *p) { return p->y; }
int d2(struct A *p) { return p->z + p->u; }
long d3(struct A *p) { return p->w; }
int d4(void) { return ga.z; }
void d5(int v) { ga.y = v; }
long d6(union U *p) { return p->l + p->i; }
char d7(union U *p, int i) { return p->c[i]; }
void d8(long v) { gu.l = v; }
int d9(void) { return gu.c[3]; }
int d10(struct N *p) { return p->s.b; }
int d11(struct N *p) { return p->p->b; }
int d12(struct N *p) { return p->next->next->s.arr[2]; }
int d13(struct N *p, int i, int j) { return p->m[i][j]; }
int d14(int i, int j) { return m2[i][j]; }
int d15(int i) { return m2[1][i]; }
int d16(int i) { return m2[i][2]; }
int d17(void) { return m2[1][2]; }
int *d18(int i) { return m2[i]; }
int *d19(void) { return m2[2]; }
int d20(void) { return gn.m[1][2]; }
int d21(int i) { return gn.s.arr[i]; }
int d22(void) { return gn.p->a; }
int d23(void) { return gn.next->s.b; }
void d24(int v) { gn.next->p->b = v; }
int d25(int a, int b, int c) { return (a && b, c); }
int d26(int a, int b) { return (a < b, a); }
int d27(int a, int b) { return (!a, b); }
int d28(int a, int b) { return (a ? b : a, b); }
int d29(int a, int b) { return (f(a), f(b)); }
void d30(int a, int b) { a && b; }
int *d31(int a) { return a ? &g : arr; }
int *d32(int a) { return a ? &arr[2] : &gs.b; }
int *d33(int a, int *p) { return a ? p : &g; }
int *d34(int a, int *p) { return a ? arr : p; }
int *d35(int a) { return a ? gp : 0; }
int d36(int a) { return *(a ? &g : arr); }
void d37(int a, int v) { *(a ? &g : gp) = v; }
int d38(int a, int *p) { return (a ? p : arr)[2]; }
int d39(int *p) { return p[0]++ + p[1]++; }
int d40(int *p) { return p[p[0]++]++; }
int d41(int *p, int *q) { return (*p)++ + (*q)--; }
int d42(int *p) { int x = (*p)++; switch (x) { case 1: return 2; case 2: return (*p)--; } return 0; }
int d43(int *p, int a) { switch (a) { case 1: return (*p)++; default: return 0; } }
int d44(int *p, int a) { switch ((*p)++) { case 1: return a; default: return 0; } }
int d45(int *p, int a) { return a ? (*p)++ : 0; }
int d46(int *p, int a) { return a && (*p)++; }
int d47(int *p, int a) { if ((*p)++) return a; return 0; }
int d48(int *p, int a) { while ((*p)-- > a) f(a); return 0; }
int d49(int **pp) { return *(*pp)++; }
int d50(int **pp) { return (**pp)++; }
int d51(char **pp) { return *++*pp; }
int d52(struct S *p) { return p->arr[p->a++]; }
void d53(struct S *p) { p->a += p->b; p->c -= p->a; }
void d54(struct S *p, int i) { p->arr[i] <<= 2; p->arr[i + 1] >>= 1; }
void d55(struct S *p) { p->c *= p->a; p->a /= 2; p->b %= 4; }
void d56(struct S *p) { p->a |= 1; p->b &= ~2; p->c ^= 3; }
void d57(char *p, int v) { *p += v; *p -= 1; *p *= v; }
void d58(unsigned short *p, long v) { *p += v; *p <<= v; }
void d59(long *p, char v) { *p += v; *p >>= v; }
void d60(int **pp, long n) { *pp += n; *pp -= 1; }
void d61(int *p, int *q) { *p = *q = 0; }
void d62(int *p, int *q) { *p += *q += 1; }
int d63(int *p) { return *p = 5; }
long d64(int *p) { return *p += 5; }
char d65(char *p, int v) { return *p = v; }
int d66(char *p, int v) { return *p += v; }
int d67(void) { return g += 2; }
int d68(void) { return arr[1] -= 2; }
int d69(int i) { return arr[i] *= 2; }
int d70(void) { return gs.b++; }
int d71(void) { return ++gs.b; }
long d72(void) { return gs.c--; }
int d73(void) { return arr[3]++; }
int d74(int i) { return --arr[i]; }
int *d75(void) { return gp++; }
int *d76(void) { return ++gp; }
int d77(void) { return *gp++; }
void d78(int v) { *gp++ = v; }
int d79(int a) { int *p = &a; return *p; }
int d80(int a) { int *p = &a; *p = 3; return a; }
int d81(int a) { int b = a; int *p = &b; (*p)++; return b; }
long d82(int a, int b) { return &a - &b; }
int d83(int a) { return *&a; }
int d84(int a) { return (&a)[0]; }
int d85(int *p) { return *&*p; }
int *d86(int *p) { return &*p; }
int *d87(int *p, int i) { return &p[i]; }
int *d88(struct S *p) { return &p->b; }
int *d89(struct S *p, int i) { return &p->arr[i]; }
long *d90(struct S *p) { return &p->c; }
int *d91(struct S *p) { return p->arr; }
int *d92(struct S *p) { return p->arr + 1; }
int d93(struct S *p) { return *p->arr; }
int d94(struct S *p) { return p->arr[0]; }
int d95(struct S *p) { return (*p).b; }
int d96(struct S *p) { return p[1].b; }
int d97(struct S *p, int i) { return p[i].arr[1]; }
int d98(struct S *p) { return (p + 1)->a; }
int d99(struct S *p) { return (&p[2])->b; }
int d100(struct S *p, struct S *q) { return (int)(p - q); }
