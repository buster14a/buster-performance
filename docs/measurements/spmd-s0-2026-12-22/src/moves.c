// Gather and scatter against one move a lane, for 16 lanes of 32 bits. Indices come from a generator in ZMM registers, a
// scatter's values too, and what a gather reads ends in one, so that no arm starts from memory the others don't. With a mask,
// a lane is there with probability 1/4, freshly drawn each time, and the others' indices point at memory that can't be read
// or written. Compiled as the model is.
#include "s0.h"

// Keeps the compiler from taking an array's elements out of the vector it was stored from: a store and a load a lane is the
// cheaper way on Zen 5.
#define IN_MEMORY(array) __asm__ volatile("" : "+m"(array))

// Only the addition depends on the last draw, so the generator doesn't make a loop wait.
S0_INLINE __m512i draw(__m512i* s)
{
    *s = _mm512_add_epi32(*s, _mm512_set1_epi32((int)UINT32_C(0x9E3779B9)));
    __m512i x = _mm512_mullo_epi32(_mm512_xor_si512(*s, _mm512_srli_epi32(*s, 16)), _mm512_set1_epi32((int)UINT32_C(0x85EBCA6B)));
    x = _mm512_mullo_epi32(_mm512_xor_si512(x, _mm512_srli_epi32(x, 13)), _mm512_set1_epi32((int)UINT32_C(0xC2B2AE35)));
    return _mm512_xor_si512(x, _mm512_srli_epi32(x, 16));
}

typedef struct Draws Draws;
struct Draws
{
    __m512i index;
    __m512i mask;
};

S0_INLINE Draws seeded(uint32_t seed)
{
    Draws d;
    const __m512i iota = _mm512_setr_epi32(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
    d.index = _mm512_mullo_epi32(_mm512_add_epi32(iota, _mm512_set1_epi32((int)(seed * 16u))), _mm512_set1_epi32((int)UINT32_C(2654435761)));
    d.mask = _mm512_xor_si512(_mm512_mullo_epi32(d.index, _mm512_set1_epi32((int)UINT32_C(0x9E3779B1))), _mm512_set1_epi32(0x5A5A5A5A));
    d.mask = _mm512_mask_mov_epi32(d.mask, _mm512_testn_epi32_mask(d.mask, d.mask), iota);
    return d;
}

S0_INLINE __mmask16 a_quarter(Draws* d)
{
    return _mm512_testn_epi32_mask(draw(&d->mask), _mm512_set1_epi32(0x30000));
}

// ---------------------------------------------------------------- one gather

S0_INLINE __m512i gather_i(const uint32_t* t, __m512i at, __mmask16 k)
{
    return _mm512_mask_i32gather_epi32(_mm512_setzero_si512(), k, at, t, 4);
}

// Every lane by a load, four to a register.
S0_INLINE __m512i gather_all_m(const uint32_t* t, __m512i at)
{
    uint32_t i[16] __attribute__((aligned(64)));
    _mm512_store_si512(i, at);
    IN_MEMORY(i);
    __m128i q[4];
    _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < 4; r += 1)
    {
        q[r] = _mm_cvtsi32_si128((int)t[i[4 * r]]);
        q[r] = _mm_insert_epi32(q[r], (int)t[i[4 * r + 1]], 1);
        q[r] = _mm_insert_epi32(q[r], (int)t[i[4 * r + 2]], 2);
        q[r] = _mm_insert_epi32(q[r], (int)t[i[4 * r + 3]], 3);
    }
    const __m256i low = _mm256_inserti128_si256(_mm256_castsi128_si256(q[0]), q[1], 1);
    const __m256i high = _mm256_inserti128_si256(_mm256_castsi128_si256(q[2]), q[3], 1);
    return _mm512_inserti64x4(_mm512_castsi256_si512(low), high, 1);
}

// Only the lanes of K, one at a time.
S0_INLINE __m512i gather_some_m(const uint32_t* t, __m512i at, __mmask16 k)
{
    uint32_t i[16] __attribute__((aligned(64)));
    _mm512_store_si512(i, at);
    IN_MEMORY(i);
    __m512i x = _mm512_setzero_si512();
    for (uint32_t left = k; left != 0; left = _blsr_u32(left))
    {
        x = _mm512_mask_set1_epi32(x, (__mmask16)_blsi_u32(left), (int)t[i[_tzcnt_u32(left)]]);
    }
    return x;
}

// Every lane, with the first lane's address that is there in place of the bad ones. No branch but the test for an empty mask.
S0_INLINE __m512i gather_safe_m(const uint32_t* t, __m512i at, __mmask16 k)
{
    __m512i x = _mm512_setzero_si512();
    if (_kortestz_mask16_u8(k, k) == 0)
    {
        const __m512i first = _mm512_broadcastd_epi32(_mm512_castsi512_si128(_mm512_maskz_compress_epi32(k, at)));
        x = _mm512_maskz_mov_epi32(k, gather_all_m(t, _mm512_mask_mov_epi32(first, k, at)));
    }
    return x;
}

// ---------------------------------------------------------------- one scatter

S0_INLINE void scatter_i(uint32_t* t, __m512i at, __m512i x, __mmask16 k)
{
    _mm512_mask_i32scatter_epi32(t, k, at, x, 4);
}

S0_INLINE void scatter_all_m(uint32_t* t, __m512i at, __m512i x)
{
    uint32_t i[16] __attribute__((aligned(64)));
    uint32_t v[16] __attribute__((aligned(64)));
    _mm512_store_si512(i, at);
    _mm512_store_si512(v, x);
    IN_MEMORY(i);
    IN_MEMORY(v);
    _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < 16; r += 1)
    {
        t[i[r]] = v[r];
    }
}

S0_INLINE void scatter_some_m(uint32_t* t, __m512i at, __m512i x, __mmask16 k)
{
    uint32_t i[16] __attribute__((aligned(64)));
    uint32_t v[16] __attribute__((aligned(64)));
    _mm512_store_si512(i, at);
    _mm512_store_si512(v, x);
    IN_MEMORY(i);
    IN_MEMORY(v);
    for (uint32_t left = k; left != 0; left = _blsr_u32(left))
    {
        const uint32_t r = _tzcnt_u32(left);
        t[i[r]] = v[r];
    }
}

// Every lane, the bad ones into a word of the stack. No branch.
S0_INLINE void scatter_safe_m(uint32_t* t, __m512i at, __m512i x, __mmask16 k)
{
    uint32_t i[16] __attribute__((aligned(64)));
    uint32_t v[16] __attribute__((aligned(64)));
    uint32_t nowhere;
    _mm512_store_si512(i, at);
    _mm512_store_si512(v, x);
    IN_MEMORY(i);
    IN_MEMORY(v);
    const uint32_t bits = k;
    _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < 16; r += 1)
    {
        uint32_t* const to = (bits >> r & 1u) != 0 ? t + i[r] : &nowhere;
        *(volatile uint32_t*)to = v[r];
    }
}

// ---------------------------------------------------------------- the loops that time them
//
// MASK has the table's size less one, BAD is the index of memory that can't be touched, N the number of gathers or scatters.

#define GATHERS(name, quarter, gather) \
    S0_KERNEL uint32_t name(uint32_t* t, uint32_t mask, uint32_t bad, uint32_t seed, size_t n) \
    { \
        const __m512i vmask = _mm512_set1_epi32((int)mask); \
        const __m512i vbad = _mm512_set1_epi32((int)bad); \
        __m512i sum = _mm512_setzero_si512(); \
        Draws d = seeded(seed); \
        for (size_t q = 0; q < n; q += 1) \
        { \
            const __mmask16 k = quarter ? a_quarter(&d) : (__mmask16)0xFFFFu; \
            const __m512i good = _mm512_and_si512(draw(&d.index), vmask); \
            const __m512i at = quarter ? _mm512_mask_mov_epi32(vbad, k, good) : good; \
            sum = _mm512_add_epi32(_mm512_rol_epi32(sum, 1), gather); \
        } \
        return (uint32_t)_mm512_reduce_add_epi32(sum); \
    }

#define SCATTERS(name, quarter, scatter) \
    S0_KERNEL uint32_t name(uint32_t* t, uint32_t mask, uint32_t bad, uint32_t seed, size_t n) \
    { \
        const __m512i vmask = _mm512_set1_epi32((int)mask); \
        const __m512i vbad = _mm512_set1_epi32((int)bad); \
        Draws d = seeded(seed); \
        for (size_t q = 0; q < n; q += 1) \
        { \
            const __mmask16 k = quarter ? a_quarter(&d) : (__mmask16)0xFFFFu; \
            const __m512i x = draw(&d.index); \
            const __m512i good = _mm512_and_si512(x, vmask); \
            const __m512i at = quarter ? _mm512_mask_mov_epi32(vbad, k, good) : good; \
            scatter; \
        } \
        return 0; \
    }

// The generator alone, which every arm below runs too.
GATHERS(moves_ga_none, false, at)
GATHERS(moves_gq_none, true, at)
GATHERS(moves_ga_inst, false, gather_i(t, at, k))
GATHERS(moves_ga_move, false, gather_all_m(t, at))
GATHERS(moves_gq_inst, true, gather_i(t, at, k))
GATHERS(moves_gq_scan, true, gather_some_m(t, at, k))
GATHERS(moves_gq_safe, true, gather_safe_m(t, at, k))
SCATTERS(moves_sa_inst, false, scatter_i(t, at, x, k))
SCATTERS(moves_sa_move, false, scatter_all_m(t, at, x))
SCATTERS(moves_sq_inst, true, scatter_i(t, at, x, k))
SCATTERS(moves_sq_scan, true, scatter_some_m(t, at, x, k))
SCATTERS(moves_sq_safe, true, scatter_safe_m(t, at, x, k))
