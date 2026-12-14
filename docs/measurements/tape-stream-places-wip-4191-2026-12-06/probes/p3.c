struct S { int a; int b; long c; char d; unsigned char e; short h; struct S* next; int arr[4]; };
extern int g;
extern char gc;
extern int arr[8];
extern struct S gs;
extern struct S sarr[4];
extern int* gp;
extern int m[4][4];
extern int f(int);
int a1(void) { return arr[0]; }
int* a2(int* p) { return p - 1; }
int* a3(int* p, int i) { return i + p; }
long a4(int* p, int* q) { return p - q; }
long a5(char* p, char* q) { return p - q; }
long a6(struct S* p, struct S* q) { return p - q; }
int a7(void) { return *&g; }
void a8(int v) { *&g = v; }
int a9(void) { return (&gs)->b; }
void a10(int v) { (&gs)->b = v; }
int a11(void) { return *arr; }
void a12(int v) { *arr = v; }
int a13(void) { return sarr->b; }
int a14(void) { return sarr[1].b; }
void a15(int v) { sarr[1].b = v; }
int* a16(void) { return &sarr[1].b; }
long a17(void) { return (long)&g; }
unsigned long a18(void) { return (unsigned long)&g; }
char* a19(void) { return (char*)&g; }
char* a20(void) { return (char*)arr + 1; }
int a21(int* p) { return *(char*)p; }
int a22(int a, int b) { return (a, b); }
int a23(int a, int b) { return (a++, b); }
int a24(int a) { return (g, a); }
int a25(int* p, int a) { return (*p, a); }
void a26(int* p) { *p; }
void a27(void) { g; }
void a28(void) { gs.b; }
void a29(int a) { a; }
int a30(char c) { return c++; }
int a31(char c) { return --c; }
int* a32(int* p) { return p++; }
int* a33(int* p) { return --p; }
int a34(int* p) { return ++*p; }
int a35(int* p) { return (*p)--; }
int a36(void) { return gs.b++; }
int a37(void) { return arr[1]++; }
int a38(struct S* p) { return p->b++; }
int a39(struct S* p) { return ++p->b; }
int* a40(void) { return gp++; }
int a41(int* p) { return *p++; }
void a42(int* p, int v) { *p++ = v; }
int a43(int* p) { return *++p; }
int a44(int a, int b) { a += b; return a; }
int a45(char c, long l) { c += l; return c; }
int a46(int a, int b) { a <<= b; return a; }
int a47(int a) { a /= 4; return a; }
int a48(int a) { a %= 8; return a; }
unsigned a49(unsigned a) { a /= 4; return a; }
int a50(int a, int b) { a *= b; return a; }
int* a51(int* p, int i) { p += i; return p; }
int* a52(int* p, int i) { p -= i; return p; }
int* a53(int* p) { p += 2; return p; }
void a54(int* p, int v) { *p += v; }
void a55(int v) { gs.b -= v; }
void a56(int i, int v) { arr[i] |= v; }
void a57(int v) { g ^= v; }
void a58(struct S* p, int a) { p->b += f(a); }
int a59(int* p) { switch ((*p)++) { case 1: return 2; } return 0; }
int a60(int** pp) { return (*(*pp)++)++; }
int a61(int* a, int* p) { return a[(*p)++]++; }
int a62(int a[], int i) { return a[i]; }
int a63(int i, int j) { return m[i][j]; }
int a64(void) { return m[1][2]; }
int a65(int i) { return m[i][2]; }
int a66(int j) { return m[1][j]; }
int a67(int* p) { return p == &g; }
int a68(int x) { int* p = &x; int* q = &x; return *p + *q; }
int a69(int x) { return *&x; }
void a70(int* p, int* q, int v) { *p = *q = v; }
void a71(int v) { gs.a = gs.b = v; }
int* a72(int* p) { return &*p; }
int* a73(int* p) { return &p[2]; }
int* a74(struct S* p) { return &p->arr[1]; }
int a75(int* p, unsigned char i) { return p[i]; }
int a76(int* p) { return p[-1]; }
void a77(char c) { *gp = c; }
void a78(int i, int j) { arr[i] = arr[j]; }
void a79(struct S* p, int v) { p->h = v; }
int a80(int* p, int v) { if ((*p = v)) return 1; return 0; }
int a81(char* p) { int n = 0; while (*p++) n++; return n; }
int a82(int* p, int i) { return *(p + i + 1); }
int a83(int* p) { return p[1] + p[2]; }
void a84(int a) { a++; }
void a85(int a) { ++a; }
void a86(void) { g++; }
void a87(int* p) { (*p)++; }
void a88(int* p) { ++*p; }
void a89(int* p) { p++; }
int a90(short s) { s -= 1; return s; }
long a91(long l, int i) { l += i; return l; }
int a92(int a, long l) { a += l; return a; }
int a93(unsigned char u) { u >>= 1; return u; }
int a94(int a, int b) { return a++ + b++; }
int a95(void) { return gc; }
void a96(int v) { gc = v; }
void a97(void) { gc++; }
int a98(int* p) { return !*p; }
int a99(struct S* s) { return s->next && s->next->a; }
int a100(struct S* s, int i) { return i ? s->a : s->b; }
