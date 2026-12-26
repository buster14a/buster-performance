// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compare conditional evaluation against two independent compilers.
#include <stdint.h>
#include <stdio.h>
#define NOINLINE __attribute__((noinline))
static volatile unsigned n;
NOINLINE static unsigned side(unsigned x)
{
    n += 1;
    return x * 17U + n;
}
NOINLINE static uint64_t test(int a, int b, uint64_t c, unsigned t)
{
    int p = a < b ? a : b;
    int q = a < b ? ((b)) : (a);
    unsigned long z = c ? (a) : (c);
    uint64_t y = (t & 1U) ? (c) : 911;
    unsigned x = t > c ? 0 : t;
    uint64_t u = ((t & 6U) || ((p ^ q) && x)) ? ((x)) : (y);
    unsigned d = t ? t : x + side(4U);
    unsigned e = t ? x : side(x);
    uint64_t f = (a != b) ? side(t) : (u);
    unsigned g = (t ? t : x) ? x : d ? x : t;
    int h = t ? p : q > 1 ? q : a;
    unsigned j = t ? (x) : (e) + 1U;
    uint64_t k = t ? (a) : (c) + x;
    unsigned v = (t ? x : t) + ((d > x) ? 1 : 7);
    return p + (uint64_t)q * 5U + 7 * y + z * 9 + x * 11U + u * 13 + d * 17U + e * 19U + f * 23 + g * 29U
        + (uint64_t)h * 31 + j * 37U + k * 41 + v * 43U;
}
NOINLINE static int rare(int a, int b, const int* p, int t)
{
    volatile int v = b;
    int x;
    if (t)
    {
        x = a;
    }
    const int y = t ? x : b;
    const int z = t ? a : *p;
    const int w = !t ? b : (t ? v : a);
    return y ^ z ^ w ^ (t ? v : 37 / (t + 1));
}
int main(void)
{
    static const int values[] = { -2147483647 - 1, -2147483647, -65535, -128, -1, 0, 1, 2, 255, 65536, 2147483647 };
    uint64_t sum = 17;
    for (unsigned i = 0; i < 11; i += 1)
    {
        for (unsigned j = 0; j < 11; j += 1)
        {
            for (unsigned t = 0; t < 512; t += 1)
            {
                uint64_t c = ((uint64_t)values[j] << 32) + (unsigned)values[i];
                sum = sum * 1000003U + test(values[i], values[j], c, t);
                sum += rare(values[i], values[j], t ? NULL : values + j, (int)t);
            }
        }
        printf("%u %u %llu\n", i, n, (unsigned long long)sum);
    }
    return 0;
}
