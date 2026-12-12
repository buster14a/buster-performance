// Hand-written AVX-512 forms of plain.c's loops, each giving the plain loop's bytes (main.c checks).
// Compiled twice like plain.c: fused (clang's default contraction) and -ffp-contract=off -DSUFFIX=_nofma -DFUSED=0.
#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef SUFFIX
#define SUFFIX
#endif
#ifndef FUSED
#define FUSED 1
#endif
#define NAME2(a, b) a##b
#define NAME1(a, b) NAME2(a, b)
#define NAME(a) NAME1(a, SUFFIX)
#define NOINLINE __attribute__((noinline))

#if FUSED
#define MADD_PS(a, b, acc) _mm512_fmadd_ps(a, b, acc)
#define MADD_PD(a, b, acc) _mm512_fmadd_pd(a, b, acc)
#else
#define MADD_PS(a, b, acc) _mm512_add_ps(acc, _mm512_mul_ps(a, b))
#define MADD_PD(a, b, acc) _mm512_add_pd(acc, _mm512_mul_pd(a, b))
#endif

// Matrix product with no allocation: tiles of 6 rows by 32 columns of chains, k in blocks of `block` so that the rows
// of b a tile reads stay in the cache; a block after the first starts from c's partial sums, so each c[i][j] is still
// one chain over k = 0, 1, 2, ... The last columns of a row take masked loads and stores, the last rows a shorter tile.
static inline __attribute__((always_inline)) void NAME(tile_f32)(size_t n, const float* restrict a, const float* restrict b, float* restrict c, size_t i, size_t rows, size_t j, __mmask16 m0, __mmask16 m1, size_t k0, size_t k1)
{
    __m512 s[6][2];
    for (size_t r = 0; r < rows; r += 1)
    {
        s[r][0] = k0 == 0 ? _mm512_setzero_ps() : _mm512_maskz_loadu_ps(m0, c + (i + r) * n + j);
        s[r][1] = k0 == 0 || m1 == 0 ? _mm512_setzero_ps() : _mm512_maskz_loadu_ps(m1, c + (i + r) * n + j + 16);
    }
    for (size_t k = k0; k < k1; k += 1)
    {
        const __m512 b0 = _mm512_maskz_loadu_ps(m0, b + k * n + j);
        const __m512 b1 = m1 == 0 ? _mm512_setzero_ps() : _mm512_maskz_loadu_ps(m1, b + k * n + j + 16);
        for (size_t r = 0; r < rows; r += 1)
        {
            const __m512 x = _mm512_set1_ps(a[(i + r) * n + k]);
            s[r][0] = MADD_PS(x, b0, s[r][0]);
            s[r][1] = MADD_PS(x, b1, s[r][1]);
        }
    }
    for (size_t r = 0; r < rows; r += 1)
    {
        _mm512_mask_storeu_ps(c + (i + r) * n + j, m0, s[r][0]);
        if (m1 != 0)
        {
            _mm512_mask_storeu_ps(c + (i + r) * n + j + 16, m1, s[r][1]);
        }
    }
}

NOINLINE void NAME(hand_matmul_f32)(size_t n, const float* restrict a, const float* restrict b, float* restrict c, size_t block)
{
    for (size_t j = 0; j < n; j += 32)
    {
        const size_t columns = n - j < 32 ? n - j : 32;
        const __mmask16 m0 = columns >= 16 ? 0xFFFFu : (__mmask16)((1u << columns) - 1u);
        const __mmask16 m1 = columns >= 32 ? 0xFFFFu : columns > 16 ? (__mmask16)((1u << (columns - 16)) - 1u) : 0u;
        for (size_t k0 = 0; k0 < n; k0 += block)
        {
            const size_t k1 = k0 + block < n ? k0 + block : n;
            size_t i = 0;
            if (columns == 32)
            {
                for (; i + 6 <= n; i += 6)
                {
                    NAME(tile_f32)(n, a, b, c, i, 6, j, 0xFFFFu, 0xFFFFu, k0, k1);
                }
            }
            for (; i < n; i += 6)
            {
                NAME(tile_f32)(n, a, b, c, i, n - i < 6 ? n - i : 6, j, m0, m1, k0, k1);
            }
        }
    }
}

// The same for double: tiles of 6 rows by 16 columns.
static inline __attribute__((always_inline)) void NAME(tile_f64)(size_t n, const double* restrict a, const double* restrict b, double* restrict c, size_t i, size_t rows, size_t j, __mmask8 m0, __mmask8 m1, size_t k0, size_t k1)
{
    __m512d s[6][2];
    for (size_t r = 0; r < rows; r += 1)
    {
        s[r][0] = k0 == 0 ? _mm512_setzero_pd() : _mm512_maskz_loadu_pd(m0, c + (i + r) * n + j);
        s[r][1] = k0 == 0 || m1 == 0 ? _mm512_setzero_pd() : _mm512_maskz_loadu_pd(m1, c + (i + r) * n + j + 8);
    }
    for (size_t k = k0; k < k1; k += 1)
    {
        const __m512d b0 = _mm512_maskz_loadu_pd(m0, b + k * n + j);
        const __m512d b1 = m1 == 0 ? _mm512_setzero_pd() : _mm512_maskz_loadu_pd(m1, b + k * n + j + 8);
        for (size_t r = 0; r < rows; r += 1)
        {
            const __m512d x = _mm512_set1_pd(a[(i + r) * n + k]);
            s[r][0] = MADD_PD(x, b0, s[r][0]);
            s[r][1] = MADD_PD(x, b1, s[r][1]);
        }
    }
    for (size_t r = 0; r < rows; r += 1)
    {
        _mm512_mask_storeu_pd(c + (i + r) * n + j, m0, s[r][0]);
        if (m1 != 0)
        {
            _mm512_mask_storeu_pd(c + (i + r) * n + j + 8, m1, s[r][1]);
        }
    }
}

NOINLINE void NAME(hand_matmul_f64)(size_t n, const double* restrict a, const double* restrict b, double* restrict c, size_t block)
{
    for (size_t j = 0; j < n; j += 16)
    {
        const size_t columns = n - j < 16 ? n - j : 16;
        const __mmask8 m0 = columns >= 8 ? 0xFFu : (__mmask8)((1u << columns) - 1u);
        const __mmask8 m1 = columns >= 16 ? 0xFFu : columns > 8 ? (__mmask8)((1u << (columns - 8)) - 1u) : 0u;
        for (size_t k0 = 0; k0 < n; k0 += block)
        {
            const size_t k1 = k0 + block < n ? k0 + block : n;
            size_t i = 0;
            if (columns == 16)
            {
                for (; i + 6 <= n; i += 6)
                {
                    NAME(tile_f64)(n, a, b, c, i, 6, j, 0xFFu, 0xFFu, k0, k1);
                }
            }
            for (; i < n; i += 6)
            {
                NAME(tile_f64)(n, a, b, c, i, n - i < 6 ? n - i : 6, j, m0, m1, k0, k1);
            }
        }
    }
}

// Matrix times vector: the rows' elements are not contiguous across rows, so the chains stay scalar: eight rows at
// once, each its own chain.
NOINLINE void NAME(hand_matvec_f32)(size_t n, const float* restrict a, const float* restrict x, float* restrict y)
{
    size_t i = 0;
    for (; i + 8 <= n; i += 8)
    {
        const float* r = a + i * n;
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f, s4 = 0.0f, s5 = 0.0f, s6 = 0.0f, s7 = 0.0f;
        for (size_t k = 0; k < n; k += 1)
        {
            const float v = x[k];
            s0 += r[k] * v;
            s1 += r[n + k] * v;
            s2 += r[2 * n + k] * v;
            s3 += r[3 * n + k] * v;
            s4 += r[4 * n + k] * v;
            s5 += r[5 * n + k] * v;
            s6 += r[6 * n + k] * v;
            s7 += r[7 * n + k] * v;
        }
        y[i] = s0;
        y[i + 1] = s1;
        y[i + 2] = s2;
        y[i + 3] = s3;
        y[i + 4] = s4;
        y[i + 5] = s5;
        y[i + 6] = s6;
        y[i + 7] = s7;
    }
    for (; i < n; i += 1)
    {
        float s = 0.0f;
        for (size_t k = 0; k < n; k += 1)
        {
            s += a[i * n + k] * x[k];
        }
        y[i] = s;
    }
}

// FIR: 128 consecutive outputs at once, eight registers of sixteen chains; x[i + j] is contiguous across outputs.
NOINLINE void NAME(hand_fir_f32)(float* restrict y, const float* restrict x, const float* restrict h, size_t outputs, size_t taps)
{
    size_t i = 0;
    for (; i + 128 <= outputs; i += 128)
    {
        __m512 s[8];
        for (size_t m = 0; m < 8; m += 1)
        {
            s[m] = _mm512_setzero_ps();
        }
        for (size_t j = 0; j < taps; j += 1)
        {
            const __m512 tap = _mm512_set1_ps(h[j]);
            for (size_t m = 0; m < 8; m += 1)
            {
                s[m] = MADD_PS(tap, _mm512_loadu_ps(x + i + 16 * m + j), s[m]);
            }
        }
        for (size_t m = 0; m < 8; m += 1)
        {
            _mm512_storeu_ps(y + i + 16 * m, s[m]);
        }
    }
    for (; i < outputs; i += 1)
    {
        float sum = 0.0f;
        for (size_t j = 0; j < taps; j += 1)
        {
            sum += h[j] * x[i + j];
        }
        y[i] = sum;
    }
}

#if FUSED
// ---------------------------------------------------------------------------------------------------------------
// Table CRC-32 by carry-less multiplication: four 64-byte registers folded 256 bytes a step, then to one register,
// to 128 bits, and reduced; the bytes left go through the table. Raw state in, raw state out, as the table loop.
// x^n mod P for the reflected CRC-32 polynomial, bit-reflected and shifted left by one: the form the folds multiply by.
static uint64_t crc_constant(unsigned n)
{
    uint32_t r = 1;
    for (unsigned i = 0; i < n; i += 1)
    {
        r = (r << 1) ^ ((r & 0x80000000u) != 0 ? 0x04C11DB7u : 0u);
    }
    uint32_t reflected = 0;
    for (unsigned bit = 0; bit < 32; bit += 1)
    {
        reflected |= ((r >> bit) & 1u) << (31 - bit);
    }
    return (uint64_t)reflected << 1;
}

static inline __m128i crc_fold128(__m128i x, __m128i k)
{
    return _mm_xor_si128(_mm_clmulepi64_si128(x, k, 0x00), _mm_clmulepi64_si128(x, k, 0x11));
}

static inline __m512i crc_fold512(__m512i x, __m512i k)
{
    return _mm512_xor_si512(_mm512_clmulepi64_epi128(x, k, 0x00), _mm512_clmulepi64_epi128(x, k, 0x11));
}

// The fold constants, computed once (a compiler would emit them as data): for 2,048, 512 and 128 bits of distance.
static uint64_t crc_k2048[2];
static uint64_t crc_k512[2];
static uint64_t crc_k128[2];

// Fills the constants; returns 0 if the derivation disagrees with the published 128-bit ones.
int hand_crc_constants_ok(void)
{
    crc_k2048[0] = crc_constant(2048 + 32);
    crc_k2048[1] = crc_constant(2048 - 32);
    crc_k512[0] = crc_constant(512 + 32);
    crc_k512[1] = crc_constant(512 - 32);
    crc_k128[0] = crc_constant(128 + 32);
    crc_k128[1] = crc_constant(128 - 32);
    return crc_k128[0] == UINT64_C(0x1751997d0) && crc_k128[1] == UINT64_C(0x0ccaa009e);
}

NOINLINE uint32_t hand_crc(const uint32_t* restrict table, uint32_t crc, const uint8_t* restrict p, size_t n)
{
    if (n >= 16)
    {
        const __m128i k128 = _mm_loadu_si128((const __m128i*)crc_k128);
        __m128i x;
        if (n >= 256)
        {
            const __m512i k2048 = _mm512_broadcast_i32x4(_mm_loadu_si128((const __m128i*)crc_k2048));
            const __m512i k512 = _mm512_broadcast_i32x4(_mm_loadu_si128((const __m128i*)crc_k512));
            __m512i z0 = _mm512_xor_si512(_mm512_loadu_si512(p), _mm512_zextsi128_si512(_mm_cvtsi32_si128((int)crc)));
            __m512i z1 = _mm512_loadu_si512(p + 64);
            __m512i z2 = _mm512_loadu_si512(p + 128);
            __m512i z3 = _mm512_loadu_si512(p + 192);
            p += 256;
            n -= 256;
            while (n >= 256)
            {
                z0 = _mm512_xor_si512(crc_fold512(z0, k2048), _mm512_loadu_si512(p));
                z1 = _mm512_xor_si512(crc_fold512(z1, k2048), _mm512_loadu_si512(p + 64));
                z2 = _mm512_xor_si512(crc_fold512(z2, k2048), _mm512_loadu_si512(p + 128));
                z3 = _mm512_xor_si512(crc_fold512(z3, k2048), _mm512_loadu_si512(p + 192));
                p += 256;
                n -= 256;
            }
            z1 = _mm512_xor_si512(crc_fold512(z0, k512), z1);
            z2 = _mm512_xor_si512(crc_fold512(z1, k512), z2);
            z3 = _mm512_xor_si512(crc_fold512(z2, k512), z3);
            x = _mm512_extracti32x4_epi32(z3, 0);
            x = _mm_xor_si128(crc_fold128(x, k128), _mm512_extracti32x4_epi32(z3, 1));
            x = _mm_xor_si128(crc_fold128(x, k128), _mm512_extracti32x4_epi32(z3, 2));
            x = _mm_xor_si128(crc_fold128(x, k128), _mm512_extracti32x4_epi32(z3, 3));
        }
        else
        {
            x = _mm_xor_si128(_mm_loadu_si128((const __m128i*)p), _mm_cvtsi32_si128((int)crc));
            p += 16;
            n -= 16;
        }
        while (n >= 16)
        {
            x = _mm_xor_si128(crc_fold128(x, k128), _mm_loadu_si128((const __m128i*)p));
            p += 16;
            n -= 16;
        }
        // 128 bits to 64, to 32 (the published reduction for this polynomial).
        const __m128i low32 = _mm_setr_epi32(~0, 0, ~0, 0);
        __m128i t = _mm_clmulepi64_si128(x, k128, 0x10);
        x = _mm_xor_si128(_mm_srli_si128(x, 8), t);
        t = _mm_srli_si128(x, 4);
        x = _mm_and_si128(x, low32);
        x = _mm_clmulepi64_si128(x, _mm_set_epi64x(0, (long long)UINT64_C(0x163cd6124)), 0x00);
        x = _mm_xor_si128(x, t);
        const __m128i poly = _mm_set_epi64x((long long)UINT64_C(0x1f7011641), (long long)UINT64_C(0x1db710641));
        t = _mm_and_si128(x, low32);
        t = _mm_clmulepi64_si128(t, poly, 0x10);
        t = _mm_and_si128(t, low32);
        t = _mm_clmulepi64_si128(t, poly, 0x00);
        x = _mm_xor_si128(x, t);
        crc = (uint32_t)_mm_extract_epi32(x, 1);
    }
    for (size_t i = 0; i < n; i += 1)
    {
        crc = table[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    }
    return crc;
}

// Compaction of bytes (64 lanes) and of 64-bit elements (8 lanes): register compress, masked store of the kept lanes.
NOINLINE size_t hand_compact_u8(uint8_t* restrict out, const uint8_t* restrict in, size_t n, uint8_t t)
{
    const __m512i vt = _mm512_set1_epi8((char)t);
    size_t k = 0;
    size_t i = 0;
    for (; i + 64 <= n; i += 64)
    {
        const __m512i x = _mm512_loadu_si512(in + i);
        const __mmask64 m = _mm512_cmplt_epu8_mask(x, vt);
        const unsigned count = (unsigned)_mm_popcnt_u64(m);
        _mm512_mask_storeu_epi8(out + k, _bzhi_u64(~UINT64_C(0), count), _mm512_maskz_compress_epi8(m, x));
        k += count;
    }
    for (; i < n; i += 1)
    {
        if (in[i] < t)
        {
            out[k++] = in[i];
        }
    }
    return k;
}

NOINLINE size_t hand_compact_u64(uint64_t* restrict out, const uint64_t* restrict in, size_t n, uint64_t t)
{
    const __m512i vt = _mm512_set1_epi64((long long)t);
    size_t k = 0;
    size_t i = 0;
    for (; i + 8 <= n; i += 8)
    {
        const __m512i x = _mm512_loadu_si512(in + i);
        const __mmask8 m = _mm512_cmplt_epu64_mask(x, vt);
        const unsigned count = (unsigned)_mm_popcnt_u32(m);
        _mm512_mask_storeu_epi64(out + k, (__mmask8)_bzhi_u32(0xFFu, count), _mm512_maskz_compress_epi64(m, x));
        k += count;
    }
    for (; i < n; i += 1)
    {
        if (in[i] < t)
        {
            out[k++] = in[i];
        }
    }
    return k;
}

// A 64-byte table is one register; a 256-byte table is four, two permutes and a blend on the index's top bit.
NOINLINE void hand_lut64(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n)
{
    const __m512i t = _mm512_loadu_si512(table);
    const __m512i low = _mm512_set1_epi8(63);
    size_t i = 0;
    for (; i + 64 <= n; i += 64)
    {
        _mm512_storeu_si512(out + i, _mm512_permutexvar_epi8(_mm512_and_si512(_mm512_loadu_si512(in + i), low), t));
    }
    for (; i < n; i += 1)
    {
        out[i] = table[in[i] & 63u];
    }
}

NOINLINE void hand_lut256(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n)
{
    const __m512i t0 = _mm512_loadu_si512(table);
    const __m512i t1 = _mm512_loadu_si512(table + 64);
    const __m512i t2 = _mm512_loadu_si512(table + 128);
    const __m512i t3 = _mm512_loadu_si512(table + 192);
    size_t i = 0;
    for (; i + 64 <= n; i += 64)
    {
        const __m512i index = _mm512_loadu_si512(in + i);
        const __m512i lower = _mm512_permutex2var_epi8(t0, index, t1);
        const __m512i upper = _mm512_permutex2var_epi8(t2, index, t3);
        _mm512_storeu_si512(out + i, _mm512_mask_blend_epi8(_mm512_movepi8_mask(index), lower, upper));
    }
    for (; i < n; i += 1)
    {
        out[i] = table[in[i]];
    }
}
#endif
