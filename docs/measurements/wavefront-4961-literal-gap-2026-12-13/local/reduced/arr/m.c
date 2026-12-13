#include <stdio.h>
#include <string.h>
__int128 r1(__int128*, int), r2(int), r6(__int128*); long double r3(long double*, int), r4(int), r7(long double*); unsigned __int128 r5(unsigned __int128*, long);
static void p128(const char* n, unsigned __int128 v) { printf("%s %016llx%016llx\n", n, (unsigned long long)(v >> 64), (unsigned long long)v); fflush(stdout); }
static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf("%s ", n); for (int i = 9; i >= 0; i--) printf("%02x", b[i]); printf("\n"); fflush(stdout); }
int main(void) { __int128 q[4] = { (__int128)1 << 70, 5, -9, ((__int128)7 << 90) | 3 }; long double l[4] = { 1.25L, 2.5L, 3.75L, 5.0L }; unsigned __int128 u[3] = { 11, (unsigned __int128)13 << 64, 17 };
  p128("r1", r1(q, 1)); p128("r2", r2(2)); pl("r3", r3(l, 2)); pl("r3b", l[2]); pl("r4", r4(1)); p128("r5", r5(u, 2)); p128("r6", r6(q)); pl("r7", r7(l)); return 0; }
