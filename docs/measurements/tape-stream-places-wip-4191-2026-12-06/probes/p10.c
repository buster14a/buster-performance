int g;
int arr[8];
extern int f(int);
int m1(int a) { return (a, 5); }
int m2(int a) { return (f(a), 5); }
int *m3(int a) { return (f(a), &g); }
int *m4(int a) { return (a, arr); }
int *m5(int a) { return (a, &arr[1]); }
int m6(int a) { return (g = a, 5); }
int *m7(int a) { return (g = a, &g); }
int m8(int a) { return (a, 5) + a; }
int m9(int a) { return (a + 1, 5); }
int m10(int a) { return (g, 5); }
int m11(int *p) { return (*p, 5); }
int m12(int a) { if ((a, 5)) return 1; return 2; }
int m13(int a) { return (a, 5, a); }
int m14(int a) { return (a, 5, 6); }
int m15(int a) { return (f(a), 5, 6); }
int m16(int a) { return (5, 6); }
int m17(int a) { return (a, 5) ? a : 2; }
long m18(int a) { return (a, 5); }
int m19(int a) { return (a, sizeof(int)); }
int m20(int a) { return (a, 2 + 3); }
int m21(int a) { return a + (a, 5); }
int m22(int a) { return ((void)a, 5); }
int m23(int a) { return ((void)f(a), 5); }
int m24(int a, int b) { return (a && b, 5); }
int m25(int a, int b) { return (a ? b : a, 5); }
int m26(int a) { return (a++, 5); }
int *m27(int *p) { return (p, &g); }
int *m28(int *p) { return (*p = 1, arr); }
int *m29(int a) { return (a, (int *)0); }
int m30(int a) { return arr[(a, 2)]; }
int m31(int a) { return (a, arr)[2]; }
int m32(int a) { return *(a, &g); }
void m33(int a) { *(a, &g) = 1; }
int m34(int a) { return (a, g); }
int m35(int a) { return (a, arr[1]); }
