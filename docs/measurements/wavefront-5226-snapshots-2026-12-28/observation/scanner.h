// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Direct name hints, no expanded token buffer. The verifier is deliberately
// separate from timing. All dword reads, including tails, are masked.
#include <immintrin.h>
#include <stdint.h>
#include <assert.h>
#include <stdbool.h>

typedef struct
{
    uint32_t* remaining;
    uint32_t* order;
    uint32_t max_id, capacity, found;
    uint32_t blocks, packed, tokens, dwords, empty, vectors, names, matches;
    uint32_t duplicates, partial, slices;
    // The test checks the complete identifier stream when this is non-null.
    const uint32_t* oracle;
    uint32_t checked, expected;
} NameScan;

static inline void stream_ids(NameScan* scan, const uint32_t* p, uint64_t which)
{
    while (which)
    {
        unsigned lane = (unsigned)__builtin_ctzll(which)&~15u;
        uint16_t mask = (uint16_t)(which>>lane);
        which &= ~(UINT64_C(0xffff)<<lane);
        __m512i id = _mm512_maskz_loadu_epi32(mask,p+lane);
        __m512i word = _mm512_srli_epi32(id,5);
        assert(!_mm512_mask_cmpgt_epu32_mask(mask,id,_mm512_set1_epi32((int)scan->max_id)));
        __m512i bits = _mm512_mask_i32gather_epi32(_mm512_setzero_si512(),mask,word,scan->remaining,4);
        __m512i positions = _mm512_and_si512(id,_mm512_set1_epi32(31));
        __m512i flag = _mm512_sllv_epi32(_mm512_set1_epi32(1),positions);
        uint16_t hit = _mm512_mask_test_epi32_mask(mask,bits,flag);
        ++scan->vectors;
        scan->names += (unsigned)__builtin_popcount(mask);
        scan->matches += (unsigned)__builtin_popcount(hit);
        if (scan->oracle)
        {
            for (unsigned m = mask; m; m &= m-1)
            {
                assert(scan->checked < scan->expected);
                assert((scan->oracle[scan->checked]&UINT32_C(0x7fffffff)) == p[lane+__builtin_ctz(m)]);
                ++scan->checked;
            }
        }
        // Multiple lanes in one gather can find the same name.
        for (unsigned m = hit; m; m &= m-1)
        {
            unsigned key = p[lane+__builtin_ctz(m)];
            uint32_t bit = UINT32_C(1)<<(key&31u);
            if (!(scan->remaining[key>>5]&bit))
            {
                ++scan->duplicates;
                continue;
            }
            scan->remaining[key>>5] &= ~bit;
            assert(scan->found < scan->capacity);
            scan->order[scan->found++] = key;
        }
    }
}

static void stream_slice(NameScan* scan, const uint8_t* k, const uint32_t* p,
                         uint32_t length, uint32_t available, bool packed)
{
    ++scan->slices;
    scan->tokens += length;
    for (unsigned i = 0; i < length; i += 64)
    {
        unsigned rest = length-i;
        uint64_t valid = rest >= 64 ? UINT64_MAX : (UINT64_C(1)<<rest)-1;
        __m512i kind = _mm512_maskz_loadu_epi8(valid,k+i);
        uint64_t names = _mm512_cmpeq_epu8_mask(kind,_mm512_set1_epi8(1));
        uint64_t data = valid;
        if (packed)
        {
            // At 560d650c9 a packed dword exists for kinds 0..15 and 142..255.
            uint64_t punctuation = _mm512_cmple_epu8_mask(
                _mm512_sub_epi8(kind,_mm512_set1_epi8(16)),_mm512_set1_epi8(125));
            data &= ~punctuation;
            names = _pext_u64(names,data);
            ++scan->packed;
        }
        unsigned n = (unsigned)__builtin_popcountll(data);
        assert(n <= available);
        if (names) stream_ids(scan,p,names);
        else ++scan->empty;
        if (n) p += n;
        available -= n;
        scan->dwords += n;
        scan->partial += rest < 64;
        ++scan->blocks;
    }
}
