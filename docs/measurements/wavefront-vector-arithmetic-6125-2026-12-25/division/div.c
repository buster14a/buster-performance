// Integer division of lanes through floating point: exact? Against C's operators.
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifndef MODE
#define MODE 0 // how the processor rounds: to nearest, down, up, towards 0. The others need -frounding-math
#endif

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
int main(int argc, char** argv)
{
    _mm_setcsr((_mm_getcsr() & ~0x6000u) | (unsigned)(MODE) << 13);
    uint64_t n = argc > 1 ? strtoull(argv[1], 0, 0) : 20000000u, bad = 0, tried = 0;
    // 8 bits widened to 32, and 16 bits: every pair
    #define ALL16(NAME, T, F) { uint64_t w = 0; T ia[32], ib[32], o[32]; \
        for (uint32_t b = 1; b < 65536u; b++) { for (int i = 0; i < 32; i++) ib[i] = (T)b; __m512i vb = _mm512_loadu_si512(ib); \
            __m512i va = _mm512_set1_epi16(0), step = _mm512_set1_epi16(32); for (int i = 0; i < 32; i++) ia[i] = (T)i; va = _mm512_loadu_si512(ia); \
            for (uint32_t a = 0; a < 65536u; a += 32) { _mm512_storeu_si512(o, F(va, vb)); T c0 = (T)b; for (int i = 0; i < 32; i++) { T x = (T)(a + (uint32_t)i); \
                T want = (T)((int)x / (int)c0); w += o[i] != want; } va = _mm512_add_epi16(va, step); } } printf("%s, every pair: %lu wrong\n", NAME, (unsigned long)w); bad += w; }
    if (argc > 2) { ALL16("u16", uint16_t, div_u16) ALL16("s16", int16_t, div_s16) }
    for (uint64_t t = 0; t < n; t++)
    {
        uint64_t a[8], b[8], q[8], r[8];
        for (int i = 0; i < 8; i++) { a[i] = pick(); b[i] = pick(); uint64_t z = rnd(); if ((z & 3) == 0 && b[i]) { uint64_t m = a[i] / b[i]; a[i] = m * b[i] + ((z >> 2) & 3) - 1; } if (!b[i]) b[i] = 1; }
        __m512i va = _mm512_loadu_si512(a), vb = _mm512_loadu_si512(b), vr;
        _mm512_storeu_si512(q, div_u64(va, vb, &vr)); _mm512_storeu_si512(r, vr);
        for (int i = 0; i < 8; i++) { int w = q[i] != a[i] / b[i] || r[i] != a[i] % b[i]; if (w && bad < 5) printf("u64 %lu / %lu: %lu rest %lu\n", a[i], b[i], q[i], r[i]); bad += (uint64_t)w; }
        _mm512_storeu_si512(q, div_s64(va, vb, &vr)); _mm512_storeu_si512(r, vr);
        for (int i = 0; i < 8; i++) { int64_t x = (int64_t)a[i], y = (int64_t)b[i]; if (x == INT64_MIN && y == -1) continue; int w = (int64_t)q[i] != x / y || (int64_t)r[i] != x % y; if (w && bad < 5) printf("s64 %ld / %ld: %ld rest %ld\n", x, y, (int64_t)q[i], (int64_t)r[i]); bad += (uint64_t)w; }
        uint32_t c[16], d[16], e[16]; memcpy(c, a, 64); memcpy(d, b, 64); for (int i = 0; i < 16; i++) { c[i] >>= rnd() & 31; if (rnd() & 1) d[i] >>= rnd() & 31; if (!d[i]) d[i] = 1; }
        va = _mm512_loadu_si512(c); vb = _mm512_loadu_si512(d);
        _mm512_storeu_si512(e, div_u32(va, vb)); for (int i = 0; i < 16; i++) bad += e[i] != c[i] / d[i];
        _mm512_storeu_si512(e, div_s32(va, vb)); for (int i = 0; i < 16; i++) { int32_t x = (int32_t)c[i], y = (int32_t)d[i]; if (x == INT32_MIN && y == -1) continue; bad += (int32_t)e[i] != x / y; }
        tried += 48;
    }
    printf("%lu quotients of 32 and 64 bits, %lu wrong\n", (unsigned long)tried, (unsigned long)bad);
    return bad != 0;
}
