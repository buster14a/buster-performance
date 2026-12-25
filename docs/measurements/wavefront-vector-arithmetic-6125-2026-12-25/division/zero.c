// Integer division of lanes through floating point: exact? Against C's operators.
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static inline __m512i join32(__m256i lo, __m256i hi) { return _mm512_inserti64x4(_mm512_castsi256_si512(lo), hi, 1); }

// 32 bits: two halves in double precision
static __m512i div_s32(__m512i a, __m512i b)
{
    __m512d al = _mm512_cvtepi32_pd(_mm512_castsi512_si256(a)), ah = _mm512_cvtepi32_pd(_mm512_extracti64x4_epi64(a, 1));
    __m512d bl = _mm512_cvtepi32_pd(_mm512_castsi512_si256(b)), bh = _mm512_cvtepi32_pd(_mm512_extracti64x4_epi64(b, 1));
    return join32(_mm512_cvttpd_epi32(_mm512_div_pd(al, bl)), _mm512_cvttpd_epi32(_mm512_div_pd(ah, bh)));
}
static __m512i div_u32(__m512i a, __m512i b)
{
    __m512d al = _mm512_cvtepu32_pd(_mm512_castsi512_si256(a)), ah = _mm512_cvtepu32_pd(_mm512_extracti64x4_epi64(a, 1));
    __m512d bl = _mm512_cvtepu32_pd(_mm512_castsi512_si256(b)), bh = _mm512_cvtepu32_pd(_mm512_extracti64x4_epi64(b, 1));
    return join32(_mm512_cvttpd_epu32(_mm512_div_pd(al, bl)), _mm512_cvttpd_epu32(_mm512_div_pd(ah, bh)));
}
// 16 bits: two halves in single precision
static __m512i div_s16(__m512i a, __m512i b)
{
    __m512 al = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_castsi512_si256(a))), ah = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_extracti64x4_epi64(a, 1)));
    __m512 bl = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_castsi512_si256(b))), bh = _mm512_cvtepi32_ps(_mm512_cvtepi16_epi32(_mm512_extracti64x4_epi64(b, 1)));
    return join32(_mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(al, bl))), _mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(ah, bh))));
}
static __m512i div_u16(__m512i a, __m512i b)
{
    __m512 al = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_castsi512_si256(a))), ah = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_extracti64x4_epi64(a, 1)));
    __m512 bl = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_castsi512_si256(b))), bh = _mm512_cvtepi32_ps(_mm512_cvtepu16_epi32(_mm512_extracti64x4_epi64(b, 1)));
    return join32(_mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(al, bl))), _mm512_cvtepi32_epi16(_mm512_cvttps_epi32(_mm512_div_ps(ah, bh))));
}
// 64 bits, unsigned: a quotient that is never too large, one more for what is left, then at most 1
static __m512i div_u64(__m512i a, __m512i b, __m512i* rem)
{
    const __m512d less = _mm512_set1_pd(1.0 - 0x1p-50);
    const __m512d db = _mm512_cvtepu64_pd(b);
    __m512i q0 = _mm512_cvttpd_epu64(_mm512_mul_pd(_mm512_div_pd(_mm512_cvtepu64_pd(a), db), less));
    __m512i r0 = _mm512_sub_epi64(a, _mm512_mullo_epi64(q0, b));
    __m512i q1 = _mm512_cvttpd_epu64(_mm512_mul_pd(_mm512_div_pd(_mm512_cvtepu64_pd(r0), db), less));
    __m512i r1 = _mm512_sub_epi64(r0, _mm512_mullo_epi64(q1, b));
    __mmask8 k = _mm512_cmp_epu64_mask(r1, b, _MM_CMPINT_NLT);
    __m512i q = _mm512_add_epi64(q0, q1);
    *rem = _mm512_mask_sub_epi64(r1, k, r1, b);
    return _mm512_mask_sub_epi64(q, k, q, _mm512_set1_epi64(-1));
}
// 64 bits, signed: by magnitudes
static __m512i div_s64(__m512i a, __m512i b, __m512i* rem)
{
    const __m512i zero = _mm512_setzero_si512();
    __m512i r;
    __m512i q = div_u64(_mm512_abs_epi64(a), _mm512_abs_epi64(b), &r);
    __mmask8 kq = _mm512_cmp_epi64_mask(_mm512_xor_si512(a, b), zero, _MM_CMPINT_LT);
    __mmask8 kr = _mm512_cmp_epi64_mask(a, zero, _MM_CMPINT_LT);
    *rem = _mm512_mask_sub_epi64(r, kr, zero, r);
    return _mm512_mask_sub_epi64(q, kq, zero, q);
}

static uint64_t st = 0x9E3779B97F4A7C15u;
static uint64_t rnd(void) { st ^= st << 13; st ^= st >> 7; st ^= st << 17; return st * 0x2545F4914F6CDD1Du; }
// values of every size, near powers of two, near multiples
static uint64_t pick(void)
{
    uint64_t r = rnd(), v = rnd() >> (r & 63);
    switch ((r >> 6) & 7)
    {
        case 0: v = (UINT64_C(1) << ((r >> 9) & 63)) + ((r >> 15) & 7) - 3; break;
        case 1: v = ~(rnd() >> (32 + ((r >> 9) & 31))); break;
        case 2: v = (r >> 9) & 15; break;
        default: break;
    }
    return v;
}
int main(void)
{
    uint64_t bad = 0, zeros = 0;
    for (int t = 0; t < 2000000; t++)
    {
        uint64_t a[8], b[8], q[8];
        for (int i = 0; i < 8; i++) { a[i] = pick(); b[i] = (rnd() & 3) == 0 ? 0 : pick(); }
        __m512i vr;
        _mm512_storeu_si512(q, div_u64(_mm512_loadu_si512(a), _mm512_loadu_si512(b), &vr));
        for (int i = 0; i < 8; i++) { if (b[i]) bad += q[i] != a[i] / b[i]; else zeros++; }
        uint32_t c[16], d[16], e[16]; memcpy(c, a, 64); memcpy(d, b, 64);
        _mm512_storeu_si512(e, div_s32(_mm512_loadu_si512(c), _mm512_loadu_si512(d)));
        for (int i = 0; i < 16; i++) { if (d[i] && !(c[i] == 0x80000000u && d[i] == 0xFFFFFFFFu)) bad += (int32_t)e[i] != (int32_t)c[i] / (int32_t)d[i]; else zeros++; }
    }
    printf("%lu lanes with a zero divisor or without a quotient: no trap, and %lu wrong beside them\n", (unsigned long)zeros, (unsigned long)bad);
    return bad != 0;
}
