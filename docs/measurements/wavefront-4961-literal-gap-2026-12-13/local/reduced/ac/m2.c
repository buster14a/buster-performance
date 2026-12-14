#include <stdio.h>
#include <string.h>
struct S { int a; long double x; };
long double b11(void), b12(struct S*, double), b1(void), b2(void), b3(void), b4(struct S*), b5(struct S*), b8(long double*, int), b9(void), b10(void); int b6(void), b7(void);
static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); fflush(stdout); }
int main(void) { struct S s = { 1, 4.0L }; long double q[3] = { 1, 2, 3 };
  pl("b1", b1()); pl("b2", b2()); pl("b3", b3()); pl("b4", b4(&s)); pl("b5", b5(&s)); printf("b6 %d b7 %d\n", b6(), b7()); fflush(stdout); pl("b8", b8(q, 2)); pl("b8q", q[2]); pl("b9", b9()); pl("b10", b10()); pl("b11", b11()); pl("b12", b12(&s, 1.25)); return 0; }
