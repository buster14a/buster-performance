#define PAIR a, b
#define OPEN (
#define CLOSE )
#define BOTH (a, b)
#define VAR(x, ...) [x|__VA_ARGS__]
#define ONE(p) VAR(p)
#define ab x, y
#define ac (x, y)
#define CATV(p) VAR(a ## p)
#define ID2(q) VAR(q)
#define CATV2(p) ID2(a ## p)
int v0 = ONE(PAIR);
int v1 = ONE(PAIR);
int v2 = ONE(BOTH);
int v3 = ONE(BOTH);
int v4 = ONE((PAIR));
int v5 = CATV(b);
int v6 = CATV(b);
int v7 = CATV2(b);
int v8 = CATV2(b);
int v9 = CATV2(c);
int v10 = CATV2(c);
int v11 = ONE(OPEN 1 CLOSE);
int v12 = ONE(OPEN 1 CLOSE);
int tail_whole;
