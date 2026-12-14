#include <stdio.h>
#include <string.h>
long h1(int, long), h2(int, long), h3(int, int, long), h4(int, int, long);
double h5(int, float, double), h6(int, float, double), h7(int, int, double), h8(int, int, double);
float h9(int, int, float); unsigned long h10(int, int, unsigned long);
long double h11(int, double, long double), h12(int, double, long double), h13(int, int, long double), h14(int, long double, long double), h15(int, long double);
double h16(int, long double, double); int h17(int, long double, long double);
static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); fflush(stdout); }
int main(void) {
  for (int s = 0; s < 2; s++) {
    printf("h1 %d %ld\n", s, h1(s, 7)); printf("h2 %d %ld\n", s, h2(s, 7)); printf("h3 %d %ld\n", s, h3(s, -3, 7)); printf("h4 %d %ld\n", s, h4(s, -3, 7));
    printf("h5 %d %a\n", s, h5(s, 1.5f, 2.25)); printf("h6 %d %a\n", s, h6(s, 1.5f, 2.25)); printf("h7 %d %a\n", s, h7(s, -3, 2.25)); printf("h8 %d %a\n", s, h8(s, -3, 2.25));
    printf("h9 %d %a\n", s, h9(s, -3, 2.5f)); printf("h10 %d %lu\n", s, h10(s, -3, 7)); fflush(stdout);
    pl("h11", h11(s, 1.5, 2.25L)); pl("h12", h12(s, 1.5, 2.25L)); pl("h13", h13(s, -3, 2.25L)); pl("h14", h14(s, 1.5L, 2.25L)); pl("h15", h15(s, 1.5L));
    printf("h16 %d %a\n", s, h16(s, 1.5L, 2.25)); printf("h17 %d %d\n", s, h17(s, 1.25L, 2.25L)); fflush(stdout);
  }
  return 0; }
