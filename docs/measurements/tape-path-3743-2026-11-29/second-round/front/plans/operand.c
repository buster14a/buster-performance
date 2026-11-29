#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
#define TWO(p, q, r) XCAT(XCAT(p, q), r)
#define ab 7 z
int v0 = TWO(a, b, c);
int v1 = TWO(a, b, c);
int v2 = TWO(a, c, b);
int v3 = TWO(a, c, b);
#undef ab
int v4 = TWO(a, b, c);
int tail_operand;
