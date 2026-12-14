#include <stdio.h>
long caller(int n);
long caller_stacked(int n);
int main(void) { long h = 0; for (int n = -3; n < 4; n += 1) { h = h * 31 + caller(n) + caller_stacked(n) * 1000003; } printf("%ld\n", h); return 0; }
