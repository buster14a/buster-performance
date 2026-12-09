#include <stdio.h>
int tested(int);
int main(void) { for (int n = -3; n < 24; n += 1) printf("%d:%d\n", n, tested(n)); return 0; }
