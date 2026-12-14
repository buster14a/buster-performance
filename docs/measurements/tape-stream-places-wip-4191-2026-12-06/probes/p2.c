struct S { int a; int b; long c; char d; unsigned char e; short h; struct S* next; int arr[4]; };
struct T { struct S s; int z; };
extern int g;
extern long gl;
extern char gc;
extern int arr[8];
extern long larr[8];
extern struct S gs;
extern struct T gt;
extern int* gp;
extern int f(int);
int m1(void) { return gs.a; }
void m2(int v) { gs.a = v; }
long m3(void) { return gs.c; }
void m4(long v) { gs.c = v; }
int m5(struct S* s) { return s->a; }
void m6(struct S* s, int v) { s->a = v; }
int m7(struct S* s) { return s->next->b; }
void m8(struct S* s, int v) { s->next->b = v; }
int m9(struct T* t) { return t->s.b; }
void m10(struct T* t, int v) { t->s.b = v; }
int m11(void) { return gt.s.b; }
void m12(int v) { gt.s.b = v; }
int m13(struct S* s, int i) { return s->arr[i]; }
void m14(struct S* s, int i, int v) { s->arr[i] = v; }
int m15(struct S* s) { return s->arr[2]; }
int m16(struct S* s, int i) { return s[i].b; }
int m17(void) { return arr[3]; }
void m18(int v) { arr[3] = v; }
int m19(long i) { return arr[i]; }
int m20(unsigned i) { return arr[i]; }
int m21(char i) { return arr[i]; }
int m22(int* p) { return *(p + 1); }
int m23(int* p, int i) { return *(p + i); }
int m24(void) { return *gp; }
void m25(int v) { *gp = v; }
int m26(void) { return gp[1]; }
char m27(struct S* s) { return s->d; }
void m28(struct S* s, int v) { s->d = v; }
int m29(struct S* s) { return s->e + s->h; }
int* m30(void) { return arr; }
int* m31(void) { return &arr[2]; }
int* m32(int i) { return &arr[i]; }
long* m33(struct S* s) { return &s->c; }
int* m34(void) { return &gs.b; }
int m35(int a) { int* p = &a; return *p; }
int m36(int a) { int x = a; int* p = &x; *p = 3; return x; }
int m37(struct S s) { return s.b; }
int m38(void) { struct S s; s.b = 1; return s.b; }
int m39(void) { int a[4]; a[1] = 2; return a[1]; }
int m40(int i) { int a[4]; a[i] = 2; return a[i]; }
