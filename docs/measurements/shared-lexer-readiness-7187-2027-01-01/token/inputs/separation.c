#define A a
#define I int
#define J(x) x
#define EMPTY
I A = 4;
int b = 3;
/* No macro joins are implicit. */
int h(void) { return J(a)EMPTY+J(b); }
