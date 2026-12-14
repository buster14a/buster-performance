#define FN(x) <x>
#define WRAP1(p) (p)
#define WRAP2(p, q) WRAP1(p) WRAP1(q)
#define ONE 1
#define NONE
#define SELF SELF + 1
#define CHAIN ONE NONE ONE
int v0 = WRAP1(FN);
int v1 = WRAP1(FN);
int v2 = WRAP1(FN (1));
int v3 = WRAP1(FN) (2);
int v4 = WRAP2(FN, (3));
int v5 = WRAP2(FN, (3));
int v6 = WRAP2(ONE, NONE);
int v7 = WRAP2(ONE, NONE);
int v8 = WRAP2(SELF, CHAIN);
int v9 = WRAP2(SELF, CHAIN);
int v10 = WRAP2(WRAP1(ONE), WRAP2(a, b));
int v11 = WRAP2(__LINE__, __COUNTER__);
int v12 = WRAP2(__LINE__, __COUNTER__);
int v13 = WRAP1(__COUNTER__);
int tail_args;
