#include <stdio.h>
#define T(x) _Generic((x), int *: "int*", const int *: "const int*", volatile int *: "volatile int*", const volatile int *: "const volatile int*", int **: "int**", int *const *: "int*const*", const int **: "const int**", int *restrict *: "int*restrict*", default: "other")
int main(void) { const int *a = 0; const volatile int *b = 0; int *const *c = 0; const int **d = 0; int *restrict *e = 0; volatile int *f = 0;
  printf("%s, %s, %s, %s, %s, %s\n", T(a), T(b), T(c), T(d), T(e), T(f)); }
