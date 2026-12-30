#include <stdio.h>
static inline int f(void) { const int k = 5; static int s = k; return s; }
static inline int g(const int k, int (*a)[__builtin_constant_p(k) ? 1 : 2]) { return (int)sizeof *a; }
int (*volatile p)(void) = f;
int (*volatile q)(const int, int (*)[2]) = g;
int main(void) { static int b[9][2]; printf("%d %d\n", p(), q(9, b)); return 0; }
