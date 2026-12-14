// Candidate skipped-group warp (#4961, L-skip): outside comments, a 128-byte block costs one OR of two '#' and '/'
// masks and a branch; an event is handled alone; a block comment is jumped by a search for "*/".

// The position after the "*/" closing a block comment whose body starts at p, or len.
static inline __attribute__((always_inline)) uint64_t cand_skip_block_comment(const uint8_t* src, uint64_t p, uint64_t len)
{
    const __m512i vstar = _mm512_set1_epi8('*');
    const __m512i vslash = _mm512_set1_epi8('/');
    uint64_t end = len;
    uint64_t prev_star = 0u;
    while (p < len)
    {
        const __m512i v = _mm512_loadu_si512((const void*)(src + p));
        const uint64_t st = (uint64_t)_mm512_cmpeq_epi8_mask(v, vstar);
        const uint64_t sl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vslash);
        const uint64_t close = ((st << 1) | prev_star) & sl;
        if (close != 0u)
        {
            const uint64_t e = p + (uint64_t)__builtin_ctzll(close) + 1u;
            end = e < len ? e : len;
            break;
        }
        prev_star = st >> 63;
        p += 64u;
    }
    return end;
}

// The position after the newline ending a line comment that starts at p, or len.
static inline __attribute__((always_inline)) uint64_t cand_skip_line(const uint8_t* src, uint64_t p, uint64_t len)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    uint64_t end = len;
    while (p < len)
    {
        const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const void*)(src + p)), vnl);
        if (nl != 0u)
        {
            const uint64_t e = p + (uint64_t)__builtin_ctzll(nl) + 1u;
            end = e < len ? e : len;
            break;
        }
        p += 64u;
    }
    return end;
}

static __attribute__((noinline)) uint64_t cand_warp(const uint8_t* src, uint64_t pos, uint64_t len, bool allow_elif_else, const HElif* el, uint32_t nel)
{
    const __m512i vhash = _mm512_set1_epi8('#');
    const __m512i vslash = _mm512_set1_epi8('/');
    uint32_t nest = 0u;
    uint64_t out = len;
    bool done = false;
    while (!done && pos < len)
    {
        uint64_t ev = 0u;
        while (pos + 128u <= len)
        {
            const __m512i a0 = _mm512_loadu_si512((const void*)(src + pos));
            const __m512i a1 = _mm512_loadu_si512((const void*)(src + pos + 64u));
            const uint64_t e0 = (uint64_t)_kor_mask64(_mm512_cmpeq_epi8_mask(a0, vhash), _mm512_cmpeq_epi8_mask(a0, vslash));
            const uint64_t e1 = (uint64_t)_kor_mask64(_mm512_cmpeq_epi8_mask(a1, vhash), _mm512_cmpeq_epi8_mask(a1, vslash));
            if ((e0 | e1) != 0u)
            {
                ev = e0;
                if (e0 == 0u)
                {
                    ev = e1;
                    pos += 64u;
                }
                break;
            }
            pos += 128u;
        }
        if (ev == 0u)
        {
            // Fewer than 128 bytes left: one masked block.
            const uint64_t rem = len - pos;
            const __mmask64 lm = rem >= 64u ? ~(__mmask64)0 : (((__mmask64)1 << rem) - 1u);
            const __m512i a = _mm512_maskz_loadu_epi8(lm, (const void*)(src + pos));
            ev = (uint64_t)_kor_mask64(_mm512_mask_cmpeq_epi8_mask(lm, a, vhash), _mm512_mask_cmpeq_epi8_mask(lm, a, vslash));
            if (ev == 0u)
            {
                pos += 64u;
                continue;
            }
        }
        const uint64_t p = pos + (uint64_t)__builtin_ctzll(ev);
        if (src[p] == '/')
        {
            if (src[p + 1u] == '*') pos = cand_skip_block_comment(src, p + 2u, len);
            else if (src[p + 1u] == '/') pos = cand_skip_line(src, p + 2u, len);
            else pos = p + 1u;
            continue;
        }
        pos = p + 1u;
        uint64_t q = p + 1u;
        uint8_t c0 = src[q];
        if (c0 == ' ' || c0 == '\t')
        {
            while (q < len && (src[q] == ' ' || src[q] == '\t')) q += 1u;
            c0 = src[q];
        }
        if (c0 != 'e' && c0 != 'i') continue;
        if (p > 0u && src[p - 1u] != '\n' && !wf_is_line_start_hash(src, p)) continue;
        uint16_t d2 = 0u;
        if (q + 1u < len) memcpy(&d2, src + q, 2u);
        if (d2 == (uint16_t)('e' | ('n' << 8)) && q + 5u <= len && memcmp(src + q + 2u, "dif", 3u) == 0 && !wf_ident_char_lut[src[q + 5u]])
        {
            if (nest > 0u)
            {
                nest -= 1u;
            }
            else
            {
                out = (q + 5u < len && src[q + 5u] == '\n') ? (q + 6u) : wf_skip_dir_line_end_fast(src, q + 5u, len);
                done = true;
            }
        }
        else if (d2 == (uint16_t)('i' | ('f' << 8)))
        {
            if (!wf_ident_char_lut[src[q + 2u]] ||
                (q + 5u <= len && memcmp(src + q + 2u, "def", 3u) == 0 && !wf_ident_char_lut[src[q + 5u]]) ||
                (q + 6u <= len && memcmp(src + q + 2u, "ndef", 4u) == 0 && !wf_ident_char_lut[src[q + 6u]]))
            {
                nest += 1u;
            }
        }
        else if (nest == 0u && allow_elif_else && d2 == (uint16_t)('e' | ('l' << 8)))
        {
            if (q + 4u <= len && memcmp(src + q + 2u, "se", 2u) == 0 && !wf_ident_char_lut[src[q + 4u]])
            {
                out = (q + 4u < len && src[q + 4u] == '\n') ? (q + 5u) : wf_skip_dir_line_end_fast(src, q + 4u, len);
                done = true;
            }
            else if (q + 4u <= len && memcmp(src + q + 2u, "if", 2u) == 0 && !wf_ident_char_lut[src[q + 4u]])
            {
                const uint64_t el_end = wf_skip_dir_line_end_fast(src, q + 4u, len);
                if (harness_elif(el, nel, p))
                {
                    out = el_end;
                    done = true;
                }
                else
                {
                    pos = el_end;
                }
            }
        }
    }
    return out < len ? out : len;
}
