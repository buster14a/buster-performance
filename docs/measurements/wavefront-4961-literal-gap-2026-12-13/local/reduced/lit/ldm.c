#include <stdio.h>
#include <string.h>
long double g1(int, long double), g2(int, long double), g3(int, long double), g4(int, long double), g5(int, long double), g6(int, long double), g7(long double), g8(long double), g9(int, long double);
static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); fflush(stdout); }
int main(void) { pl("g1", g1(1, 3)); pl("g2", g2(1, 3)); pl("g3", g3(1, 3)); pl("g4", g4(1, 3)); pl("g5", g5(1, 3)); pl("g6", g6(1, 3)); pl("g7", g7(3)); pl("g8", g8(3)); pl("g9", g9(1, 3)); return 0; }
