// Added after the runs of S0: how a filter should store what it keeps, since ispc's beat the model's. One turn of 16 or 64 lanes.
//   rs  vpcompressd in a register, then a masked store of the kept lanes: the model's form
//   cs  vpcompressd to memory, ispc's form
//   re, ce  the same, with a branch over the store when nothing is kept
//   fs  vpcompressd in a register, then a whole store. It writes past the kept elements, so it isn't allowed: a bound
#include "s0.h"

enum Store
{
    RS,
    CS,
    RE,
    CE,
    FS,
};

S0_INLINE void put(uint32_t* out, __mmask16 m, __m512i x, uint32_t count, enum Store form)
{
    if ((form == RE || form == CE) && m == 0)
    {
        return;
    }
    if (form == CS || form == CE)
    {
        _mm512_mask_compressstoreu_epi32(out, m, x);
    }
    else if (form == FS)
    {
        _mm512_storeu_si512(out, _mm512_maskz_compress_epi32(m, x));
    }
    else
    {
        _mm512_mask_storeu_epi32(out, (__mmask16)_bzhi_u32(0xFFFFu, count), _mm512_maskz_compress_epi32(m, x));
    }
}

#define FILTER(name, registers, form) \
    S0_KERNEL size_t name(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t) \
    { \
        const __m512i vt = _mm512_set1_epi32((int)t); \
        size_t at = 0; \
        for (size_t i = 0; i < n; i += 16u * registers) \
        { \
            const uint64_t bits = _bzhi_u64(UINT64_MAX, (uint32_t)(n - i < 64u ? n - i : 64u)); \
            __m512i x[registers]; \
            __mmask16 m[registers]; \
            _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < registers; r += 1) \
            { \
                const __mmask16 k = (__mmask16)(bits >> (16u * r)); \
                x[r] = _mm512_maskz_loadu_epi32(k, in + i + 16u * r); \
                m[r] = _mm512_mask_cmplt_epu32_mask(k, x[r], vt); \
            } \
            _Pragma("clang loop unroll(full)") for (uint32_t r = 0; r < registers; r += 1) \
            { \
                const uint32_t count = (uint32_t)_mm_popcnt_u32(m[r]); \
                put(out + at, m[r], x[r], count, form); \
                at += count; \
            } \
        } \
        return at; \
    }
FILTER(filter_rs_16, 1, RS)
FILTER(filter_cs_16, 1, CS)
FILTER(filter_re_16, 1, RE)
FILTER(filter_ce_16, 1, CE)
FILTER(filter_fs_16, 1, FS)
FILTER(filter_rs_64, 4, RS)
FILTER(filter_cs_64, 4, CS)
FILTER(filter_re_64, 4, RE)
FILTER(filter_ce_64, 4, CE)
FILTER(filter_fs_64, 4, FS)
