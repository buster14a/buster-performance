// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// In the sequential pipeline the secondary PP buffer is dead during the
// walk and unconditionally overwritten by the next producer. Co-produce
// 64 transition words with each structural block. A word has the token
// kind and the exact operation, including the postfix escape and
// comma/colon cases. The original columns remain available for other
// readers (in particular diagnostic line numbers and spelling).
#ifndef BUSTER_PLANE_COUNT
#define BUSTER_PLANE_COUNT 0
#endif
static inline __attribute__((always_inline)) __m512i action_row(__m128i octets)
{
    const __m512i k = _mm512_cvtepu8_epi32(octets);
    const __m512i low = _mm512_load_si512((const void*)(wf_op_lut32 + 16));
    const __m512i a = _mm512_load_si512((const void*)(wf_op_lut32 + 32));
    const __m512i b = _mm512_load_si512((const void*)(wf_op_lut32 + 48));
    const __mmask16 punct = _mm512_cmplt_epu32_mask(_mm512_sub_epi32(k, _mm512_set1_epi32(16)), _mm512_set1_epi32(48));
    const __mmask16 short_index = _mm512_cmplt_epu32_mask(k, _mm512_set1_epi32(32));
    const __m512i full = _mm512_permutex2var_epi32(a, k, b);
    const __m512i op = _mm512_mask_permutexvar_epi32(full, short_index, k, low);
    return _mm512_mask_or_epi32(_mm512_slli_epi32(k, 24), punct, _mm512_slli_epi32(k, 24), op);
}

static inline __attribute__((always_inline)) void action_group(uint32_t* dst, __m512i kinds)
{
    _mm512_storeu_si512(dst, action_row(_mm512_castsi512_si128(kinds)));
    _mm512_storeu_si512(dst + 16u, action_row(_mm512_extracti32x4_epi32(kinds, 1)));
    _mm512_storeu_si512(dst + 32u, action_row(_mm512_extracti32x4_epi32(kinds, 2)));
    _mm512_storeu_si512(dst + 48u, action_row(_mm512_extracti32x4_epi32(kinds, 3)));
#if BUSTER_PLANE_COUNT
    ++work.groups;
    for (uint32_t j = 0u; j < 64u; ++j)
    {
        if ((dst[j] & 0x1fffffu) != wf_op_lut32[dst[j] >> 24])
        {
            wf_sys_exit(81);
        }
    }
#endif
}

static inline __attribute__((always_inline)) uint32_t read_action(uint32_t kind, const uint32_t* row, uint32_t p)
{
    // A caller can temporarily substitute a sentinel, and nested
    // declaration work can use a separate tile. No stale action on either.
    const uint32_t word = row ? row[p] : UINT32_MAX;
    const bool match = kind == (word >> 24) && word != UINT32_MAX;
    const uint32_t action = BUSTER_LIKELY(match) ? word & 0x1fffffu : wf_op_lut32[kind];
#if BUSTER_PLANE_COUNT
    work.lookups += 1u;
    work.valid += match;
    work.operators += action != 0u;
    work.no_row += row == NULL;
    work.changed += row && !match;
    if (action != wf_op_lut32[kind] || (action == 0x1f0000u) != ((wf_role_lut[kind] & BUSTER_WF_ROLE_POSTFIX) != 0u))
    {
        wf_sys_exit(82);
    }
#endif
    return action;
}
