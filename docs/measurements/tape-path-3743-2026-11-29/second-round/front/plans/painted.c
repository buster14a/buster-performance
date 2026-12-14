#define CAT(a, b) a ## b
#define F1(p) [CAT(F, p)(p)]
#define F2(p) {F1(p)}
int v0 = F1(1);
int v1 = F1(1);
int v2 = F1(2);
int v3 = F2(2);
int v4 = F2(1);
int v5 = F2(1);
int tail_painted;
