#define PICK(a, b, c, ...) c
#define V(...) PICK(__VA_ARGS__, two, one, zero)
#define W(p, ...) [p: __VA_ARGS__]
#define X(p, ...) W(p, __VA_ARGS__) W(__VA_ARGS__)
int v0 = V(x);
int v1 = V(x, y);
int v2 = V(x);
int v3 = W(a);
int v4 = W(a, b, c);
int v5 = W(a, (b, c), d);
int v6 = X(a, b, c);
int v7 = X(a, b);
int tail_variadic;
