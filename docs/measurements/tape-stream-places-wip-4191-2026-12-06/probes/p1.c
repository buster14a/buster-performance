struct S { int a; int b; long c; char d; };
extern int g;
extern int arr[8];
extern struct S gs;
extern int f(int);
int l1(int* p) { return *p; }
void l2(int* p, int v) { *p = v; }
int l3(int* p, int i) { return p[i]; }
void l4(int* p, int i, int v) { p[i] = v; }
int l5(struct S* s) { return s->b; }
void l6(struct S* s, int v) { s->b = v; }
int l7(int i) { return arr[i]; }
void l8(int i, int v) { arr[i] = v; }
int l9(void) { return gs.b; }
void l10(int v) { gs.b = v; }
int* l11(void) { return &g; }
int* l12(int a) { int x = a; int* p = &x; return p; }
int l13(int a) { a += 2; return a; }
int l14(int a) { a++; return a; }
int l15(int a) { return a++; }
int l16(int a) { return ++a; }
int l17(int a) { return --a; }
int l18(int a) { return (f(a), a); }
int l19(int* p) { return (*p)++; }
int l20(int* p) { *p += 3; return *p; }
long l21(struct S* s) { return s->c + s->d; }
int l22(char* p) { return *p; }
int l23(int** p) { return **p; }
int l24(int* p) { return p[2]; }
int* l25(int* p, int i) { return &p[i]; }
int* l26(struct S* s) { return &s->b; }
int l27(int a) { for (int i = 0; i < a; i++) g += i; return g; }
int l28(int a) { g++; return g; }
int l29(long* p, int i) { return p[i] != 0; }
int l30(int a) { int x; x = a, x += 1; return x; }
