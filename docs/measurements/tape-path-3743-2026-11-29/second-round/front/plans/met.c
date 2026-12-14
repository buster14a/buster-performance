#define CAT(a, b) a ## b
#define G(p) INNER(p)
#define INNER(p) CAT(OB, p)
#define OB1 INNER(1) y
#define OB2 z z
#define OB3 G(2) w
int v0 = G(1);
int v1 = G(1);
int v2 = G(2);
int v3 = G(2);
int v4 = G(3);
int v5 = G(3);
int v6 = OB1 + OB3;
int tail_met;
