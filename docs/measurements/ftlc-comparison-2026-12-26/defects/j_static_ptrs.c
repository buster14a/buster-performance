#include <stdio.h>
static int y[4];
typedef union { int *p; long l; struct { int a, b; } s; } U;
static U u[] = { { .s = { 1, 2 } }, { .p = &y[2] }, { .l = 5 }, { .s = { .b = 7, .a = 6 } } };
static struct { int *p; int v; } q[] = { [2] = { &y[1], 3 }, [0].v = 4, [1] = { .v = 5, .p = y + 3 }, [2].v = 9 };
int main(void) { printf("%d %d %d %ld %d %d | %d %d %d %d %d\n", u[0].s.a, u[0].s.b, (int)(u[1].p - y), u[2].l, u[3].s.a, u[3].s.b, q[0].v, q[1].v, (int)(q[1].p - y), q[2].v, q[2].p ? (int)(q[2].p - y) : -1); }
