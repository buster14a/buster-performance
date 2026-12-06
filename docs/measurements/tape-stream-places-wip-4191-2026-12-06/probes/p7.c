int g;
int arr[8];
struct S { int a; int b; long c; int arr[4]; };
struct S gs;
struct S sarr[4];
int *gp;
unsigned char bytes[16];
short shorts[8];
unsigned long ul;
extern int f(int);
extern void take(int *);
extern void takes(struct S *);
extern int *fp(int);
extern struct S *fs(int);
void e1(void) { take(&g); }
void e2(void) { take(arr); }
void e3(void) { take(&arr[3]); }
void e4(void) { takes(&gs); }
void e5(void) { takes(sarr); }
void e6(void) { takes(&sarr[2]); }
void e7(int a) { take(&a); }
int e8(int a) { take(&a); return a; }
int e9(int i) { return fp(i)[1]; }
int e10(int i) { return *fp(i); }
int e11(int i) { return fs(i)->b; }
void e12(int i) { fs(i)->c = i; }
void e13(int i) { fs(i)->arr[i] += f(i); }
int e14(int i) { return fs(i)->arr[f(i)]++; }
int e15(int i) { return sarr[i].b; }
int e16(void) { return sarr[2].arr[1]; }
void e17(int i, int v) { sarr[i].arr[i] = v; }
int e18(int i) { return bytes[i]; }
int e19(int i) { return shorts[i] + bytes[i + 1]; }
void e20(int i, int v) { bytes[i] = v; shorts[i] = v; }
void e21(int i) { bytes[i]++; shorts[i]--; }
void e22(int i) { bytes[i] += 3; shorts[i] *= 3; }
unsigned long e23(void) { return ul++; }
unsigned long e24(void) { return ul += 2; }
unsigned long e25(void) { return ul >>= 2; }
unsigned long e26(unsigned long *p) { return *p /= 4; }
unsigned long e27(unsigned long *p) { return *p %= 8; }
long e28(long *p) { return *p /= 4; }
long e29(long *p) { return *p %= 8; }
int e30(int *p) { return *p /= 2; }
int e31(int *p, int d) { return *p /= d; }
unsigned e32(unsigned *p, unsigned d) { return *p %= d; }
char e33(char *p) { return *p /= 2; }
unsigned char e34(unsigned char *p) { return *p >>= 1; }
short e35(short *p, int n) { return *p <<= n; }
int e36(int *p, long n) { return *p <<= n; }
long e37(long *p, int n) { return *p >>= n; }
int e38(int *p, unsigned long n) { return *p += n; }
int e39(int *p, long n) { return *p *= n; }
char e40(char *p, long n) { return *p -= n; }
unsigned e41(unsigned *p, int n) { return *p += n; }
long e42(long *p, unsigned n) { return *p += n; }
int e43(int a, int *p) { return a + *p; }
int e44(int a, int *p) { return *p + a; }
int e45(int a, int *p, int *q) { return *p + *q * a; }
int e46(int *p) { return -*p; }
int e47(int *p) { return ~*p; }
int e48(int *p) { return !*p; }
int e49(char *p) { return *p == 'a' || *p == 'b'; }
int e50(char *p) { while (*p) p++; return *p; }
int e51(char *p) { int n = 0; while (*p++) n++; return n; }
void e52(char *d, char *s) { while ((*d++ = *s++)) ; }
int e53(int *p, int n) { int s = 0; for (int i = 0; i < n; i++) s += p[i]; return s; }
void e54(int *p, int n) { for (int i = 0; i < n; ++i) p[i] = i; }
int e55(int *p, int n) { int s = 0; while (n--) s += *p++; return s; }
int e56(int *p, int n) { int s = 0; do { s += p[--n]; } while (n); return s; }
int e57(struct S *p) { int s = 0; for (int i = 0; i < 4; i++) s += p->arr[i]; return s; }
long e58(struct S *p, int n) { long s = 0; for (; n; n--, p++) s += p->c; return s; }
int e59(int *p, int *e) { int s = 0; for (; p != e; p++) s += *p; return s; }
int e60(int *p, int *e) { int s = 0; while (p < e) s += *p++; return s; }
int e61(int *p) { return p ? *p : 0; }
int e62(int *p) { return p && *p; }
int e63(int *p) { if (!p) return 0; return *p; }
int e64(struct S *p) { return p && p->a && p->b; }
int e65(struct S *p) { return p->a ? p->b : p->arr[0]; }
int e66(struct S *p) { return p->a < p->b; }
int e67(struct S *p, struct S *q) { return p->a == q->a && p->c == q->c; }
int e68(int *p, int i) { switch (p[i]) { case 0: return 1; case 1: return p[0]; } return 2; }
void e69(int *p, int i) { switch (i) { case 0: p[0] = 1; break; case 1: p[1]++; break; default: *p += i; } }
int e70(unsigned *p) { return *p > 3u; }
long e71(int *p) { return (long)*p; }
char e72(int *p) { return (char)*p; }
unsigned e73(char *p) { return (unsigned)*p; }
unsigned long e74(unsigned char *p) { return *p; }
long e75(short *p) { return *p; }
int *e76(long *p) { return (int *)*p; }
long e77(int **p) { return (long)*p; }
void e78(int *p, long v) { *p = v; }
void e79(char *p, long v) { *p = v; }
void e80(long *p, int v) { *p = v; }
void e81(long *p, unsigned v) { *p = v; }
void e82(unsigned long *p, char v) { *p = v; }
void e83(int **p, int *v) { *p = v; }
void e84(int **p) { *p = 0; }
void e85(int **p) { *p = arr; }
void e86(int **p) { *p = &g; }
void e87(void **p, int *v) { *p = v; }
void e88(char *p) { *p = 'x'; }
void e89(short *p) { *p = -1; }
void e90(long *p) { *p = 1; }
void e91(unsigned long *p) { *p = -1; }
void e92(int *p) { p[1] = p[0]; }
void e93(int *p) { p[1] = p[0] + 1; }
void e94(int *p, int *q) { *p = *q; }
void e95(char *p, int *q) { *p = *q; }
void e96(int *p, char *q) { *p = *q; }
void e97(long *p, int *q) { *p = *q; }
void e98(struct S *p, struct S *q) { p->a = q->b; p->c = q->a; }
void e99(void) { gs.a = gs.b; gs.c = arr[1]; }
void e100(void) { arr[0] = arr[1] = arr[2]; }
