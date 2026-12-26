int h(void);
int f1(double x) { return !(x == 5.0) ? h() : 2; }
int f2(int x) { int big = x > 5; if (big) { return h(); } return 2; }
int f3(int x) { while (1) { if (h()) { return x; } } }
int f4(int x, int y) { int big = x > 5; x += 3; if (y) y += 1; if (big) return h()+x;return y; }
int f5(int x) { int big = x > 5; x = h(); return (x + big) * !big; }
int f6(double x) { int big = x > 5; int a = h(); return (a + big) * !big; }
int f7(int x, int y) { return !(x < y) ? h() : 5; }
