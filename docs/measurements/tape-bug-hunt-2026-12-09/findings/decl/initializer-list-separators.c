#include <stdio.h>
int a[3] = { 1 2 };
int b[3] = { 1,, 2 };
int c[3] = { , 7 };
int d[2][2] = { { 1 } { 2 } };
struct S { int a, b; } s = { , };
int main(void) { printf("%d %d %d | %d %d %d | %d %d %d\n", a[0], a[1], a[2], b[0], b[1], b[2], c[0], c[1], c[2]); return 0; }
