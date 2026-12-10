#include <stdio.h>
#include <stdint.h>
// The path's clrsb sequence with the shift count and the or as parameters, over edge and random values, against
// __builtin_clrsbll.
static int seq(int64_t x, int shift, uint64_t orbit)
{
    uint64_t t = (uint64_t)(x ^ (x >> shift));
    t = (t << 1) | orbit;
    uint64_t r = t; // bsr with source == dest: unchanged on a zero source, as the CPU does
    if (t != 0) { r = 63 - __builtin_clzll(t); }
    return (int)(r ^ 63);
}
int main(void)
{
    uint64_t s = 88172645463325252ull; long bad62 = 0, bad0 = 0, n = 0;
    int64_t edges[] = { 0, -1, 1, -2, INT64_MAX, INT64_MIN, (int64_t)1 << 62, -((int64_t)1 << 62), ((int64_t)1 << 62) - 1, -((int64_t)1 << 62) - 1 };
    for (int i = 0; i < 10 + 10000000; i += 1)
    {
        int64_t x;
        if (i < 10) { x = edges[i]; } else { s ^= s << 13; s ^= s >> 7; s ^= s << 17; x = (int64_t)(s >> (s & 63)); x = (s & 64) ? -x : x; }
        int want = __builtin_clrsbll(x);
        bad62 += seq(x, 62, 1) != want; bad0 += seq(x, 63, 0) != want; n += 1;
        if (seq(x, 63, 1) != want) { printf("BASE WRONG %lld\n", (long long)x); return 1; }
    }
    printf("%ld values: sar 62 wrong %ld, or 0 wrong %ld\n", n, bad62, bad0);
    return 0;
}
