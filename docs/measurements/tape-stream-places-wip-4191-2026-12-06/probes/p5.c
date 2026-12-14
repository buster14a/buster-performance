int g;
int arr[8];
struct S { int a; int b; long c; int arr[4]; };
struct S gs;
extern int f(int);
void c1(void) { ((int*)&gs)[1] = 0; }
int c2(void) { return *((int*)&gs + 1); }
long c3(void) { return (long)&g + 1; }
int* c4(void) { return (int*)(long)&g; }
char c5(void) { return *(char*)&g; }
char c6(void) { return ((char*)&g)[1]; }
void c7(void) { ((char*)&g)[1] = 0; }
int c8(void) { return ((struct S*)&gs)->b; }
void c9(void) { *(int*)&gs.c = 1; }
unsigned long c10(void) { return (unsigned long)&g; }
int c11(void) { return (int)(long)&g; }
void* c12(void) { return &g; }
void* c13(void) { return (void*)arr; }
int c14(int i) { return f(i)[arr]; }
int* c15(int i) { return f(i) + arr; }
int* c16(int* p, int i) { return f(i) + p; }
int c17(int a, int* p) { return a + *p; }
int c18(int a, int* p) { return (a, *p); }
void c19(int a) { (void)a; }
void c20(int* p) { (void)*p; }
int c21(int* p, int* q, int c) { return *(c ? p : q); }
int c22(int* p, int c) { return c ? *p : 0; }
int c23(int* p, int c) { return c && *p; }
int c24(int* p) { if (*p) return 1; return 0; }
int c25(struct S* s) { return s->a && s->b; }
int c26(int* p) { return !*p; }
int c27(int* p) { return -*p; }
int c28(int* p) { return ~*p; }
int c29(int* p) { return f(*p); }
int c30(int* p, int i) { return f(p[i]); }
int c31(void) { return f(gs.b); }
int c32(void) { return f(arr[1]) + f(g); }
void c33(int* p) { *p = f(*p); }
int c34(int* p) { return *p ? *p : 1; }
int c35(int* p) { return (*p)++ ? 1 : 2; }
void c36(int a, int* p) { a ? (*p)++ : (*p)--; }
int c37(int* p) { switch (*p) { case 1: return 5; default: return 6; } }
int c38(int* p) { int n = 0; for (; *p; p++) n += *p; return n; }
int c39(int* p) { int n = 0; do { n += *p++; } while (*p); return n; }
long c40(long* p) { return *p++ + *p; }
int c41(void) { return arr[g]; }
int c42(void) { return arr[arr[1]]; }
void c43(void) { arr[arr[1]] = arr[arr[2]]; }
void c44(int v) { arr[0] = arr[1] = v; }
int c45(int v) { return arr[0] = v; }
int c46(int v) { return (arr[0] = v) + 1; }
int c47(int* p) { return *p = 5; }
char c48(char* p, int v) { return *p = v; }
int c49(char* p, int v) { return *p = v; }
int c50(char* p, int v) { return (*p = v) + 1; }
int c51(char* p) { return ++*p; }
int c52(char* p) { return (*p)++; }
int c53(char* p, int v) { return *p += v; }
int c54(short* p, long v) { return *p -= v; }
void c55(int** pp) { (*pp)++; }
void c56(int** pp) { ++*pp; }
void c57(int** pp, int i) { *pp += i; }
void c58(int** pp, int i) { *pp -= i; }
void c59(unsigned* p) { *p /= 4; }
void c60(int* p) { *p /= 4; }
void c61(int* p) { *p %= 8; }
void c62(int* p, int s) { *p <<= s; }
void c63(long* p, int s) { *p >>= s; }
void c64(int* p, long s) { *p >>= s; }
void c65(char* p, char s) { *p <<= s; }
void c66(int a, int b) { a *= b; g = a; }
void c67(unsigned a, int b) { a /= b; g = a; }
void c68(int a, unsigned b) { a %= b; g = a; }
void c69(int a, long b) { a &= b; g = a; }
void c70(char a, char b) { a += b; g = a; }
void c71(unsigned char a) { a++; g = a; }
void c72(short a) { --a; g = a; }
void c73(long a) { a++; g = a; }
void c74(unsigned long a) { a--; g = a; }
void c75(int a) { a /= 1; g = a; }
void c76(int a) { a *= 2; g = a; }
void c77(int a) { a /= -4; g = a; }
void c78(int a) { a %= 1; g = a; }
void c79(long a) { a /= 8; g = a; }
void c80(int a) { a /= 3; g = a; }
void c81(int a) { a += 0; g = a; }
void c82(int a) { a <<= 2; g = a; }
void c83(int a, int b) { a = b += 1; g = a; }
void c84(int a, int b) { a += b += 1; g = a; }
void c85(int a, int b) { a += b++; g = a; }
void c86(int a) { a += a; g = a; }
void c87(int a) { a += f(a); g = a; }
void c88(int a, int b) { a += b && a; g = a; }
void c89(int a, int b) { a += b ? 1 : 2; g = a; }
void c90(char a, int b) { a += b ? 1 : 2; g = a; }
void c91(char a, int b) { a += f(b); g = a; }
void c92(char a, long b) { a += f(b) + b; g = a; }
void c93(char* p, long b) { *p += f(b) + b; }
void c94(int* p) { *p += *p; }
void c95(int* p, int* q) { *p++ += *q++; }
void c96(void) { g += g; }
void c97(void) { g++; ++g; g--; --g; }
void c98(void) { gs.c++; ++gs.c; }
void c99(int i) { arr[i]++; --arr[i]; }
void c100(void) { arr[2] += 3; arr[3]++; }
