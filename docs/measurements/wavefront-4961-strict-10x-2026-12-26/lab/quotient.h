// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Eight-way exact quotient dictionary. Each record is one short name,
// including its resolved kind and ID. Its bucket supplies ten spelling
// bits, so 38 more are sufficient for eight base-64 digits. No probabilistic
// match. Lifetime is one immutable preprocessing interval, never across TUs.

#ifndef BUSTER_QUOTIENT_COUNT
#define BUSTER_QUOTIENT_COUNT 0
#endif
#ifndef BUSTER_QUOTIENT_CHECK
#define BUSTER_QUOTIENT_CHECK 0
#endif

typedef struct Quotient Quotient;
struct Quotient
{
    _Alignas(64) uint64_t word[1024];
    bool opened;
};

static const uint8_t spell_digit[128] __attribute__((aligned(64))) = {
    128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
    128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
    128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
      2,   3,   4,   5,   6,   7,   8,   9,  10,  11, 128, 128, 128, 128, 128, 128,
    128,  12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,  24,  25,  26,
     27,  28,  29,  30,  31,  32,  33,  34,  35,  36,  37, 128, 128, 128, 128,   1,
    128,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,  48,  49,  50,  51,  52,
     53,  54,  55,  56,  57,  58,  59,  60,  61,  62,  63, 128, 128, 128, 128, 128,
};
static const uint8_t spell_shuffle[64] __attribute__((aligned(64))) = {
      0,   1,   2,   4,   5,   6,   3,   7,   8,   9,  10,  12,  13,  14,  11,  15,
     16,  17,  18,  20,  21,  22,  19,  23,  24,  25,  26,  28,  29,  30,  27,  31,
     32,  33,  34,  36,  37,  38,  35,  39,  40,  41,  42,  44,  45,  46,  43,  47,
     48,  49,  50,  52,  53,  54,  51,  55,  56,  57,  58,  60,  61,  62,  59,  63,
};

static inline __attribute__((always_inline)) void spell_original(WfEngine* eng, uint32_t base,
                                                                 const uint16_t* list, uint32_t n,
                                                                 bool tagged)
{
    if (tagged)
    {
        wf_intern_batch_t1s_4w_mac(eng, base, list, n);
    }
    else
    {
        wf_intern_batch_t1s_4w(eng, base, list, n);
    }
}

// Commit first occurrences and collisions in stream order. The ordinary
// dictionary is the authority on new IDs and retains all overflow keys.
// The compact layer never stores a location-sensitive or exceptional key.
BUSTER_WF_PRESERVE_WARM_FE
static void spell_install(WfEngine* eng, Quotient* q, uint32_t base, const uint16_t* input,
                          const uint64_t* hashes, uint32_t flags, bool tagged)
{
    _Alignas(16) uint16_t list[8];
    _Alignas(64) uint64_t use[8];
    const __mmask8 missed = (__mmask8)flags;
    const __mmask8 valid = (__mmask8)(flags >> 8u);
    const uint32_t n = (uint32_t)__builtin_popcount(missed);
    const uint32_t allowed = _pext_u32((uint32_t)valid, (uint32_t)missed);
    const __m128i located = _mm_maskz_compress_epi16(missed, _mm_loadu_si128((const __m128i*)input));
    const __m512i compact = _mm512_maskz_compress_epi64(missed, _mm512_load_si512(hashes));
    _mm_store_si128((__m128i*)list, located);
    _mm512_store_si512(use, compact);
    spell_original(eng, base, list, n, tagged);
    if (BUSTER_LIKELY(!eng->failed))
    {
        for (uint32_t k = 0u; k < n; ++k)
        {
            const uint32_t idx = base + list[k];
            const uint32_t id = eng->tile->data[idx];
            const uint8_t kind = eng->tile->kind[idx];
            if (((allowed >> k) & 1u) && id < (1u << 18) && !wf_id_needs_dyn_line(eng, id, kind))
            {
                const uint32_t bucket = (uint32_t)(use[k] >> 54);
                const uint64_t entry = (use[k] << 10) | ((uint64_t)kind << 18) | id;
#if BUSTER_QUOTIENT_COUNT
                work.installs++;
                work.conflicts += q->word[bucket] && q->word[bucket] != entry;
#endif
                q->word[bucket] = entry;
            }
        }
    }
}

BUSTER_WF_HOT_FE
static void spell_eight(WfEngine* eng, Quotient* q, uint32_t base, const uint16_t* list,
                        uint32_t count, bool tagged)
{
    const uint8_t* const lens = eng->tile->tok_len + base;
    uint8_t* const kinds = eng->tile->kind + base;
    uint32_t* const data = eng->tile->data + base;
    const uint8_t* const src = eng->src;
    const uint32_t limit = count & ~7u;
    _Static_assert(BUSTER_WF_TILE_PAD >= 3, "the last length gather has padding");
    _Static_assert(WF_TOK_IDENT == 1, "raw identifier");
    if (limit && !q->opened)
    {
        memset(q->word, 0, sizeof(q->word));
        q->opened = true;
#if BUSTER_QUOTIENT_COUNT
        work.started++;
#endif
    }
#if BUSTER_QUOTIENT_COUNT
    work.seen += count;
    work.rounded += limit;
#endif
    const __m512i a = _mm512_load_si512(spell_digit);
    const __m512i b = _mm512_load_si512(spell_digit + 64);
    const __m512i order = _mm512_load_si512(spell_shuffle);
    // Odd before shifting. Multiply modulo 2^48 is a permutation.
    const __m512i mix = _mm512_set1_epi64((long long)UINT64_C(0x79b97f4a7c150000));
    const __m512i all = _mm512_set1_epi64(-1);
    const __m512i payload = _mm512_set1_epi64(0x03ffffff);
    const __m256i trim = _mm256_set1_epi32(255);
    const __m256i mask_id = _mm256_set1_epi32((1 << 18) - 1);
    uint32_t i = 0u;
#pragma clang loop vectorize(disable) unroll(disable)
    for (; i < limit; i += 8u)
    {
        const uint16_t* const indices = list + i;
        const __m256i ix = _mm256_cvtepu16_epi32(_mm_loadu_si128((const __m128i*)indices));
        const __m256i pos = _mm256_i32gather_epi32((const int*)data, ix, 4);
        const __m256i n = _mm256_and_si256(_mm256_i32gather_epi32((const int*)lens, ix, 1), trim);
        const __m512i raw = _mm512_i32gather_epi64(pos, src, 1);
        const __m512i shift = _mm512_cvtepu32_epi64(_mm256_sub_epi32(_mm256_set1_epi32(64), _mm256_slli_epi32(n, 3)));
        const __m512i valid_bytes = _mm512_srlv_epi64(all, shift);
        // Padding maps to 0. An embedded NUL or a non-ASCII byte must
        // take the exact slow path, even if its low bits look like ASCII.
        const __m512i cl = _mm512_permutex2var_epi8(a, raw, b);
        const __m512i digit = _mm512_and_si512(cl, valid_bytes);
        const __m512i bad = _mm512_and_si512(_mm512_or_si512(raw, cl), valid_bytes);
        const __mmask8 ascii = _mm512_testn_epi64_mask(bad, _mm512_set1_epi8((char)128));
        const __mmask8 valid = _mm256_mask_cmpneq_epi32_mask(ascii, n, _mm256_setzero_si256());
        const __m512i pair = _mm512_maddubs_epi16(digit, _mm512_set1_epi16(0x4001));
        const __m512i quartet = _mm512_madd_epi16(pair, _mm512_set1_epi32(0x10000001));
        const __m512i dense = _mm512_permutexvar_epi8(order, quartet);
        const __m512i h = _mm512_mullo_epi64(dense, mix);
        const __m256i address = _mm512_cvtepi64_epi32(_mm512_srli_epi64(h, 54));
        const __m512i record = _mm512_i32gather_epi64(address, q->word, 8);
        const __m512i tag = _mm512_slli_epi64(h, 10);
        const __mmask8 same = _mm512_mask_cmpeq_epi64_mask(valid, _mm512_andnot_si512(payload, record), tag);
        const __mmask8 hit = _mm512_mask_test_epi64_mask(same, record, record);
        const __m256i low = _mm512_cvtepi64_epi32(record);
        const __m256i ids = _mm256_and_si256(low, mask_id);
        const __m256i ks = _mm256_and_si256(_mm256_srli_epi32(low, 18), trim);
#if BUSTER_QUOTIENT_COUNT
        work.valid += (uint64_t)__builtin_popcount(valid);
        work.matches += (uint64_t)__builtin_popcount(hit);
        work.full += hit == 255u;
        work.nonident += (uint64_t)__builtin_popcount(_mm256_mask_cmpneq_epi32_mask(hit, ks, _mm256_set1_epi32(WF_TOK_IDENT)));
#endif
#if BUSTER_QUOTIENT_CHECK
        // Prove all predicted answers against the existing authority.
        // Leave those answers and positions to its own stores.
        _Alignas(32) uint32_t expect_id[8];
        _Alignas(32) uint32_t expect_kind[8];
        _mm256_store_si256((__m256i*)expect_id, ids);
        _mm256_store_si256((__m256i*)expect_kind, ks);
        _Alignas(64) uint64_t copies[8];
        _mm512_store_si512(copies, h);
        spell_install(eng, q, base, indices, copies, 255u | ((uint32_t)valid << 8), tagged);
        for (uint32_t j = 0u; j < 8u; ++j)
        {
            if (((hit >> j) & 1u) && !eng->failed &&
                (expect_id[j] != data[indices[j]] || expect_kind[j] != kinds[indices[j]]))
            {
                __builtin_trap();
            }
        }
#else
        _mm256_mask_i32scatter_epi32(data, hit, ix, ids, 4);
        uint32_t special = _mm256_mask_cmpneq_epi32_mask(hit, ks, _mm256_set1_epi32(WF_TOK_IDENT));
        if (special)
        {
            _Alignas(32) uint32_t out[8];
            _mm256_store_si256((__m256i*)out, ks);
            while (special)
            {
                const uint32_t j = (uint32_t)__builtin_ctz(special);
                kinds[indices[j]] = (uint8_t)out[j];
                special &= special - 1u;
            }
        }
        eng->stats.l1_hits += (uint64_t)__builtin_popcount(hit);
        if (hit != 255u)
        {
            _Alignas(64) uint64_t copies[8];
            _mm512_store_si512(copies, h);
            spell_install(eng, q, base, indices, copies, (255u ^ (uint32_t)hit) | ((uint32_t)valid << 8), tagged);
        }
#endif
    }
    if (count != limit)
    {
        spell_original(eng, base, list + limit, count - limit, tagged);
    }
}
