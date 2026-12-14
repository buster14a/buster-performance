int g;
int arr[8];
struct S { int a; int b; long c; int arr[4]; };
struct S gs;
struct S sarr[4];
extern int f(int);
extern int puts(const char*);
int b1(int a) { return (5, a); }
void b2(int a) { 5; }
int b3(void) { return &g == 0; }
int b4(void) { if (&g) return 1; return 0; }
int b5(void) { return puts("x"); }
long b6(void) { return (long)&g; }
long b7(void) { return (long)&arr[2]; }
int b8(int* p) { return p == arr; }
int b9(void) { return &arr[2] - &arr[0]; }
int b10(int* p) { return p - arr; }
int b11(void) { return &g == &arr[0]; }
int b12(int* p) { return p != 0; }
int b13(void) { const int k = 2; return arr[k]; }
void b14(void) { &g; }
void b15(void) { (void)&g; }
int b16(int a) { return (&g, a); }
int b17(void) { return arr == 0; }
int b18(int* p) { return !p; }
int b19(void) { return !&g; }
int b20(int* p) { return p ? 1 : 2; }
int b21(int i) { return i[arr]; }
int b22(int i) { return *(arr + i); }
int b23(int i) { return *(i + arr); }
int* b24(int i) { return arr + i; }
int* b25(int i) { return i + arr; }
int* b26(void) { return arr + 2; }
int* b27(void) { return 2 + arr; }
int* b28(void) { return &arr[2] + 1; }
int* b29(void) { return arr; }
struct S* b30(void) { return &gs; }
struct S* b31(void) { return sarr + 1; }
int* b32(void) { return gs.arr; }
int* b33(void) { return &gs.arr[1]; }
int b34(void) { return gs.arr[1]; }
int b35(int i) { return gs.arr[i]; }
int b36(struct S* s, int i) { return s->arr[i]; }
int* b37(struct S* s) { return s->arr; }
int b38(void) { return *gs.arr; }
int b39(void) { return (*&gs).b; }
int b40(struct S* s) { return (*s).b; }
int b41(struct S* s) { return (&*s)->b; }
int b42(int* p, int i) { return (p + i)[2]; }
int b43(int* p) { return *(p + 1); }
int b44(int* p) { return p[0]; }
int b45(int* p) { return *(p - 0); }
int b46(int* p) { return *(p + 0); }
long b47(int* p) { return (long)p; }
int* b48(long l) { return (int*)l; }
int b49(void* v) { return *(int*)v; }
char b50(void* v, int i) { return ((char*)v)[i]; }
int b51(int a) { a = a, a += 1; return a; }
int b52(int a, int b) { for (a = 0, b = 1; a < 3; a++, b++) { g += b; } return b; }
int b53(unsigned char* p) { return *p + p[1]; }
int b54(int* p, long i) { return p[i]; }
int b55(int* p, unsigned long i) { return p[i]; }
int b56(int* p, unsigned i) { return p[i]; }
int b57(int* p, short i) { return p[i]; }
int* b58(int* p, unsigned long i) { return p + i; }
int* b59(int* p, unsigned long i) { return p - i; }
int b60(int** pp) { return **pp; }
int b61(int** pp, int i, int j) { return pp[i][j]; }
void b62(int** pp, int v) { **pp = v; }
int b63(int a) { int* p = &a; return *p; }
int b64(int a) { int* p = &a; *p = 3; return a; }
int b65(int a) { return *&a; }
void b66(int a) { *&a = 2; g = a; }
int b67(int a) { (&a)[0] = 2; return a; }
long b68(int a) { return (long)&a; }
int b69(int a, int* p) { return p == &a; }
int b70(int a) { int* p = &a; p++; return p - &a; }
int b71(long* p) { return p[1] != 0; }
int b72(int x) { return x++, x; }
int b73(int x) { int y = (x++, x); return y; }
void b74(int* p) { p[1]++; }
void b75(int* p) { ++p[1]; }
void b76(int* p, int i) { p[i] += 1; }
void b77(char* p) { *p++ = 0; }
void b78(char* d, const char* s) { while ((*d++ = *s++)) { } }
int b79(const char* s) { int n = 0; while (*s) { n++; s++; } return n; }
void b80(struct S* s) { s->c += s->a; }
void b81(struct S* s) { s->arr[1] = s->arr[0]; }
void b82(void) { gs.arr[1] = gs.arr[0]; }
void b83(int i) { gs.arr[i] = i; }
void b84(void) { sarr[1] . arr[2] = 3; }
int b85(void) { return sarr[1].arr[2]; }
int b86(int i, int j) { return sarr[i].arr[j]; }
int b87(void) { return (&sarr[1])->b; }
int b88(void) { return (sarr + 1)->b; }
int b89(void) { return (*(sarr + 1)).b; }
int b90(void) { return *(arr + 1); }
int b91(void) { return *(1 + arr); }
int b92(void) { return 1[arr]; }
int b93(void) { return *(&g + 0); }
int b94(void) { return (&g)[0]; }
int b95(void) { return *(&arr[1] + 1); }
int b96(void) { return (arr + 1)[1]; }
int b97(void) { return (&gs.b)[0]; }
int b98(void) { return *&gs.b; }
int b99(void) { return *&arr[1]; }
int b100(void) { return (&arr[1])[1]; }
