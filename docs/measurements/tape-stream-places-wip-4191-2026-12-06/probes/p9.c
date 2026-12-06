int g;
extern int f(int);
int k1(int a, int b, int c) { if (a, b && c) return 1; return 2; }
int k2(int a, int b, int c) { return a, b && c; }
int k3(int a, int b, int c) { while (f(a), b || c) b = f(b); return a; }
int k4(int a, int b, int c) { for (; a, b && c; a++) c = f(a); return a; }
int k5(int a, int b, int c) { do a = f(a); while (b, a || c); return a; }
int k6(int a, int b) { if (a, !b) return 1; return 2; }
long k7(int a, int b, int c) { return a, b && c; }
long k8(int a, int b) { return a, b ? 1 : 2; }
int k9(int a, int b, int c) { switch (a, b && c) { case 0: return 5; default: return 6; } }
int k10(int a, int b, int c) { if (a, b < c) return 1; return 2; }
int k11(int a, int b, int c) { return a ? b, c && a : (c, !b); }
char k12(int a, int b, int c) { return a, b || c; }
long k13(int a, int b) { return a, !b; }
int k14(int a, int b, int c) { if (a, b, c) return 1; return 2; }
int k15(int a, int b, int c) { g = (a, b && c) ? 3 : 4; return g; }
int k16(int a, int b, int c) { return ((a, b && c)); }
int k17(int a, int b, int c) { if (((a, b && c))) return 1; return 2; }
long k18(int a, int b, int c) { return ((a, b && c)); }
long k19(int a, int b, int c) { return (long)((a, b && c)); }
long k20(int a, int b, int c) { return (long)(b && c); }
long k21(int a, int b, int c) { return (long)((b && c)); }
int k22(int a, int *p) { return (a, *p); }
int k23(int a, int *p) { return (a, p[1])++; }
int *k24(int a) { return (a, &g); }
int k25(int a, int b) { return (a, g) + b; }
long k26(int a) { return (long)(a, &g); }
int k27(int a, int b) { int x = (a, b ? 1 : 2); return x; }
long k28(int a, int b) { long x = (a, b ? 1 : 2); return x; }
long k29(int a, int b, int c) { long x = (a, b && c); return x; }
void k30(int a, int b, int c, long *p) { *p = (a, b && c); }
