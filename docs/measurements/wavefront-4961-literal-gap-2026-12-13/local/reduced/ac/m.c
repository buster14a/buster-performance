#include <stdio.h>
#include <string.h>
long double a1(long double), a2(void), a3(void), a4(long double), a5(long double);
static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); fflush(stdout); }
int main(void) { pl("a1", a1(2)); pl("a2", a2()); pl("a3", a3()); pl("a4", a4(0.25L)); pl("a5", a5(1)); pl("a5b", a5(2)); return 0; }
