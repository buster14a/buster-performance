#include <stdio.h>
#include <string.h>
long double k1(long double), k2(long double), k3(long double), k4(long double), k5(long double), k6(long double), k7(long double);
static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf(" %Lg\n", v); fflush(stdout); }
int main(void) { long double xs[] = { 1.0L, 2.5L, -3.0L, 7.0L }; for (int i = 0; i < 4; i++) { long double x = xs[i]; pl("k1", k1(x)); pl("k2", k2(x)); pl("k3", k3(x)); pl("k4", k4(x)); pl("k5", k5(x)); pl("k6", k6(x)); pl("k7", k7(x)); } return 0; }
