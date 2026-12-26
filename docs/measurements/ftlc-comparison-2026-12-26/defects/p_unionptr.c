#include <stdio.h>
/* A union array whose first members are floating and later ones pointers. */
typedef union { double d; int *p; int i[2]; } U;
int v[3]; U a[] = { 1.5, { .p = v + 2 }, { .i = { 4, 5 } }, { 2.25 } };
int main(void) { printf("%g %d %d %d %g\n", a[0].d, (int)(a[1].p - v), a[2].i[0], a[2].i[1], a[3].d); }
