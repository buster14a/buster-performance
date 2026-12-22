// The model of K-Gang's output, compiled at -O2 without the host's vectorizer and unroller. See model.inc.
#include "s0.h"

// a mod b by a division of doubles, which is exact for 32-bit integers. A lane whose b is 0 gives some value.
S0_INLINE __m512i s0_mod(__m512i a, __m512i b)
{
    const __m512d alo = _mm512_cvtepu32_pd(_mm512_castsi512_si256(a));
    const __m512d ahi = _mm512_cvtepu32_pd(_mm512_extracti64x4_epi64(a, 1));
    const __m512d blo = _mm512_cvtepu32_pd(_mm512_castsi512_si256(b));
    const __m512d bhi = _mm512_cvtepu32_pd(_mm512_extracti64x4_epi64(b, 1));
    const __m256i qlo = _mm512_cvttpd_epu32(_mm512_div_pd(alo, blo));
    const __m256i qhi = _mm512_cvttpd_epu32(_mm512_div_pd(ahi, bhi));
    const __m512i q = _mm512_inserti64x4(_mm512_castsi256_si512(qlo), qhi, 1);
    return _mm512_sub_epi32(a, _mm512_mullo_epi32(q, b));
}

#define R 1
#define LANES 16
#include "model.inc"
#undef LANES
#undef R
#define R 2
#define LANES 32
#include "model.inc"
#undef LANES
#undef R
#define R 4
#define LANES 64
#include "model.inc"
#undef LANES
#undef R

// ---------------------------------------------------------------- kernels of other element sizes, one register a gang

#define FORMS(name, lanes, ret, params, setup, turn, serial) \
    S0_KERNEL ret S0_CAT(name, S0_CAT(mc, lanes)) params \
    { \
        uint64_t k = 0; \
        size_t i = 0; \
        setup \
        for (const size_t whole = n & ~(size_t)(lanes - 1); i < whole; i += lanes) \
        { \
            turn(true); \
        } \
        if (i < n) \
        { \
            k = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i)); \
            turn(false); \
        } \
    } \
    S0_KERNEL ret S0_CAT(name, S0_CAT(fm, lanes)) params \
    { \
        size_t i = 0; \
        setup \
        for (; i < n; i += lanes) \
        { \
            const uint64_t k = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i < 64u ? n - i : 64u)); \
            turn(false); \
        } \
    } \
    S0_KERNEL ret S0_CAT(name, S0_CAT(sr, lanes)) params \
    { \
        const uint64_t k = 0; \
        size_t i = 0; \
        setup \
        for (const size_t whole = n & ~(size_t)(lanes - 1); i < whole; i += lanes) \
        { \
            turn(true); \
        } \
        for (; i < n; i += 1) \
        { \
            serial; \
        } \
    }

// A table of 256 bytes held in registers: vpermi2b on two halves where there is VBMI, or else vpermi2w on pairs of bytes.
typedef struct Table256 Table256;
struct Table256
{
    __m512i part[4];
};

S0_INLINE Table256 table256(const uint8_t* table)
{
    Table256 t;
    _Pragma("clang loop unroll(full)") for (uint32_t q = 0; q < 4; q += 1)
    {
        t.part[q] = _mm512_loadu_si512(table + 64u * q);
    }
    return t;
}

S0_INLINE __m512i table256_at(const Table256* t, __m512i x)
{
#ifdef __AVX512VBMI__
    const __m512i low = _mm512_permutex2var_epi8(t->part[0], x, t->part[1]);
    const __m512i high = _mm512_permutex2var_epi8(t->part[2], x, t->part[3]);
    return _mm512_mask_blend_epi8(_mm512_movepi8_mask(x), low, high);
#else
    // Even and odd bytes: the pair of table bytes that index >> 1 names, then the one of them that bit 0 does.
    const __m512i low_byte = _mm512_set1_epi16(0xFF);
    const __m512i eight = _mm512_set1_epi16(8);
    __m512i half[2];
    _Pragma("clang loop unroll(full)") for (uint32_t odd = 0; odd < 2; odd += 1)
    {
        const __m512i w = odd != 0 ? _mm512_srli_epi16(x, 8) : _mm512_and_si512(x, low_byte);
        const __m512i at = _mm512_srli_epi16(w, 1);
        const __mmask32 top = _mm512_test_epi16_mask(w, _mm512_set1_epi16(0x80));
        const __m512i low = _mm512_permutex2var_epi16(t->part[0], at, t->part[1]);
        const __m512i high = _mm512_permutex2var_epi16(t->part[2], at, t->part[3]);
        const __m512i pair = _mm512_mask_blend_epi16(top, low, high);
        const __m512i shift = _mm512_and_si512(_mm512_slli_epi16(w, 3), eight);
        half[odd] = _mm512_srlv_epi16(pair, shift);
    }
    return _mm512_mask_blend_epi8(UINT64_C(0xAAAAAAAAAAAAAAAA), half[0], _mm512_slli_epi16(half[1], 8));
#endif
}

#define CLASSIFY_TURN(all) \
    do \
    { \
        const __m512i x = (all) ? _mm512_loadu_si512(in + i) : _mm512_maskz_loadu_epi8(k, in + i); \
        const __m512i y = table256_at(&t, x); \
        if (all) \
        { \
            _mm512_storeu_si512(out + i, y); \
        } \
        else \
        { \
            _mm512_mask_storeu_epi8(out + i, k, y); \
        } \
    } while (0)
FORMS(classify, 64, void, (uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n),
      const Table256 t = table256(table);, CLASSIFY_TURN, out[i] = table[in[i]])

// Held out: bytes kept where another array's are over a limit.
#define KEEP_TURN(all) \
    do \
    { \
        const __m512i x = (all) ? _mm512_loadu_si512(a + i) : _mm512_maskz_loadu_epi8(k, a + i); \
        const __m512i y = (all) ? _mm512_loadu_si512(b + i) : _mm512_maskz_loadu_epi8(k, b + i); \
        const __m512i z = _mm512_maskz_mov_epi8(_mm512_cmpgt_epu8_mask(x, vt), y); \
        if (all) \
        { \
            _mm512_storeu_si512(out + i, z); \
        } \
        else \
        { \
            _mm512_mask_storeu_epi8(out + i, k, z); \
        } \
    } while (0)
FORMS(keep, 64, void, (uint8_t* restrict out, const uint8_t* restrict a, const uint8_t* restrict b, uint8_t t, size_t n),
      const __m512i vt = _mm512_set1_epi8((char)t);, KEEP_TURN, out[i] = a[i] > t ? b[i] : 0u)

// Held out: a cubic in doubles.
S0_INLINE __m512d poly_of(__m512d x, const __m512d c[4])
{
    __m512d y = _mm512_fmadd_pd(c[3], x, c[2]);
    y = _mm512_fmadd_pd(y, x, c[1]);
    return _mm512_fmadd_pd(y, x, c[0]);
}

#define POLY_SETUP const __m512d vc[4] = { _mm512_set1_pd(c[0]), _mm512_set1_pd(c[1]), _mm512_set1_pd(c[2]), _mm512_set1_pd(c[3]) };
#define POLY_TURN(all) \
    do \
    { \
        const __m512d y = poly_of((all) ? _mm512_loadu_pd(x + i) : _mm512_maskz_loadu_pd((__mmask8)k, x + i), vc); \
        if (all) \
        { \
            _mm512_storeu_pd(out + i, y); \
        } \
        else \
        { \
            _mm512_mask_storeu_pd(out + i, (__mmask8)k, y); \
        } \
    } while (0)
#define POLY_PARAMS (double* restrict out, const double* restrict x, const double* restrict c, size_t n)
FORMS(poly, 8, void, POLY_PARAMS, POLY_SETUP, POLY_TURN, double y = c[3]; y = y * x[i] + c[2]; y = y * x[i] + c[1]; out[i] = y * x[i] + c[0])

// The cubic in four registers, 32 lanes.
#define POLY4_TURN(all) \
    _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < 4; r += 1) \
    { \
        const __mmask8 kr = (__mmask8)(k >> (8u * r)); \
        const __m512d y = poly_of((all) ? _mm512_loadu_pd(x + i + 8u * r) : _mm512_maskz_loadu_pd(kr, x + i + 8u * r), vc); \
        if (all) \
        { \
            _mm512_storeu_pd(out + i + 8u * r, y); \
        } \
        else \
        { \
            _mm512_mask_storeu_pd(out + i + 8u * r, kr, y); \
        } \
    }

S0_KERNEL void poly_mc_32 POLY_PARAMS
{
    uint64_t k = 0;
    size_t i = 0;
    POLY_SETUP
    for (const size_t whole = n & ~(size_t)31; i < whole; i += 32)
    {
        POLY4_TURN(true);
    }
    if (i < n)
    {
        k = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i));
        POLY4_TURN(false);
    }
}

S0_KERNEL void poly_sk_32 POLY_PARAMS
{
    uint64_t k = 0;
    size_t i = 0;
    POLY_SETUP
    for (const size_t whole = n & ~(size_t)31; i < whole; i += 32)
    {
        POLY4_TURN(true);
    }
    const size_t left = n - i;
    k = _bzhi_u64(UINT64_MAX, (uint32_t)left);
    _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < 4; r += 1)
    {
        if (left <= 8u * r)
        {
            break;
        }
        const __mmask8 kr = (__mmask8)(k >> (8u * r));
        _mm512_mask_storeu_pd(out + i + 8u * r, kr, poly_of(_mm512_maskz_loadu_pd(kr, x + i + 8u * r), vc));
    }
}

S0_KERNEL void poly_nt_32 POLY_PARAMS
{
    uint64_t k = 0;
    size_t i = 0;
    POLY_SETUP
    for (const size_t whole = n & ~(size_t)31; i < whole; i += 32)
    {
        POLY4_TURN(true);
    }
    for (; i < n; i += 8)
    {
        k = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i));
        POLY_TURN(false);
    }
}

// ---------------------------------------------------------------- for S4: byte work done in bytes and 16-bit halves

S0_KERNEL uint32_t sum_bytes(uint32_t s, const uint8_t* restrict a, size_t n)
{
    __m512i acc = _mm512_setzero_si512();
    for (size_t i = 0; i < n; i += 64)
    {
        const __mmask64 k = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i < 64u ? n - i : 64u));
        acc = _mm512_add_epi64(acc, _mm512_sad_epu8(_mm512_maskz_loadu_epi8(k, a + i), _mm512_setzero_si512()));
    }
    return s + (uint32_t)_mm512_reduce_add_epi64(acc);
}

S0_KERNEL void blend_bytes(uint8_t* restrict out, const uint8_t* restrict a, const uint8_t* restrict b, uint32_t w, size_t n)
{
    const __m512i vw = _mm512_set1_epi16((short)w);
    const __m512i vv = _mm512_set1_epi16((short)(256u - w));
    const __m512i low = _mm512_set1_epi16(0xFF);
    for (size_t i = 0; i < n; i += 64)
    {
        const __mmask64 k = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i < 64u ? n - i : 64u));
        const __m512i x = _mm512_maskz_loadu_epi8(k, a + i);
        const __m512i y = _mm512_maskz_loadu_epi8(k, b + i);
        const __m512i even = _mm512_add_epi16(_mm512_mullo_epi16(_mm512_and_si512(x, low), vw), _mm512_mullo_epi16(_mm512_and_si512(y, low), vv));
        const __m512i odd = _mm512_add_epi16(_mm512_mullo_epi16(_mm512_srli_epi16(x, 8), vw), _mm512_mullo_epi16(_mm512_srli_epi16(y, 8), vv));
        const __m512i z = _mm512_mask_blend_epi8(UINT64_C(0xAAAAAAAAAAAAAAAA), _mm512_srli_epi16(even, 8), odd);
        _mm512_mask_storeu_epi8(out + i, k, z);
    }
}
