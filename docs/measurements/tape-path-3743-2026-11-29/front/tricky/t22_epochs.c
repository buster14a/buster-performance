#define A 1
#define F() A B
#define B x
int a1 = F(); F(); F();
#undef B
#define B y
int a2 = F(); F();
#define G A C
int g1 = G; G; G;
#define C 7
int g2 = G; G;
#undef A
int g3 = G; int f3 = F(); G; F();
#define A 2
int g4 = G; G;
#define P(x) x Q R
#define Q q
int p1 = P(1); P(2); P(3);
#define R r
int p2 = P(3); P(4);
#undef Q
#define Q qq
int p3 = P(4); P(5);
#define S1 T1
#define U S1 S1
int u1 = U; U; U;
#define T1 t
int u2 = U; U;
#pragma push_macro("A")
#undef A
#define A 3
int g5 = G; G; G;
#pragma pop_macro("A")
int g6 = G; G;
#define W1(x) x V1 __LINE__
#define V1 v W2
#define W2 w
int w1 = W1(a); W1(b); W1(c);
#undef W2
int w2 = W1(d); W1(e);
#define W2 V1
int w3 = W1(f); W1(g); V1; V1;
#define OUT(x) x IN IN2
#define IN in IN2
#define IN2 two OUT
int o1 = OUT(1); OUT(2); IN; IN; OUT(3);
#undef IN2
#define IN2 deux
int o2 = OUT(4); IN; OUT(5);
