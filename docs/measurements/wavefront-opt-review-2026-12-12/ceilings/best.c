// Hand-written AVX-512 forms of naive.c's loops: the code the design issue (buster#4964) says its engines would emit,
// written by hand to measure the ceiling on the 9700X. Each gives naive.c's result exactly (main.c checks).
// Compiled with: clang -O3 -march=znver5
#include <immintrin.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define NOINLINE __attribute__((noinline))

// Stream compaction: register-form vpcompressd, then a masked store of exactly the kept lanes, so that no byte the
// plain loop leaves alone is written.
NOINLINE size_t best_compact_masked(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    const __m512i vt = _mm512_set1_epi32((int)t);
    size_t k = 0;
    size_t i = 0;
    for (; i + 16 <= n; i += 16)
    {
        const __m512i x = _mm512_loadu_si512(in + i);
        const __mmask16 m = _mm512_cmplt_epu32_mask(x, vt);
        const __m512i packed = _mm512_maskz_compress_epi32(m, x);
        const unsigned count = (unsigned)_mm_popcnt_u32(m);
        _mm512_mask_storeu_epi32(out + k, (__mmask16)_bzhi_u32(0xFFFFu, count), packed);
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

// The same with a whole-vector store: it writes up to 15 elements past the kept ones, which the plain loop never
// does. Legal only where the compiler proves `out` has that room and that nothing reads it: measured to price the
// masked store.
NOINLINE size_t best_compact_fullstore(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    const __m512i vt = _mm512_set1_epi32((int)t);
    size_t k = 0;
    size_t i = 0;
    for (; i + 16 <= n; i += 16)
    {
        const __m512i x = _mm512_loadu_si512(in + i);
        const __mmask16 m = _mm512_cmplt_epu32_mask(x, vt);
        _mm512_storeu_si512(out + k, _mm512_maskz_compress_epi32(m, x));
        k += (unsigned)_mm_popcnt_u32(m);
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

// Early exit over a pointer of unknown extent: only aligned 64-byte blocks that hold a byte the plain loop reads, so
// no load crosses into a page the plain loop does not touch.
NOINLINE size_t best_find(const uint8_t* p, size_t n, uint8_t c)
{
    size_t result = n;
    if (n != 0)
    {
        const __m512i vc = _mm512_set1_epi8((char)c);
        const unsigned offset = (unsigned)((uintptr_t)p & 63u);
        const uint8_t* block = p - offset;
        uint64_t m = _mm512_cmpeq_epi8_mask(_mm512_load_si512(block), vc) >> offset;
        size_t i = 0;
        if (m == 0)
        {
            i = 64u - offset;
            while (i < n)
            {
                m = _mm512_cmpeq_epi8_mask(_mm512_load_si512(p + i), vc);
                if (m != 0)
                {
                    break;
                }
                i += 64;
            }
        }
        if (m != 0)
        {
            const size_t hit = i + (size_t)_tzcnt_u64(m);
            result = hit < n ? hit : n;
        }
    }
    return result;
}

// The same, four aligned blocks a branch once the pointer is 256-byte aligned (a 256-byte aligned block stays in its
// page too).
NOINLINE size_t best_find_x4(const uint8_t* p, size_t n, uint8_t c)
{
    size_t result = n;
    if (n != 0)
    {
        const __m512i vc = _mm512_set1_epi8((char)c);
        const unsigned offset = (unsigned)((uintptr_t)p & 63u);
        uint64_t m = _mm512_cmpeq_epi8_mask(_mm512_load_si512(p - offset), vc) >> offset;
        size_t i = 0;
        if (m == 0)
        {
            i = 64u - offset;
            while (i < n && (((uintptr_t)(p + i)) & 255u) != 0)
            {
                m = _mm512_cmpeq_epi8_mask(_mm512_load_si512(p + i), vc);
                if (m != 0)
                {
                    break;
                }
                i += 64;
            }
            while (m == 0 && i < n)
            {
                const __mmask64 m0 = _mm512_cmpeq_epi8_mask(_mm512_load_si512(p + i), vc);
                const __mmask64 m1 = _mm512_cmpeq_epi8_mask(_mm512_load_si512(p + i + 64), vc);
                const __mmask64 m2 = _mm512_cmpeq_epi8_mask(_mm512_load_si512(p + i + 128), vc);
                const __mmask64 m3 = _mm512_cmpeq_epi8_mask(_mm512_load_si512(p + i + 192), vc);
                if (_kortestz_mask64_u8(_kor_mask64(m0, m1), _kor_mask64(m2, m3)) == 0)
                {
                    if (m0 != 0)
                    {
                        m = m0;
                    }
                    else if (m1 != 0)
                    {
                        m = m1;
                        i += 64;
                    }
                    else if (m2 != 0)
                    {
                        m = m2;
                        i += 128;
                    }
                    else
                    {
                        m = m3;
                        i += 192;
                    }
                    break;
                }
                i += 256;
            }
        }
        if (m != 0)
        {
            const size_t hit = i + (size_t)_tzcnt_u64(m);
            result = hit < n ? hit : n;
        }
    }
    return result;
}

// Prefix sum of 32-bit integers: four shift-and-add steps in the register, the block's total added to the carry off
// the store's path.
NOINLINE void best_prefix_u32(uint32_t* a, size_t n)
{
    const __m512i zero = _mm512_setzero_si512();
    const __m512i last = _mm512_set1_epi32(15);
    __m512i carry = zero;
    size_t i = 0;
    for (; i + 16 <= n; i += 16)
    {
        __m512i x = _mm512_loadu_si512(a + i);
        x = _mm512_add_epi32(x, _mm512_alignr_epi32(x, zero, 15));
        x = _mm512_add_epi32(x, _mm512_alignr_epi32(x, zero, 14));
        x = _mm512_add_epi32(x, _mm512_alignr_epi32(x, zero, 12));
        x = _mm512_add_epi32(x, _mm512_alignr_epi32(x, zero, 8));
        _mm512_storeu_si512(a + i, _mm512_add_epi32(x, carry));
        carry = _mm512_add_epi32(carry, _mm512_permutexvar_epi32(last, x));
    }
    uint32_t sum = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(carry));
    for (; i < n; i += 1)
    {
        sum += a[i];
        a[i] = sum;
    }
}

// Prefix sum of bytes: six steps over 64 lanes, each a byte permute with zero fill.
NOINLINE void best_prefix_u8(uint8_t* a, size_t n)
{
    uint8_t index[6][64];
    __mmask64 keep[6];
    for (unsigned step = 0; step < 6; step += 1)
    {
        const unsigned shift = 1u << step;
        for (unsigned lane = 0; lane < 64; lane += 1)
        {
            index[step][lane] = (uint8_t)(lane >= shift ? lane - shift : 0);
        }
        keep[step] = ~UINT64_C(0) << shift;
    }
    const __m512i i1 = _mm512_loadu_si512(index[0]);
    const __m512i i2 = _mm512_loadu_si512(index[1]);
    const __m512i i4 = _mm512_loadu_si512(index[2]);
    const __m512i i8 = _mm512_loadu_si512(index[3]);
    const __m512i i16 = _mm512_loadu_si512(index[4]);
    const __m512i i32 = _mm512_loadu_si512(index[5]);
    const __m512i last = _mm512_set1_epi8(63);
    __m512i carry = _mm512_setzero_si512();
    size_t i = 0;
    for (; i + 64 <= n; i += 64)
    {
        __m512i x = _mm512_loadu_si512(a + i);
        x = _mm512_add_epi8(x, _mm512_maskz_permutexvar_epi8(keep[0], i1, x));
        x = _mm512_add_epi8(x, _mm512_maskz_permutexvar_epi8(keep[1], i2, x));
        x = _mm512_add_epi8(x, _mm512_maskz_permutexvar_epi8(keep[2], i4, x));
        x = _mm512_add_epi8(x, _mm512_maskz_permutexvar_epi8(keep[3], i8, x));
        x = _mm512_add_epi8(x, _mm512_maskz_permutexvar_epi8(keep[4], i16, x));
        x = _mm512_add_epi8(x, _mm512_maskz_permutexvar_epi8(keep[5], i32, x));
        _mm512_storeu_si512(a + i, _mm512_add_epi8(x, carry));
        carry = _mm512_add_epi8(carry, _mm512_permutexvar_epi8(last, x));
    }
    uint8_t sum = (uint8_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(carry));
    for (; i < n; i += 1)
    {
        sum = (uint8_t)(sum + a[i]);
        a[i] = sum;
    }
}

// Histogram of bytes: four private tables, merged at the end.
NOINLINE void best_hist(uint32_t* restrict h, const uint8_t* restrict p, size_t n)
{
    uint32_t t[4][256] __attribute__((aligned(64)));
    memset(t, 0, sizeof(t));
    size_t i = 0;
    for (; i + 8 <= n; i += 8)
    {
        uint64_t w;
        memcpy(&w, p + i, 8);
        t[0][w & 0xFFu] += 1;
        t[1][(w >> 8) & 0xFFu] += 1;
        t[2][(w >> 16) & 0xFFu] += 1;
        t[3][(w >> 24) & 0xFFu] += 1;
        t[0][(w >> 32) & 0xFFu] += 1;
        t[1][(w >> 40) & 0xFFu] += 1;
        t[2][(w >> 48) & 0xFFu] += 1;
        t[3][w >> 56] += 1;
    }
    for (; i < n; i += 1)
    {
        t[0][p[i]] += 1;
    }
    for (unsigned b = 0; b < 256; b += 16)
    {
        __m512i sum = _mm512_loadu_si512(h + b);
        sum = _mm512_add_epi32(sum, _mm512_load_si512(t[0] + b));
        sum = _mm512_add_epi32(sum, _mm512_load_si512(t[1] + b));
        sum = _mm512_add_epi32(sum, _mm512_load_si512(t[2] + b));
        sum = _mm512_add_epi32(sum, _mm512_load_si512(t[3] + b));
        _mm512_storeu_si512(h + b, sum);
    }
}

// A 16-entry table in a register.
static const uint8_t hex_digits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
NOINLINE void best_lut16(uint8_t* restrict out, const uint8_t* restrict in, size_t n)
{
    const __m512i table = _mm512_broadcast_i32x4(_mm_loadu_si128((const __m128i*)hex_digits));
    const __m512i low = _mm512_set1_epi8(15);
    size_t i = 0;
    for (; i + 64 <= n; i += 64)
    {
        _mm512_storeu_si512(out + i, _mm512_shuffle_epi8(table, _mm512_and_si512(_mm512_loadu_si512(in + i), low)));
    }
    for (; i < n; i += 1)
    {
        out[i] = hex_digits[in[i] & 15u];
    }
}

// Matrix product in the plain loop's order of additions: every c[i][j] is one chain of fused multiply-adds over
// k = 0, 1, 2, ... starting from +0.0, as `s += a[i][k] * b[k][j]` is under clang's default contraction. Twelve
// chains run at once (6 rows by 32 columns). A's rows are packed six to a panel, B's columns 32 to a panel.
// `n` must be a multiple of 96.
NOINLINE void best_matmul(size_t n, const float* restrict a, const float* restrict b, float* restrict c, float* restrict pack_a, float* restrict pack_b)
{
    for (size_t i = 0; i < n; i += 6)
    {
        float* panel = pack_a + i * n;
        for (size_t k = 0; k < n; k += 1)
        {
            for (size_t r = 0; r < 6; r += 1)
            {
                panel[k * 6 + r] = a[(i + r) * n + k];
            }
        }
    }
    for (size_t j = 0; j < n; j += 32)
    {
        for (size_t k = 0; k < n; k += 1)
        {
            _mm512_store_ps(pack_b + k * 32, _mm512_loadu_ps(b + k * n + j));
            _mm512_store_ps(pack_b + k * 32 + 16, _mm512_loadu_ps(b + k * n + j + 16));
        }
        for (size_t i = 0; i < n; i += 6)
        {
            const float* pa = pack_a + i * n;
            __m512 s00 = _mm512_setzero_ps();
            __m512 s01 = _mm512_setzero_ps();
            __m512 s10 = _mm512_setzero_ps();
            __m512 s11 = _mm512_setzero_ps();
            __m512 s20 = _mm512_setzero_ps();
            __m512 s21 = _mm512_setzero_ps();
            __m512 s30 = _mm512_setzero_ps();
            __m512 s31 = _mm512_setzero_ps();
            __m512 s40 = _mm512_setzero_ps();
            __m512 s41 = _mm512_setzero_ps();
            __m512 s50 = _mm512_setzero_ps();
            __m512 s51 = _mm512_setzero_ps();
            for (size_t k = 0; k < n; k += 1)
            {
                const __m512 b0 = _mm512_load_ps(pack_b + k * 32);
                const __m512 b1 = _mm512_load_ps(pack_b + k * 32 + 16);
                const __m512 a0 = _mm512_set1_ps(pa[k * 6 + 0]);
                const __m512 a1 = _mm512_set1_ps(pa[k * 6 + 1]);
                const __m512 a2 = _mm512_set1_ps(pa[k * 6 + 2]);
                const __m512 a3 = _mm512_set1_ps(pa[k * 6 + 3]);
                const __m512 a4 = _mm512_set1_ps(pa[k * 6 + 4]);
                const __m512 a5 = _mm512_set1_ps(pa[k * 6 + 5]);
                s00 = _mm512_fmadd_ps(a0, b0, s00);
                s01 = _mm512_fmadd_ps(a0, b1, s01);
                s10 = _mm512_fmadd_ps(a1, b0, s10);
                s11 = _mm512_fmadd_ps(a1, b1, s11);
                s20 = _mm512_fmadd_ps(a2, b0, s20);
                s21 = _mm512_fmadd_ps(a2, b1, s21);
                s30 = _mm512_fmadd_ps(a3, b0, s30);
                s31 = _mm512_fmadd_ps(a3, b1, s31);
                s40 = _mm512_fmadd_ps(a4, b0, s40);
                s41 = _mm512_fmadd_ps(a4, b1, s41);
                s50 = _mm512_fmadd_ps(a5, b0, s50);
                s51 = _mm512_fmadd_ps(a5, b1, s51);
            }
            _mm512_storeu_ps(c + (i + 0) * n + j, s00);
            _mm512_storeu_ps(c + (i + 0) * n + j + 16, s01);
            _mm512_storeu_ps(c + (i + 1) * n + j, s10);
            _mm512_storeu_ps(c + (i + 1) * n + j + 16, s11);
            _mm512_storeu_ps(c + (i + 2) * n + j, s20);
            _mm512_storeu_ps(c + (i + 2) * n + j + 16, s21);
            _mm512_storeu_ps(c + (i + 3) * n + j, s30);
            _mm512_storeu_ps(c + (i + 3) * n + j + 16, s31);
            _mm512_storeu_ps(c + (i + 4) * n + j, s40);
            _mm512_storeu_ps(c + (i + 4) * n + j + 16, s41);
            _mm512_storeu_ps(c + (i + 5) * n + j, s50);
            _mm512_storeu_ps(c + (i + 5) * n + j + 16, s51);
        }
    }
}

// A bitonic sorting network of 16 values in one register: ten layers of permute, min, max and blend.
NOINLINE void best_sort16(uint32_t* a)
{
    const __m512i swap1 = _mm512_setr_epi32(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14);
    const __m512i swap2 = _mm512_setr_epi32(2, 3, 0, 1, 6, 7, 4, 5, 10, 11, 8, 9, 14, 15, 12, 13);
    const __m512i swap4 = _mm512_setr_epi32(4, 5, 6, 7, 0, 1, 2, 3, 12, 13, 14, 15, 8, 9, 10, 11);
    const __m512i flip4 = _mm512_setr_epi32(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
    const __m512i flip8 = _mm512_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0, 15, 14, 13, 12, 11, 10, 9, 8);
    const __m512i flip16 = _mm512_setr_epi32(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    __m512i v = _mm512_loadu_si512(a);
    __m512i w;
#define LAYER(permutation, upper) \
    w = _mm512_permutexvar_epi32(permutation, v); \
    v = _mm512_mask_blend_epi32((__mmask16)(upper), _mm512_min_epu32(v, w), _mm512_max_epu32(v, w))
    LAYER(swap1, 0xAAAA);
    LAYER(flip4, 0xCCCC);
    LAYER(swap1, 0xAAAA);
    LAYER(flip8, 0xF0F0);
    LAYER(swap2, 0xCCCC);
    LAYER(swap1, 0xAAAA);
    LAYER(flip16, 0xFF00);
    LAYER(swap4, 0xF0F0);
    LAYER(swap2, 0xCCCC);
    LAYER(swap1, 0xAAAA);
#undef LAYER
    _mm512_storeu_si512(a, v);
}
