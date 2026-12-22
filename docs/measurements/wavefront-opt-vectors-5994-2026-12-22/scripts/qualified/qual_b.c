#include "qual.h"
void show(int x) { printf("%d\n", x); }
int plain(const int* restrict p, const char* const s, const char* const* const q, const int x) { return *p * 2 + s[0] * 3 + q[0][1] * 5 + x; }
int mixed(const int* restrict p, const I4 v, const char* const s, const I8 w, const int* restrict q, const char* const* t)
{
    return ((unsigned long)&w & 31) * 100000 + *p + (v)[1] * 3 + s[2] * 5 + (w)[*q] * 7 + w[7] * 11 + *q * 13 + t[0][3];
}
int many(const int* p, I4 a, I4 b, I4 c, I4 d, I4 e, I4 f, I4 g, I4 h, I4 i, I4 j, int k, int l, int m, int n, int o, I8 q, int r, I8 s)
{
    I4 t = a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8 + i * 9 + j * 10;
    (t)[k & 3] ^= *p;
    return ((unsigned long)&q & 31) * 100000 + ((unsigned long)&s & 31) * 1000000 + t[0] + t[3] * 3 + k + l * 2 + m * 3 + n * 4 + o * 5 + q[7] * 17 + r * 19 + s[6] * 23;
}
I4 returns(const I4 v, const int* restrict p, const char* const* const q) { I4 r = v * *p; (r)[*p & 3] = q[0][0]; return r; }
