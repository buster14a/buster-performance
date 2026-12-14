__int128 r1(__int128* p, int i) { return p[i] + p[i + 1]; }
__int128 r2(int i) { __int128 a[4]; a[0] = 1; a[1] = 2; a[2] = 3; a[3] = 4; a[i] = a[i] * 7; return a[i] + a[3]; }
long double r3(long double* p, int i) { p[i] += 1; return p[i] * p[i & 1]; }
long double r4(int i) { long double a[3] = { 0.5L, 1.5L, 2.5L }; return a[i] + a[i + 1]; }
unsigned __int128 r5(unsigned __int128* p, long i) { return p[i - 1] ^ p[2]; }
__int128 r6(__int128* p) { __int128* q = p + 2; q -= 1; return *q + *(p + 2); }
long double r7(long double* p) { long double* q = p; q++; return *q - p[2]; }
