#include <stdio.h>
#include <string.h>
struct P { long a, b, c; };
__int128 q1(int, __int128, __int128), q2(int, __int128), q3(int, __int128); unsigned __int128 q4(int, unsigned __int128, unsigned __int128);
long double q5(int, __int128, long double), q6(int, __int128, long double); struct P q7(int, struct P, struct P);
static void p128(const char* n, unsigned __int128 v) { printf("%s %016llx%016llx\n", n, (unsigned long long)(v >> 64), (unsigned long long)v); fflush(stdout); }
static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); fflush(stdout); }
int main(void) { __int128 big = ((__int128)0x123456789abcdefLL << 64) | 0xfedcba9876543210ULL; struct P x = {1, 2, 3}, y = {4, 5, 6};
  for (int s = 0; s < 2; s++) { p128("q1", q1(s, big, -big)); p128("q2", q2(s, big)); p128("q3", q3(s, big)); p128("q4", q4(s, (unsigned __int128)big, 9)); pl("q5", q5(s, -12345, 2.5L)); pl("q6", q6(s, -12345, 2.5L)); struct P r = q7(s, x, y); printf("q7 %ld %ld %ld\n", r.a, r.b, r.c); }
  return 0; }
