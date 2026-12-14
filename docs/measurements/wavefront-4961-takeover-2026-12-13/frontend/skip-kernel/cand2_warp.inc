// Lean skipped-group warp candidate (#4961, L-skip). Today's branch shape: one branch per 128-byte block, on a '#'
// that is not `#d...` or on a rare comment pattern. Comment boundaries come from masks that look behind (an open is
// marked at its '*', a close and `//` at their second byte, with the previous block's last bytes carried), so no
// scalar lookahead loads. Inside a block comment a find-"*/" loop runs alone. A slow block is resolved by one pass
// over its events in order. Relies on the source's zero padding after len (no event can sit past len).

// Handles a '#' at p outside comments: 0 nothing, 1 done (*out is the end), 2 a false #elif (*out is where to resume).
static inline __attribute__((always_inline)) uint32_t c2_directive(
    const uint8_t* src, uint64_t p, uint64_t len, uint32_t* nest, bool allow_elif_else, const HElif* el, uint32_t nel, uint64_t* out)
{
    uint64_t q = p + 1u;
    uint8_t c0 = src[q];
    uint32_t act = 0u;
    bool cand = true;
    if (c0 != 'e' && c0 != 'i')
    {
        cand = false;
        if (c0 == ' ' || c0 == '\t')
        {
            while (q < len && (src[q] == ' ' || src[q] == '\t')) q += 1u;
            c0 = src[q];
            cand = (c0 == 'e' || c0 == 'i');
        }
    }
    if (cand && p > 0u && src[p - 1u] != '\n' && !wf_is_line_start_hash(src, p)) cand = false;
    if (cand)
    {
        uint16_t d2 = 0u;
        if (q + 1u < len) memcpy(&d2, src + q, 2u);
        if (d2 == (uint16_t)('e' | ('n' << 8)) && q + 5u <= len && memcmp(src + q + 2u, "dif", 3u) == 0 && !wf_ident_char_lut[src[q + 5u]])
        {
            if (*nest > 0u)
            {
                *nest -= 1u;
            }
            else
            {
                *out = (q + 5u < len && src[q + 5u] == '\n') ? (q + 6u) : wf_skip_dir_line_end_fast(src, q + 5u, len);
                act = 1u;
            }
        }
        else if (d2 == (uint16_t)('i' | ('f' << 8)))
        {
            if (!wf_ident_char_lut[src[q + 2u]] ||
                (q + 5u <= len && memcmp(src + q + 2u, "def", 3u) == 0 && !wf_ident_char_lut[src[q + 5u]]) ||
                (q + 6u <= len && memcmp(src + q + 2u, "ndef", 4u) == 0 && !wf_ident_char_lut[src[q + 6u]]))
            {
                *nest += 1u;
            }
        }
        else if (*nest == 0u && allow_elif_else && d2 == (uint16_t)('e' | ('l' << 8)))
        {
            if (q + 4u <= len && memcmp(src + q + 2u, "se", 2u) == 0 && !wf_ident_char_lut[src[q + 4u]])
            {
                *out = (q + 4u < len && src[q + 4u] == '\n') ? (q + 5u) : wf_skip_dir_line_end_fast(src, q + 4u, len);
                act = 1u;
            }
            else if (q + 4u <= len && memcmp(src + q + 2u, "if", 2u) == 0 && !wf_ident_char_lut[src[q + 4u]])
            {
                *out = wf_skip_dir_line_end_fast(src, q + 4u, len);
                act = harness_elif(el, nel, p) ? 1u : 2u;
            }
        }
    }
    return act;
}

typedef struct C2Warp C2Warp;
struct C2Warp
{
    uint32_t nest;
    uint32_t in_bc;
    uint32_t in_lc;
    uint32_t act;      // 0 go on, 1 done, 2 resume at out
    uint64_t out;
    uint64_t ps;       // the previous block's last byte is '/'
    uint64_t pt;       // ... is '*'
    uint64_t pe;       // ... was used by an open, a close or `//`
};

// One 128-byte block at pos resolved in order. Masks are the block's '#' (not `#d`), '/', '*' and boundary marks.
static __attribute__((noinline)) void c2_slow_block(
    const uint8_t* src, uint64_t pos, uint64_t len, bool allow_elif_else, const HElif* el, uint32_t nel, C2Warp* w,
    const uint64_t hd[2], const uint64_t op[2], const uint64_t cl[2], const uint64_t lc[2])
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    uint64_t nl[2];
    nl[0] = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const void*)(src + pos)), vnl);
    nl[1] = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512((const void*)(src + pos + 64u)), vnl);
    // An event at b uses bytes b-1 and b; it counts only if b-1 > cons, the last byte an earlier event used (-1 is
    // the previous block's last byte).
    int32_t cons = w->pe != 0u ? -1 : -2;
    int32_t from = 0; // first bit still to look at
    uint32_t in_bc = w->in_bc;
    uint32_t in_lc = w->in_lc;
    bool stop = false;
    while (!stop)
    {
        if (in_lc != 0u)
        {
            // The line comment ends at the next newline (no splices, as today's warp).
            int32_t nb = -1;
            for (uint32_t k = (uint32_t)from >> 6; k < 2u && nb < 0; k += 1u)
            {
                const uint32_t lo = (uint32_t)from > 64u * k ? (uint32_t)from - 64u * k : 0u;
                const uint64_t m = lo < 64u ? (nl[k] & (~UINT64_C(0) << lo)) : 0u;
                if (m != 0u) nb = (int32_t)(64u * k + (uint32_t)__builtin_ctzll(m));
            }
            if (nb < 0)
            {
                from = 128;
                stop = true;
                continue;
            }
            in_lc = 0u;
            from = nb + 1;
            if (nb > cons) cons = nb;
        }
        // The next event at or after from.
        int32_t b = -1;
        for (uint32_t k = (uint32_t)from >> 6; k < 2u && b < 0 && from < 128; k += 1u)
        {
            const uint32_t lo = (uint32_t)from > 64u * k ? (uint32_t)from - 64u * k : 0u;
            const uint64_t m = lo < 64u ? ((hd[k] | op[k] | cl[k] | lc[k]) & (~UINT64_C(0) << lo)) : 0u;
            if (m != 0u) b = (int32_t)(64u * k + (uint32_t)__builtin_ctzll(m));
        }
        if (b < 0)
        {
            stop = true;
            continue;
        }
        from = b + 1;
        const uint32_t k = (uint32_t)b >> 6;
        const uint64_t bit = UINT64_C(1) << ((uint32_t)b & 63u);
        const bool uses_ok = (b - 1) > cons;
        if (in_bc != 0u)
        {
            if ((cl[k] & bit) != 0u && uses_ok)
            {
                in_bc = 0u;
                cons = b;
            }
            continue;
        }
        if ((hd[k] & bit) != 0u)
        {
            const uint64_t p = pos + (uint64_t)b;
            if (p < len)
            {
                const uint32_t act = c2_directive(src, p, len, &w->nest, allow_elif_else, el, nel, &w->out);
                if (act != 0u)
                {
                    w->act = act;
                    w->in_bc = 0u;
                    w->in_lc = 0u;
                    w->ps = 0u;
                    w->pt = 0u;
                    w->pe = 0u;
                    return;
                }
            }
            continue;
        }
        if (!uses_ok) continue;
        if ((lc[k] & bit) != 0u)
        {
            in_lc = 1u;
            cons = b;
            continue;
        }
        if ((op[k] & bit) != 0u)
        {
            in_bc = 1u;
            cons = b;
        }
    }
    w->in_bc = in_bc;
    w->in_lc = in_lc;
    w->act = 0u;
    w->ps = (uint64_t)(src[pos + 127u] == '/');
    w->pt = (uint64_t)(src[pos + 127u] == '*');
    w->pe = (uint64_t)(cons == 127);
}

static __attribute__((noinline)) uint64_t cand_warp(const uint8_t* const src, uint64_t pos, uint64_t len, bool allow_elif_else, const HElif* el, uint32_t nel)
{
    const __m512i vhash = _mm512_set1_epi8('#');
    const __m512i vslash = _mm512_set1_epi8('/');
    const __m512i vstar = _mm512_set1_epi8('*');
    const __m512i vd = _mm512_set1_epi8('d');
    C2Warp w = { .nest = 0u, .in_bc = 0u, .in_lc = 0u, .act = 0u, .out = len, .ps = 0u, .pt = 0u, .pe = 0u };
    while (pos < len)
    {
        if (w.in_bc != 0u)
        {
            // Inside a block comment: the first "*/" whose '*' no event used ends it.
            uint64_t ptc = w.pt & ~w.pe;
            bool found = false;
            while (pos < len)
            {
                const __m512i a0 = _mm512_loadu_si512((const void*)(src + pos));
                const __m512i a1 = _mm512_loadu_si512((const void*)(src + pos + 64u));
                const uint64_t t0 = (uint64_t)_mm512_cmpeq_epi8_mask(a0, vstar);
                const uint64_t t1 = (uint64_t)_mm512_cmpeq_epi8_mask(a1, vstar);
                const uint64_t s0 = (uint64_t)_mm512_cmpeq_epi8_mask(a0, vslash);
                const uint64_t s1 = (uint64_t)_mm512_cmpeq_epi8_mask(a1, vslash);
                const uint64_t c0 = s0 & ((t0 << 1) | ptc);
                const uint64_t c1 = s1 & ((t1 << 1) | (t0 >> 63));
                if ((c0 | c1) != 0u)
                {
                    const uint64_t c = c0 != 0u ? (uint64_t)__builtin_ctzll(c0) : 64u + (uint64_t)__builtin_ctzll(c1);
                    pos += c + 1u;
                    w.in_bc = 0u;
                    w.ps = 1u;
                    w.pt = 0u;
                    w.pe = 1u;
                    found = true;
                    break;
                }
                ptc = t1 >> 63;
                pos += 128u;
            }
            if (!found) break;
            continue;
        }
        while (pos < len)
        {
            const __m512i a0 = _mm512_loadu_si512((const void*)(src + pos));
            const __m512i a1 = _mm512_loadu_si512((const void*)(src + pos + 64u));
            const uint64_t s0 = (uint64_t)_mm512_cmpeq_epi8_mask(a0, vslash);
            const uint64_t s1 = (uint64_t)_mm512_cmpeq_epi8_mask(a1, vslash);
            const uint64_t t0 = (uint64_t)_mm512_cmpeq_epi8_mask(a0, vstar);
            const uint64_t t1 = (uint64_t)_mm512_cmpeq_epi8_mask(a1, vstar);
            const uint64_t h0 = (uint64_t)_mm512_mask_cmpneq_epi8_mask(_mm512_cmpeq_epi8_mask(a0, vhash), _mm512_loadu_si512((const void*)(src + pos + 1u)), vd);
            const uint64_t h1 = (uint64_t)_mm512_mask_cmpneq_epi8_mask(_mm512_cmpeq_epi8_mask(a1, vhash), _mm512_loadu_si512((const void*)(src + pos + 65u)), vd);
            const uint64_t S0 = (s0 << 1) | w.ps;
            const uint64_t S1 = (s1 << 1) | (s0 >> 63);
            const uint64_t T0 = (t0 << 1) | w.pt;
            const uint64_t T1 = (t1 << 1) | (t0 >> 63);
            const uint64_t op0 = t0 & S0;
            const uint64_t op1 = t1 & S1;
            const uint64_t cl0 = s0 & T0;
            const uint64_t cl1 = s1 & T1;
            const uint64_t lc0 = s0 & S0;
            const uint64_t lc1 = s1 & S1;
            const uint64_t ev0 = op0 | cl0;
            const uint64_t ev1 = op1 | cl1;
            const uint64_t adj = (ev0 & ((ev0 << 1) | w.pe)) | (ev1 & ((ev1 << 1) | (ev0 >> 63)));
            if (__builtin_expect((h0 | h1 | adj | lc0 | lc1 | (uint64_t)w.in_lc) == 0u, 1))
            {
                const uint32_t lo = op1 != 0u ? 128u - (uint32_t)_lzcnt_u64(op1) : 64u - (uint32_t)_lzcnt_u64(op0);
                const uint32_t lcp = cl1 != 0u ? 128u - (uint32_t)_lzcnt_u64(cl1) : 64u - (uint32_t)_lzcnt_u64(cl0);
                w.in_bc = (uint32_t)(lo > lcp) | ((uint32_t)(lo == lcp) & w.in_bc);
                w.ps = s1 >> 63;
                w.pt = t1 >> 63;
                w.pe = ev1 >> 63;
                pos += 128u;
                if (w.in_bc != 0u) break;
                continue;
            }
            const uint64_t hd[2] = { h0, h1 };
            const uint64_t op[2] = { op0, op1 };
            const uint64_t cl[2] = { cl0, cl1 };
            const uint64_t lc[2] = { lc0, lc1 };
            c2_slow_block(src, pos, len, allow_elif_else, el, nel, &w, hd, op, cl, lc);
            if (w.act != 0u) break;
            pos += 128u;
            if (w.in_bc != 0u) break;
        }
        if (w.act == 1u) break;
        if (w.act == 2u)
        {
            pos = w.out;
            w.act = 0u;
            w.out = len;
        }
    }
    const uint64_t r = w.act == 1u ? w.out : len;
    return r < len ? r : len;
}
