#include <stdio.h>
static int f(int a, int b) { return a * 10 + b; }
int main(void) { int s = 0; for (int i = 0; i < 5; i++) { s += f(1, ({ if (i == 2) goto next; i; })); next:; } printf("%d\n", s); }
