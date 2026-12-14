#define ID(x) <x>
#define APPLY(f, args) f args
#define LATER(args) ID args
#define NAME(p) ID p ## _t
#define HOLD(p) ID
int v0 = APPLY(ID, (1));
int v1 = APPLY(ID, (1));
int v2 = APPLY(g, (1));
int v3 = LATER((2));
int v4 = LATER((2));
int v5 = LATER(3);
int v6 = NAME(q);
int v7 = HOLD(1) (5);
int v8 = HOLD(1) (5);
int tail_peek;
