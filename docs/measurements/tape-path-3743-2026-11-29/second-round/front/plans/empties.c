#define CAT3(a, b, c) a ## b ## c
#define UNDER(a, b, c) CAT3(a, b, c)
#define WRAP(a, b, c) (UNDER(a, b, c)) [UNDER(b, c, a)]
#define OBJ5 five
#define xz made
#define zx made too
#define nq one
#define qn eno
int v0 = WRAP(x, y, z);
int v1 = WRAP(x, , z);
int v2 = WRAP(, , z);
int v3 = WRAP(, , );
int v4 = WRAP(x, y, );
int v5 = WRAP(OBJ, n, );
int v6 = WRAP(n, , q);
int v7 = WRAP(n, q, );
int v8 = WRAP(, n, q);
int v9 = WRAP(OBJ5, , );
int v10 = WRAP(x, z, x);
int v11 = WRAP(x, z, x);
int tail_empties;
