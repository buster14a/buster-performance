// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Rewrite a punctuation payload after all preprocessing actions on the
// token. Reuse the existing 4-byte word. Every value-carrying token keeps
// its exact representation. All precedence/associativity comes directly
// from the production grammar, including the comma and colon escapes.
#ifndef BUSTER_SLOT_COUNT
#define BUSTER_SLOT_COUNT 0
#endif
#ifndef BUSTER_SLOT_KEEP
#define BUSTER_SLOT_KEEP 1
#endif

static inline __attribute__((always_inline)) void slot_chunk(uint32_t* dst, __m128i octets, __mmask16 live)
{
    const __m512i k = _mm512_cvtepu8_epi32(octets);
    const __m512i low = _mm512_load_si512((const void*)(wf_op_lut32 + 16));
    const __m512i a = _mm512_load_si512((const void*)(wf_op_lut32 + 32));
    const __m512i b = _mm512_load_si512((const void*)(wf_op_lut32 + 48));
    const __mmask16 punct = _mm512_mask_cmplt_epu32_mask(live, _mm512_sub_epi32(k, _mm512_set1_epi32(16)), _mm512_set1_epi32(48));
    const __mmask16 short_index = _mm512_cmplt_epu32_mask(k, _mm512_set1_epi32(32));
    const __m512i full = _mm512_permutex2var_epi32(a, k, b);
    const __m512i op = _mm512_mask_permutexvar_epi32(full, short_index, k, low);
    // Duplicate the kind only on punctuation, with a bias. For tokens
    // below 16 the decoder still checks the original tag range. Above 63
    // the biased kind cannot fit. Temporary EOF and other edits to kinds
    // always use the grammar table on mismatch.
    const __m512i tag = _mm512_slli_epi32(_mm512_add_epi32(_mm512_set1_epi32(192), k), 24);
    const __m512i packed = _mm512_or_si512(tag, op);
    __mmask16 used = punct;
#if BUSTER_SLOT_KEEP || BUSTER_SLOT_COUNT
    const __m512i existing = _mm512_maskz_loadu_epi32(punct, dst);
    const __mmask16 blank = _mm512_cmpeq_epi32_mask(existing, _mm512_setzero_si512());
#if BUSTER_SLOT_COUNT
    const __mmask16 already = _mm512_cmpeq_epi32_mask(existing, packed);
    work.punct += (uint32_t)__builtin_popcount(punct);
    work.encoded += (uint32_t)__builtin_popcount(punct & blank);
    work.again += (uint32_t)__builtin_popcount(punct & already);
    work.nonzero += (uint32_t)__builtin_popcount(punct & ~(blank | already));
#endif
#if BUSTER_SLOT_KEEP
    used = punct & blank;
#endif
#endif
    _mm512_mask_storeu_epi32(dst, used, packed);
}

static inline __attribute__((always_inline)) void slot_set(uint32_t* dst, __m512i kinds, uint64_t valid)
{
    slot_chunk(dst, _mm512_castsi512_si128(kinds), (__mmask16)valid);
    slot_chunk(dst + 16u, _mm512_extracti32x4_epi32(kinds, 1), (__mmask16)(valid >> 16));
    slot_chunk(dst + 32u, _mm512_extracti32x4_epi32(kinds, 2), (__mmask16)(valid >> 32));
    slot_chunk(dst + 48u, _mm512_extracti32x4_epi32(kinds, 3), (__mmask16)(valid >> 48));
}

static inline __attribute__((always_inline)) uint32_t slot_read(uint32_t kind, const uint32_t* word)
{
    const uint32_t value = kind >= 16u && kind < 64u ? *word : 0u;
    const bool present = ((value >> 24) == kind + 192u) & (kind >= 16u);
#if BUSTER_SLOT_COUNT
    work.lookups += 1u;
    work.valid += present;
    work.operators += wf_op_lut32[kind] != 0u;
    if (present && (value & 0x1fffffu) != wf_op_lut32[kind])
    {
        wf_sys_exit(81);
    }
#endif
    return BUSTER_LIKELY(present) ? (value & 0x1fffffu) : wf_op_lut32[kind];
}
