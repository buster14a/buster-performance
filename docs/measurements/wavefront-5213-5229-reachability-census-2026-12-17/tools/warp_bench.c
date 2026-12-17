// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// 9700X AVX-512 static-body brace-warp throughput microbenchmark (#5213).
// Measures:
//   Mode 0: Pure AVX-512 64B brace + '#' + comment + quote warp + newline count
//   Mode 1: AVX-512 brace + '#' + comment + quote warp + raw identifier bloom probe (Claude soundness rule)
// Verifies 100.0% exact closing-brace offset match against compiler ground truth on real corpus bodies.

#include <immintrin.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct BodyRec BodyRec;
struct BodyRec
{
    uint32_t off;
    uint32_t len;
    uint32_t flags; // bit0=static, bit1=inline, bit2=hdr, bit3=unemit, bit4=warp_ok, bit5=dir_free
};

static inline uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static inline uint64_t escaped_mask_fast(uint64_t bm, uint64_t* prev_esc_io)
{
    const uint64_t prev = *prev_esc_io;
    const uint64_t m = bm & ~prev;
    const uint64_t starts = m & ~(m << 1);
    const uint64_t odd_starts = starts & UINT64_C(0x5555555555555555);
    const uint64_t even_starts = starts & UINT64_C(0xaaaaaaaaaaaaaaaa);
    const uint64_t odd_runs = (m + odd_starts) ^ m;
    const uint64_t even_runs = (m + even_starts) ^ m;
    const uint64_t esc_from_odd = odd_runs & UINT64_C(0xaaaaaaaaaaaaaaaa);
    const uint64_t esc_from_even = even_runs & UINT64_C(0x5555555555555555);
    const uint64_t esc = prev | esc_from_odd | esc_from_even;
    *prev_esc_io = (bm >> 63) & ~(esc >> 63);
    return esc;
}

static inline uint32_t skip_string_avx512(const uint8_t* src, uint32_t pos, uint32_t len, uint8_t quote, uint32_t* nl_io)
{
    const __m512i vq = _mm512_set1_epi8((char)quote);
    const __m512i vbs = _mm512_set1_epi8('\\');
    const __m512i vnl = _mm512_set1_epi8('\n');
    uint32_t p = pos + 1u;
    uint64_t prev_esc = 0u;
    uint32_t res = len;
    while (p < len)
    {
        const __m512i v = _mm512_loadu_si512((const void*)(src + p));
        const uint64_t qm = (uint64_t)_mm512_cmpeq_epi8_mask(v, vq);
        const uint64_t bm = (uint64_t)_mm512_cmpeq_epi8_mask(v, vbs);
        const uint64_t nlm = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
        uint64_t unesc_q = qm;
        if (__builtin_expect((bm | prev_esc) != 0u, 0))
        {
            const uint64_t esc = escaped_mask_fast(bm, &prev_esc);
            unesc_q = qm & ~esc;
        }
        if (unesc_q != 0u)
        {
            const uint32_t bit = (uint32_t)_tzcnt_u64(unesc_q);
            const uint64_t pre = bit == 63u ? ~UINT64_C(0) : ((UINT64_C(1) << (bit + 1u)) - 1u);
            *nl_io += (uint32_t)__builtin_popcountll(nlm & pre);
            res = p + bit + 1u;
            break;
        }
        *nl_io += (uint32_t)__builtin_popcountll(nlm);
        p += 64u;
    }
    return res < len ? res : len;
}

static inline uint32_t skip_line_avx512(const uint8_t* src, uint32_t pos, uint32_t len, uint32_t* nl_io)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    uint32_t p = pos;
    uint32_t res = len;
    while (p < len)
    {
        const __m512i v = _mm512_loadu_si512((const void*)(src + p));
        const uint64_t nlm = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
        if (nlm != 0u)
        {
            uint64_t rem = nlm;
            while (rem != 0u)
            {
                const uint32_t bit = (uint32_t)_tzcnt_u64(rem);
                const uint32_t nl_pos = p + bit;
                *nl_io += 1u;
                if (nl_pos > 0u && (src[nl_pos - 1u] == '\\' || (nl_pos > 1u && src[nl_pos - 1u] == '\r' && src[nl_pos - 2u] == '\\')))
                {
                    rem &= rem - 1u;
                    continue;
                }
                res = nl_pos + 1u;
                goto done;
            }
        }
        p += 64u;
    }
done:
    return res < len ? res : len;
}

static inline uint32_t skip_block_comment_avx512(const uint8_t* src, uint32_t pos, uint32_t len, uint32_t* nl_io)
{
    const __m512i vstar = _mm512_set1_epi8('*');
    const __m512i vslash = _mm512_set1_epi8('/');
    const __m512i vnl = _mm512_set1_epi8('\n');
    uint32_t p = pos;
    uint32_t res = len;
    while (p < len)
    {
        const __m512i v0 = _mm512_loadu_si512((const void*)(src + p));
        const __m512i v1 = _mm512_loadu_si512((const void*)(src + p + 1u));
        const __mmask64 sm = _mm512_cmpeq_epi8_mask(v0, vstar);
        const uint64_t endm = (uint64_t)_mm512_mask_cmpeq_epi8_mask(sm, v1, vslash);
        const uint64_t nlm = (uint64_t)_mm512_cmpeq_epi8_mask(v0, vnl);
        if (endm != 0u)
        {
            const uint32_t bit = (uint32_t)_tzcnt_u64(endm);
            const uint64_t pre = bit == 63u ? ~UINT64_C(0) : ((UINT64_C(1) << (bit + 1u)) - 1u);
            *nl_io += (uint32_t)__builtin_popcountll(nlm & pre);
            res = p + bit + 2u;
            break;
        }
        *nl_io += (uint32_t)__builtin_popcountll(nlm);
        p += 64u;
    }
    return res < len ? res : len;
}

// Mode 0: Branchless 64-byte AVX-512 brace + '#' + quote + comment warp + exact newline count.
// Returns closing '}' offset, or UINT32_MAX on abort ('#' encountered or unbalanced).
__attribute__((noinline))
static uint32_t warp_brace_avx512(const uint8_t* restrict src, uint32_t len, uint32_t* nl_out)
{
    const __m512i v_lb = _mm512_set1_epi8('{');
    const __m512i v_rb = _mm512_set1_epi8('}');
    const __m512i v_dq = _mm512_set1_epi8('"');
    const __m512i v_sq = _mm512_set1_epi8('\'');
    const __m512i v_sl = _mm512_set1_epi8('/');
    const __m512i v_st = _mm512_set1_epi8('*');
    const __m512i v_hs = _mm512_set1_epi8('#');
    const __m512i v_nl = _mm512_set1_epi8('\n');

    uint32_t pos = 0u;
    int32_t depth = 0;
    uint32_t nl = 0u;
    uint32_t result = UINT32_MAX;

    while (pos < len)
    {
        const uint32_t rem = len - pos;
        const uint64_t valid = rem >= 64u ? ~UINT64_C(0) : ((UINT64_C(1) << rem) - 1u);
        const __m512i v = _mm512_loadu_si512((const void*)(src + pos));
        const __m512i vn = _mm512_loadu_si512((const void*)(src + pos + 1u));

        const uint64_t m_lb = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_lb) & valid;
        const uint64_t m_rb = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_rb) & valid;
        const uint64_t m_q = (uint64_t)(_mm512_cmpeq_epi8_mask(v, v_dq) | _mm512_cmpeq_epi8_mask(v, v_sq)) & valid;
        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(v, v_sl);
        const uint64_t m_cmt = (uint64_t)(_mm512_mask_cmpeq_epi8_mask(k_sl, vn, v_sl) | _mm512_mask_cmpeq_epi8_mask(k_sl, vn, v_st)) & valid;
        const uint64_t m_hs = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_hs) & valid;
        const uint64_t m_nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_nl) & valid;

        // Ultra-fast lane: no quotes, no comments, no '#'
        if (__builtin_expect((m_q | m_cmt | m_hs) == 0u, 1))
        {
            const int32_t n_rb = (int32_t)__builtin_popcountll(m_rb);
            if (__builtin_expect(n_rb < depth, 1))
            {
                depth += (int32_t)__builtin_popcountll(m_lb) - n_rb;
                nl += (uint32_t)__builtin_popcountll(m_nl);
                pos += 64u;
                continue;
            }
            // Exact brace balance within this 64B chunk
            uint64_t ev = m_lb | m_rb;
            while (ev != 0u)
            {
                const uint32_t b = (uint32_t)_tzcnt_u64(ev);
                ev &= ev - 1u;
                depth += ((m_lb >> b) & 1u) != 0u ? 1 : -1;
                if (depth == 0)
                {
                    const uint64_t pre = b == 63u ? ~UINT64_C(0) : ((UINT64_C(1) << (b + 1u)) - 1u);
                    nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                    result = pos + b;
                    goto done;
                }
            }
            nl += (uint32_t)__builtin_popcountll(m_nl);
            pos += 64u;
            continue;
        }

        // Mixed event loop within this 64B chunk
        uint64_t ev = m_lb | m_rb | m_q | m_cmt | m_hs;
        uint32_t chunk_consumed = 64u;
        bool jumped = false;
        while (ev != 0u)
        {
            const uint32_t b = (uint32_t)_tzcnt_u64(ev);
            const uint64_t bit = UINT64_C(1) << b;
            ev &= ev - 1u;
            if ((m_hs & bit) != 0u)
            {
                result = UINT32_MAX;
                goto done;
            }
            if ((m_lb & bit) != 0u)
            {
                depth += 1;
            }
            else if ((m_rb & bit) != 0u)
            {
                depth -= 1;
                if (depth == 0)
                {
                    const uint64_t pre = b == 63u ? ~UINT64_C(0) : ((UINT64_C(1) << (b + 1u)) - 1u);
                    nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                    result = pos + b;
                    goto done;
                }
            }
            else if ((m_q & bit) != 0u)
            {
                const uint64_t pre = b == 0u ? 0u : ((UINT64_C(1) << b) - 1u);
                nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                pos = skip_string_avx512(src, pos + b, len, src[pos + b], &nl);
                jumped = true;
                break;
            }
            else
            {
                const uint64_t pre = b == 0u ? 0u : ((UINT64_C(1) << b) - 1u);
                nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                if (src[pos + b + 1u] == '/')
                {
                    pos = skip_line_avx512(src, pos + b + 2u, len, &nl);
                }
                else
                {
                    pos = skip_block_comment_avx512(src, pos + b + 2u, len, &nl);
                }
                jumped = true;
                break;
            }
        }
        if (!jumped)
        {
            nl += (uint32_t)__builtin_popcountll(m_nl);
            pos += chunk_consumed;
        }
    }
done:
    *nl_out = nl;
    return result;
}

// Mode 1: AVX-512 brace warp + identifier boundary extraction + 2-bit bloom probe (Claude soundness check cost).
static uint64_t g_bloom[256] __attribute__((aligned(64)));

static inline uint32_t hash_ident_fast(const uint8_t* p, uint32_t len)
{
    uint64_t h = UINT64_C(0x9e3779b97f4a7c15) ^ (uint64_t)len;
    if (__builtin_expect(len <= 8u, 1))
    {
        uint64_t w = 0u;
        memcpy(&w, p, 8u);
        const uint64_t mask = len == 8u ? ~UINT64_C(0) : ((UINT64_C(1) << (len * 8u)) - 1u);
        h ^= (w & mask);
        h *= UINT64_C(0xbf58476d1ce4e5b9);
    }
    else
    {
        for (uint32_t i = 0u; i < len; i += 8u)
        {
            uint64_t w = 0u;
            const uint32_t c = (len - i) >= 8u ? 8u : (len - i);
            memcpy(&w, p + i, 8u);
            const uint64_t mask = c == 8u ? ~UINT64_C(0) : ((UINT64_C(1) << (c * 8u)) - 1u);
            h ^= (w & mask);
            h *= UINT64_C(0xbf58476d1ce4e5b9);
        }
    }
    return (uint32_t)(h ^ (h >> 32));
}

__attribute__((noinline))
static uint32_t warp_brace_plus_bloom_avx512(const uint8_t* restrict src, uint32_t len, uint32_t* nl_out, uint64_t* bloom_hits_io)
{
    const __m512i v_lb = _mm512_set1_epi8('{');
    const __m512i v_rb = _mm512_set1_epi8('}');
    const __m512i v_dq = _mm512_set1_epi8('"');
    const __m512i v_sq = _mm512_set1_epi8('\'');
    const __m512i v_sl = _mm512_set1_epi8('/');
    const __m512i v_st = _mm512_set1_epi8('*');
    const __m512i v_hs = _mm512_set1_epi8('#');
    const __m512i v_nl = _mm512_set1_epi8('\n');
    const __m512i v_lo_a = _mm512_set1_epi8('a');
    const __m512i v_26 = _mm512_set1_epi8(26);
    const __m512i v_0 = _mm512_set1_epi8('0');
    const __m512i v_10 = _mm512_set1_epi8(10);
    const __m512i v_us = _mm512_set1_epi8('_');
    const __m512i v_20 = _mm512_set1_epi8(0x20);

    uint32_t pos = 0u;
    int32_t depth = 0;
    uint32_t nl = 0u;
    uint64_t bhits = 0u;
    uint32_t result = UINT32_MAX;
    bool prev_id = false;

    while (pos < len)
    {
        const uint32_t rem = len - pos;
        const uint64_t valid = rem >= 64u ? ~UINT64_C(0) : ((UINT64_C(1) << rem) - 1u);
        const __m512i v = _mm512_loadu_si512((const void*)(src + pos));
        const __m512i vn = _mm512_loadu_si512((const void*)(src + pos + 1u));

        const uint64_t m_lb = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_lb) & valid;
        const uint64_t m_rb = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_rb) & valid;
        const uint64_t m_q = (uint64_t)(_mm512_cmpeq_epi8_mask(v, v_dq) | _mm512_cmpeq_epi8_mask(v, v_sq)) & valid;
        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(v, v_sl);
        const uint64_t m_cmt = (uint64_t)(_mm512_mask_cmpeq_epi8_mask(k_sl, vn, v_sl) | _mm512_mask_cmpeq_epi8_mask(k_sl, vn, v_st)) & valid;
        const uint64_t m_hs = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_hs) & valid;
        const uint64_t m_nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, v_nl) & valid;

        // Classify identifier chars in 64B chunk
        const __mmask64 is_a = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(_mm512_or_si512(v, v_20), v_lo_a), v_26);
        const __mmask64 is_d = _mm512_cmplt_epu8_mask(_mm512_sub_epi8(v, v_0), v_10);
        const __mmask64 is_u = _mm512_cmpeq_epi8_mask(v, v_us);
        const uint64_t m_id_start_ch = (uint64_t)(is_a | is_u) & valid;
        const uint64_t m_id_ch = (uint64_t)(is_a | is_d | is_u) & valid;

        if (__builtin_expect((m_q | m_cmt | m_hs) == 0u, 1))
        {
            uint64_t id_starts = m_id_start_ch & ~((m_id_ch << 1) | (prev_id ? 1u : 0u));
            while (id_starts != 0u)
            {
                const uint32_t b = (uint32_t)_tzcnt_u64(id_starts);
                id_starts &= id_starts - 1u;
                const uint64_t after = (~m_id_ch) >> b;
                uint32_t ilen = (after != 0u) ? (uint32_t)_tzcnt_u64(after) : (64u - b);
                if (b + ilen == 64u && pos + 64u < len)
                {
                    uint32_t k = pos + 64u;
                    while (k < len && ((src[k] >= 'a' && src[k] <= 'z') || (src[k] >= 'A' && src[k] <= 'Z') ||
                                       (src[k] >= '0' && src[k] <= '9') || src[k] == '_'))
                    {
                        k += 1u;
                    }
                    ilen = k - (pos + b);
                }
                const uint32_t h = hash_ident_fast(src + pos + b, ilen);
                const uint64_t bm = (UINT64_C(1) << (h & 63u)) | (UINT64_C(1) << ((h >> 6) & 63u));
                bhits += ((g_bloom[(h >> 12) & 255u] & bm) == bm) ? 1u : 0u;
            }
            prev_id = ((m_id_ch >> 63) & 1u) != 0u;

            const int32_t n_rb = (int32_t)__builtin_popcountll(m_rb);
            if (__builtin_expect(n_rb < depth, 1))
            {
                depth += (int32_t)__builtin_popcountll(m_lb) - n_rb;
                nl += (uint32_t)__builtin_popcountll(m_nl);
                pos += 64u;
                continue;
            }
            uint64_t ev = m_lb | m_rb;
            while (ev != 0u)
            {
                const uint32_t b = (uint32_t)_tzcnt_u64(ev);
                ev &= ev - 1u;
                depth += ((m_lb >> b) & 1u) != 0u ? 1 : -1;
                if (depth == 0)
                {
                    const uint64_t pre = b == 63u ? ~UINT64_C(0) : ((UINT64_C(1) << (b + 1u)) - 1u);
                    nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                    result = pos + b;
                    goto done;
                }
            }
            nl += (uint32_t)__builtin_popcountll(m_nl);
            pos += 64u;
            continue;
        }

        // Mixed event path: probe identifiers before first quote/comment
        const uint64_t first_stop = m_q | m_cmt | m_hs;
        const uint32_t stop_b = (uint32_t)_tzcnt_u64(first_stop);
        const uint64_t pre_stop = stop_b == 0u ? 0u : ((UINT64_C(1) << stop_b) - 1u);
        uint64_t id_starts = (m_id_start_ch & pre_stop) & ~((m_id_ch << 1) | (prev_id ? 1u : 0u));
        while (id_starts != 0u)
        {
            const uint32_t b = (uint32_t)_tzcnt_u64(id_starts);
            id_starts &= id_starts - 1u;
            const uint64_t after = (~m_id_ch) >> b;
            const uint32_t ilen = (after != 0u) ? (uint32_t)_tzcnt_u64(after) : (64u - b);
            const uint32_t h = hash_ident_fast(src + pos + b, ilen);
            const uint64_t bm = (UINT64_C(1) << (h & 63u)) | (UINT64_C(1) << ((h >> 6) & 63u));
            bhits += ((g_bloom[(h >> 12) & 255u] & bm) == bm) ? 1u : 0u;
        }
        prev_id = false;

        uint64_t ev = m_lb | m_rb | m_q | m_cmt | m_hs;
        bool jumped = false;
        while (ev != 0u)
        {
            const uint32_t b = (uint32_t)_tzcnt_u64(ev);
            const uint64_t bit = UINT64_C(1) << b;
            ev &= ev - 1u;
            if ((m_hs & bit) != 0u)
            {
                result = UINT32_MAX;
                goto done;
            }
            if ((m_lb & bit) != 0u)
            {
                depth += 1;
            }
            else if ((m_rb & bit) != 0u)
            {
                depth -= 1;
                if (depth == 0)
                {
                    const uint64_t pre = b == 63u ? ~UINT64_C(0) : ((UINT64_C(1) << (b + 1u)) - 1u);
                    nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                    result = pos + b;
                    goto done;
                }
            }
            else if ((m_q & bit) != 0u)
            {
                const uint64_t pre = b == 0u ? 0u : ((UINT64_C(1) << b) - 1u);
                nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                pos = skip_string_avx512(src, pos + b, len, src[pos + b], &nl);
                jumped = true;
                break;
            }
            else
            {
                const uint64_t pre = b == 0u ? 0u : ((UINT64_C(1) << b) - 1u);
                nl += (uint32_t)__builtin_popcountll(m_nl & pre);
                if (src[pos + b + 1u] == '/')
                {
                    pos = skip_line_avx512(src, pos + b + 2u, len, &nl);
                }
                else
                {
                    pos = skip_block_comment_avx512(src, pos + b + 2u, len, &nl);
                }
                jumped = true;
                break;
            }
        }
        if (!jumped)
        {
            nl += (uint32_t)__builtin_popcountll(m_nl);
            pos += 64u;
        }
    }
done:
    *nl_out = nl;
    *bloom_hits_io += bhits;
    return result;
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: %s <bodies.bin> <mode:0=brace,1=brace+bloom> <iters> [filter:all|unemit|hdr|c]\n", argv[0]);
        return 1;
    }
    const char* const path = argv[1];
    const int mode = atoi(argv[2]);
    const uint32_t iters = (uint32_t)strtoul(argv[3], NULL, 10);
    const char* const flt = argc >= 5 ? argv[4] : "all";

    // Populate realistic bloom density (~12% bit density matching ~1,000 defined macros in 16 Kbit bloom)
    memset(g_bloom, 0, sizeof(g_bloom));
    uint64_t rng = UINT64_C(0x123456789abcdef0);
    for (uint32_t i = 0u; i < 1024u; i += 1u)
    {
        rng = rng * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
        const uint32_t h = (uint32_t)(rng >> 32);
        g_bloom[(h >> 12) & 255u] |= (UINT64_C(1) << (h & 63u)) | (UINT64_C(1) << ((h >> 6) & 63u));
    }

    FILE* const fp = fopen(path, "rb");
    if (fp == NULL)
    {
        perror("fopen");
        return 1;
    }
    size_t buf_cap = 64u << 20;
    uint8_t* buf = (uint8_t*)aligned_alloc(64u, buf_cap);
    size_t buf_used = 0u;
    uint32_t rec_cap = 32768u;
    BodyRec* recs = (BodyRec*)malloc((size_t)rec_cap * sizeof(BodyRec));
    uint32_t nrecs = 0u;
    uint64_t total_bytes = 0u;

    uint32_t hdr[2];
    while (fread(hdr, sizeof(hdr), 1u, fp) == 1u)
    {
        const uint32_t blen = hdr[0];
        const uint32_t flags = hdr[1];
        // Only keep warp_ok && dir_free bodies matching filter
        bool keep = ((flags & 16u) != 0u) && ((flags & 32u) != 0u);
        if (keep && strcmp(flt, "unemit") == 0)
        {
            keep = (flags & 8u) != 0u;
        }
        else if (keep && strcmp(flt, "hdr") == 0)
        {
            keep = (flags & 4u) != 0u;
        }
        else if (keep && strcmp(flt, "c") == 0)
        {
            keep = (flags & 4u) == 0u;
        }

        if (!keep)
        {
            if (fseek(fp, (long)blen, SEEK_CUR) != 0)
            {
                break;
            }
            continue;
        }

        const size_t pad_len = ((size_t)blen + 127u) & ~(size_t)63u;
        if (buf_used + pad_len + 128u > buf_cap)
        {
            buf_cap *= 2u;
            uint8_t* const nb = (uint8_t*)aligned_alloc(64u, buf_cap);
            memcpy(nb, buf, buf_used);
            free(buf);
            buf = nb;
        }
        if (nrecs >= rec_cap)
        {
            rec_cap *= 2u;
            recs = (BodyRec*)realloc(recs, (size_t)rec_cap * sizeof(BodyRec));
        }
        if (fread(buf + buf_used, 1u, blen, fp) != blen)
        {
            break;
        }
        memset(buf + buf_used + blen, 0, pad_len - blen + 64u);
        recs[nrecs++] = (BodyRec){ .off = (uint32_t)buf_used, .len = blen, .flags = flags };
        buf_used += pad_len;
        total_bytes += blen;
    }
    fclose(fp);

    if (nrecs == 0u)
    {
        printf("file=%s mode=%d flt=%s bodies=0 bytes=0\n", path, mode, flt);
        free(buf);
        free(recs);
        return 0;
    }

    // Verify 100% exact closing-brace match on first pass
    uint32_t exact_matches = 0u;
    uint32_t aborts = 0u;
    uint64_t sink = 0u;
    uint64_t bhits = 0u;
    for (uint32_t i = 0u; i < nrecs; i += 1u)
    {
        uint32_t nl = 0u;
        const uint32_t end = (mode == 0)
            ? warp_brace_avx512(buf + recs[i].off, recs[i].len, &nl)
            : warp_brace_plus_bloom_avx512(buf + recs[i].off, recs[i].len, &nl, &bhits);
        if (end == recs[i].len - 1u)
        {
            exact_matches += 1u;
        }
        else if (end == UINT32_MAX)
        {
            aborts += 1u;
        }
        sink += end + nl;
    }

    // Timed benchmark loop (iters iterations over all bodies)
    const uint64_t t0 = now_ns();
    for (uint32_t it = 0u; it < iters; it += 1u)
    {
        for (uint32_t i = 0u; i < nrecs; i += 1u)
        {
            uint32_t nl = 0u;
            const uint32_t end = (mode == 0)
                ? warp_brace_avx512(buf + recs[i].off, recs[i].len, &nl)
                : warp_brace_plus_bloom_avx512(buf + recs[i].off, recs[i].len, &nl, &bhits);
            sink += end + nl;
        }
    }
    const uint64_t t1 = now_ns();
    const double sec = (double)(t1 - t0) / 1e9;
    const uint64_t scanned = total_bytes * (uint64_t)iters;
    const double gbps = sec > 0.0 ? ((double)scanned / 1e9 / sec) : 0.0;
    printf("file=%s mode=%d flt=%s bodies=%u bytes=%llu iters=%u scanned=%llu exact=%u/%u aborts=%u ms=%.3f GB/s=%.3f sink=%llu bhits=%llu\n",
           path, mode, flt, nrecs, (unsigned long long)total_bytes, iters, (unsigned long long)scanned,
           exact_matches, nrecs, aborts, sec * 1e3, gbps, (unsigned long long)sink, (unsigned long long)bhits);

    free(buf);
    free(recs);
    return 0;
}
