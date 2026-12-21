int g;
int use(int);
int t_sink(int *p, int c) { int x = p[1] * 3 + 7; if (c) return use(x); return 0; }
int t_block(int *p, int c) { int x = p[1]; g = 5; if (c) return x; return 0; }
int t_hoist(int *p, int n, int a, int b) { int s = 0; for (int i = 0; i < n; i++) s += p[i] * (a * b + 1); return s; }
int t_loopx(int n, int a) { int s = 0; int t = 0; for (int i = 0; i < n; i++) { t = a * i; s += i; } return s + t; }
