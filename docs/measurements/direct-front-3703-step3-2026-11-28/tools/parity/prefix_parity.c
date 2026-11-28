// The prefix parity by a deposit, an and and a subtraction against a carry-less multiply by all ones and a shift chain.
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
static inline uint64_t by_pdep(uint64_t bits)
{
    const uint64_t openers = _pdep_u64(UINT64_C(0x5555555555555555), bits);
    return (bits & ~openers) - openers;
}
static inline uint64_t by_clmul(uint64_t bits)
{
    return (uint64_t)_mm_cvtsi128_si64(_mm_clmulepi64_si128(_mm_set_epi64x(0, (long long)bits), _mm_set1_epi8((char)0xff), 0));
}
static inline uint64_t by_shifts(uint64_t x)
{
    x ^= x << 1; x ^= x << 2; x ^= x << 4; x ^= x << 8; x ^= x << 16; x ^= x << 32;
    return x;
}
int main(void)
{
    uint64_t s = 0x9e3779b97f4a7c15ull, bad = 0, n = 0;
    for (uint64_t i = 0; i < 300000000ull; i += 1)
    {
        s ^= s << 13; s ^= s >> 7; s ^= s << 17;
        // dense, sparse and very sparse words
        uint64_t x = s;
        if ((i & 3) == 1) { x &= s * 0x2545f4914f6cdd1dull; }
        if ((i & 3) == 2) { x &= (s >> 9) & (s << 11) & (s * 31); }
        if ((i & 3) == 3) { x = (i & 4) ? (UINT64_C(1) << (s & 63)) : (UINT64_C(1) << (s & 63)) | (UINT64_C(1) << ((s >> 8) & 63)); }
        const uint64_t a = by_pdep(x);
        bad += a != by_clmul(x) || a != by_shifts(x);
        n += 1;
    }
    const uint64_t edge[] = { 0, 1, UINT64_C(1) << 63, ~UINT64_C(0), UINT64_C(0x8000000000000001), 6, 4, 0x2a };
    for (unsigned i = 0; i < sizeof(edge) / sizeof(edge[0]); i += 1) { bad += by_pdep(edge[i]) != by_clmul(edge[i]) || by_pdep(edge[i]) != by_shifts(edge[i]); n += 1; }
    printf("%llu words, %llu differ\n", (unsigned long long)n, (unsigned long long)bad);
    return bad != 0;
}
