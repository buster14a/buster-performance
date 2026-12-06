int g;
int arr[8];
struct S { int a; int b; };
struct S gs;
extern int f(int);
__attribute__((const)) extern int cf(int);
__attribute__((pure)) extern int pf(int);
int n1(int a) { return (f(a), 5) + 1; }
int n2(int a) { return (f(a), 5) ? a : 2; }
int n3(int a) { if ((f(a), 5)) return 1; return 2; }
int n4(int a) { return -(f(a), 5); }
long n5(int a) { return (long)(f(a), 5); }
int n6(int a) { return arr[(f(a), 2)]; }
int n7(int a) { return *(f(a), &g); }
int n8(int a) { return (f(a), &g)[1]; }
int n9(int a) { return (f(a), arr)[1]; }
int n10(int a) { return (cf(a), 5); }
int n11(int a) { return (pf(a), 5); }
int n12(int a) { return (f(a), 5, a); }
int n13(int a) { return (g = a, 0); }
long n14(int a) { return (g = a, 0); }
int *n15(int a) { return (g = a, (int *)0); }
int n16(int a) { return (g = a, 0) || a; }
int n17(int a) { return (g = a, 1) && a; }
int n18(int a) { return a + (f(a), 5); }
int n19(int a) { return (f(a), 5) == a; }
int n20(int a) { return (f(a), 2) * (f(a), 3); }
char n21(int a) { return (f(a), 300); }
int n22(int a) { return !(f(a), 5); }
void n23(int a) { g = (f(a), 5); }
int n24(int a) { int x = (f(a), 5); return x; }
long n25(int a) { long x = (f(a), 5); return x; }
int n26(int a) { return f((f(a), 5)); }
int n27(int a) { return (a / 2, 5); }
int n28(int a, int b) { return (a / b, 5); }
int n29(int a) { return ((void)0, a); }
int n30(int a) { return ((void)0, 5); }
int n31(int a) { return (0, a); }
int n32(int a) { return (f(a), (void)0, a); }
int n33(int a) { return (f(a), 5) << 1; }
int n34(int a) { return (f(a), &g) == &g; }
int n35(int a) { return (f(a), &g) != 0; }
long n36(int a) { return (f(a), &arr[4]) - arr; }
int *n37(int a) { return (f(a), arr) + 1; }
int *n38(int a) { return (f(a), &g) + a; }
int n39(int a) { return (f(a), gs).b; }
int n40(int a) { return (f(a), &gs)->b; }
int n41(int a) { switch ((f(a), 5)) { case 5: return 1; } return 2; }
int n42(int a) { return (f(a), sizeof(int)) + a; }
int n43(int a) { return (f(a), 5) + (f(a), 6); }
int n44(int a) { return ~(f(a), 5); }
unsigned n45(int a) { return (f(a), 5u) / 2; }
int n46(int a) { return (f(a), 8) / 4; }
int n47(int a) { return a / (f(a), 4); }
int n48(int a) { return a % (f(a), 4); }
int n49(int a) { return a << (f(a), 4); }
int n50(int a) { return a * (f(a), 4); }
