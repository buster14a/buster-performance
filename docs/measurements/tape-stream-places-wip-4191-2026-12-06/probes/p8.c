int g;
extern int f(int);
int h1(int a, int b, int c) { return (a, b && c); }
int h2(int a, int b, int c) { if ((a, b && c)) return 1; return 2; }
int h3(int a, int b) { if ((a, !b)) return 1; return 2; }
int h4(int a, int b) { return (a, !b); }
long h5(int a, int b, int c) { return (long)(a, b && c); }
long h6(int a, int b) { return (long)(a, b ? 1 : 2); }
int h7(int a, int b) { return (a, b ? 1 : 2) + 1; }
void h8(int a, int b, int c) { g = (a, b || c); }
int h9(int a, int b, int c) { return (a, b) && c; }
int h10(int a, int b, int c, int d) { return (a, b && c) && d; }
int h11(int a, int b, int c) { return !(a, b && c); }
int h12(int a, int b, int c) { return (a, b && c) ? a : b; }
int h13(int a, int b, int c) { while ((f(a), b || c)) b = f(b); return a; }
int h14(int a, int b, int c) { return f((a, b && c)); }
int h15(int a, int b, int c) { if ((b && c)) return 1; return 2; }
int h16(int a, int b, int c) { if ((a, b < c)) return 1; return 2; }
int h17(int a, int b, int c) { if (a && (f(b), (b || c))) return 1; return 2; }
int h18(int a, int b, int c) { if (a || (f(b), (b && c))) return 1; return 2; }
int h19(int a, int b, int c) { return a && (f(b), (b || c)); }
int h20(int a, int b, int c) { if ((a, b, c)) return 1; return 2; }
int h21(int a, int b, int c) { if ((a, (b, !c))) return 1; return 2; }
int h22(int a, int b, int c) { if (!(a, b || c)) return 1; return 2; }
int h23(int a, int b, int c) { for (; (a, b && c); a++) c = f(a); return a; }
int h24(int a, int b, int c) { do a = f(a); while ((b, a || c)); return a; }
int h25(int a, int b, int c) { return (a, b && c) + (a, b || c); }
int h26(int a, int b, int c) { return (a, b ? c : a) ? 1 : 2; }
int h27(int a, int b, int c) { if ((a, b ? c : a)) return 1; return 2; }
long h28(int a, int b) { return (long)(a, !b); }
long h29(int a, int b, int c) { return (long)(a, b < c); }
char h30(int a, int b, int c) { return (a, b || c); }
int h31(int a, int *p) { if ((a, p)) return 1; return 2; }
int h32(int a, int b, int c) { return ((void)a, b && c); }
int h33(int a, int b, int c) { if (((void)(a = b), (void)(b = c), (a || b))) return 1; return 2; }
int h34(int a, int b, int c) { switch ((a, b && c)) { case 0: return 5; default: return 6; } }
int h35(int a, int b, int c) { int x = (a, b && c); return x; }
int h36(int a, int b, int c) { return a ? (b, c && a) : (c, !b); }
int h37(int a, int b, int c) { return (a, (b && c)) == 1; }
int h38(int a, int b, int c) { return -(a, b && c); }
int h39(int a, int b, int c) { return (a, b && c, c); }
int h40(int a, int b, int c) { return (a, (b && c, c || a)); }
