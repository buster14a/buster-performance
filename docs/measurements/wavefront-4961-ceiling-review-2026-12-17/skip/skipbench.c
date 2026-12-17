// skipbench.c: kernel-alone comparison of two scanners for inactive #if groups (buster#4961).
//   ref : the engine's wf_warp_inactive_if (main c4a534a1), ported with its helpers; the #elif evaluation and the
//         header-guard notes are replaced by "return the stop".
//   new : a block scanner whose comment, line-tail and first-non-blank states are segmented fills on 64-bit masks
//         (one add-with-carry each), with an exact scalar line scanner for ambiguous blocks.
// Input: segments dumped by an instrumented engine (WF_SKIP_DUMP): for each call or resume of the skip, the text from
// the scan's start, the offset of the depth-0 directive it stopped at, whether #else/#elif count, and the stop's kind.
// Build: clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra skipbench.c -o skipbench
// Use:   skipbench FILE.seg [reps] [ref|new|both]
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t ident_lut[256] = {
    ['0'] = 1, ['1'] = 1, ['2'] = 1, ['3'] = 1, ['4'] = 1, ['5'] = 1, ['6'] = 1, ['7'] = 1, ['8'] = 1, ['9'] = 1,
    ['A'] = 1, ['B'] = 1, ['C'] = 1, ['D'] = 1, ['E'] = 1, ['F'] = 1, ['G'] = 1, ['H'] = 1, ['I'] = 1, ['J'] = 1,
    ['K'] = 1, ['L'] = 1, ['M'] = 1, ['N'] = 1, ['O'] = 1, ['P'] = 1, ['Q'] = 1, ['R'] = 1, ['S'] = 1, ['T'] = 1,
    ['U'] = 1, ['V'] = 1, ['W'] = 1, ['X'] = 1, ['Y'] = 1, ['Z'] = 1, ['_'] = 1,
    ['a'] = 1, ['b'] = 1, ['c'] = 1, ['d'] = 1, ['e'] = 1, ['f'] = 1, ['g'] = 1, ['h'] = 1, ['i'] = 1, ['j'] = 1,
    ['k'] = 1, ['l'] = 1, ['m'] = 1, ['n'] = 1, ['o'] = 1, ['p'] = 1, ['q'] = 1, ['r'] = 1, ['s'] = 1, ['t'] = 1,
    ['u'] = 1, ['v'] = 1, ['w'] = 1, ['x'] = 1, ['y'] = 1, ['z'] = 1,
};

enum { STOP_NONE = 0, STOP_ENDIF = 1, STOP_ELSE = 2, STOP_ELIF = 3 };

// ---------------------------------------------------------------------------------------------------------------
// ref: the engine's scanner (c_wavefront_lex.c at c4a534a1), helpers included.
// ---------------------------------------------------------------------------------------------------------------
static inline __attribute__((always_inline)) uint64_t ref_warp_line(const uint8_t* src, uint64_t pos, uint64_t len)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i slash = _mm512_set1_epi8('/');
    while (pos < len)
    {
        const __m512i v = _mm512_loadu_si512(src + pos);
        const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
        if (nl != 0u)
        {
            const uint64_t sl = (uint64_t)_mm512_cmpeq_epi8_mask(v, slash);
            const uint64_t more = nl & (sl >> 1) & (sl >> 2);
            const uint64_t stop = nl & ~more;
            if (stop != 0u)
            {
                pos += (uint64_t)__builtin_ctzll(stop) + 1u;
                if (pos >= len) break;
                if (src[pos - 2u] == '\\' || (pos >= 3u && src[pos - 2u] == '\r' && src[pos - 3u] == '\\')) continue;
                if (src[pos] == '/' && src[pos + 1u] == '/') { pos += 2u; continue; }
                break;
            }
        }
        pos += 64u;
    }
    return pos < len ? pos : len;
}

static inline __attribute__((always_inline)) bool ref_is_line_start_hash(const uint8_t* src, uint64_t hash_pos)
{
    bool result;
    if (__builtin_expect(hash_pos == 0u || src[hash_pos - 1u] == '\n' || src[hash_pos - 1u] == '\0', 1))
    {
        result = true;
    }
    else
    {
        uint64_t q = hash_pos;
        while (q > 0u && (src[q - 1u] == ' ' || src[q - 1u] == '\t')) q -= 1u;
        result = q == 0u || src[q - 1u] == '\n' || src[q - 1u] == '\0';
    }
    return result;
}

static inline __attribute__((always_inline)) uint64_t ref_escaped_mask_fast(uint64_t bs, uint64_t* io_prev_esc)
{
    const uint64_t prev_esc = *io_prev_esc;
    const uint64_t bs_no_esc = bs & ~prev_esc;
    const uint64_t starts = bs_no_esc & ~(bs_no_esc << 1);
    const uint64_t even_starts = starts & UINT64_C(0x5555555555555555);
    const uint64_t odd_starts = starts & UINT64_C(0xAAAAAAAAAAAAAAAA);
    const uint64_t even_carries = bs_no_esc + even_starts;
    const uint64_t odd_carries = bs_no_esc + odd_starts;
    const uint64_t even_end = even_carries & ~bs_no_esc;
    const uint64_t odd_end = odd_carries & ~bs_no_esc;
    const uint64_t odd_len_end = (even_end & UINT64_C(0xAAAAAAAAAAAAAAAA)) | (odd_end & UINT64_C(0x5555555555555555));
    *io_prev_esc = (uint64_t)(odd_carries < bs_no_esc);
    return odd_len_end | prev_esc;
}

__attribute__((noinline))
static uint64_t ref_warp_directive_line(const uint8_t* src, uint64_t pos, uint64_t len)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i vbs = _mm512_set1_epi8('\\');
    const __m512i vsl = _mm512_set1_epi8('/');
    const __m512i vdq = _mm512_set1_epi8('"');
    const __m512i vsq = _mm512_set1_epi8('\'');
    const __m512i vst = _mm512_set1_epi8('*');
    const __m512i vcr = _mm512_set1_epi8('\r');
    uint64_t result = len;
    while (pos < len)
    {
        const __m512i v = _mm512_loadu_si512((const void*)(src + pos));
        const uint64_t m_nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
        const uint64_t m_bs = (uint64_t)_mm512_cmpeq_epi8_mask(v, vbs);
        const uint64_t m_sl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vsl);
        if (__builtin_expect(m_nl != 0u && (((m_bs | m_sl) & (_blsi_u64(m_nl) - 1u)) == 0u), 1))
        {
            const uint64_t ep = pos + (uint64_t)__builtin_ctzll(m_nl) + 1u;
            result = ep < len ? ep : len;
            break;
        }
        const uint64_t m_q = (uint64_t)_mm512_cmpeq_epi8_mask(v, vdq) | (uint64_t)_mm512_cmpeq_epi8_mask(v, vsq);
        const uint64_t m_cr = (uint64_t)_mm512_cmpeq_epi8_mask(v, vcr);
        const uint64_t m_st = (uint64_t)_mm512_cmpeq_epi8_mask(v, vst);
        const uint64_t m_cmt = m_sl & (((m_st | m_sl) >> 1) | (UINT64_C(1) << 63));
        const uint64_t m_bad = m_q | m_cmt | m_cr;
        const uint64_t unspliced_nl = m_nl & ~(m_bs << 1);
        if (__builtin_expect(m_bad == 0u, 1))
        {
            if (unspliced_nl != 0u)
            {
                const uint64_t ep = pos + (uint64_t)__builtin_ctzll(unspliced_nl) + 1u;
                result = ep < len ? ep : len;
                break;
            }
            pos += 64u - (m_bs >> 63);
            continue;
        }
        if (unspliced_nl != 0u && _blsi_u64(unspliced_nl) < _blsi_u64(m_bad))
        {
            const uint64_t ep = pos + (uint64_t)__builtin_ctzll(unspliced_nl) + 1u;
            result = ep < len ? ep : len;
            break;
        }
        const uint64_t ev = m_nl | m_bs | m_cmt | m_q;
        if (ev == 0u)
        {
            pos += 64u;
            continue;
        }
        const uint64_t p = pos + (uint64_t)__builtin_ctzll(ev);
        if (p >= len) break;
        const uint8_t c = src[p];
        if (c == '\n')
        {
            result = p + 1u < len ? p + 1u : len;
            break;
        }
        if (c == '\\')
        {
            if (p + 1u < len && src[p + 1u] == '\n') pos = p + 2u;
            else if (p + 2u < len && src[p + 1u] == '\r' && src[p + 2u] == '\n') pos = p + 3u;
            else pos = p + 1u;
            continue;
        }
        if (c == '/')
        {
            if (p + 1u < len && src[p + 1u] == '*')
            {
                uint64_t q = p + 2u;
                bool closed = false;
                while (q + 128u <= len)
                {
                    const uint8_t* const b = src + q;
                    const __mmask64 s0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b), vst);
                    const __mmask64 s1 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b + 64u), vst);
                    const uint64_t lo = _mm512_mask_cmpeq_epi8_mask(s0, _mm512_loadu_si512(b + 1u), vsl);
                    const uint64_t hi = _mm512_mask_cmpeq_epi8_mask(s1, _mm512_loadu_si512(b + 65u), vsl);
                    if ((lo | hi) != 0u)
                    {
                        const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);
                        const uint64_t ep = q + (uint64_t)off + 2u;
                        pos = ep < len ? ep : len;
                        closed = true;
                        break;
                    }
                    q += 128u;
                }
                while (!closed && q < len)
                {
                    const __m512i cv = _mm512_loadu_si512((const void*)(src + q));
                    const uint64_t ms = (uint64_t)_mm512_cmpeq_epi8_mask(cv, vst);
                    const uint64_t ml = (uint64_t)_mm512_cmpeq_epi8_mask(cv, vsl);
                    const uint64_t endm = ms & ((ml >> 1) | ((uint64_t)(q + 64u < len && src[q + 64u] == '/') << 63));
                    if (endm != 0u)
                    {
                        const uint64_t ep = q + (uint64_t)__builtin_ctzll(endm) + 2u;
                        pos = ep < len ? ep : len;
                        closed = true;
                        break;
                    }
                    q += 64u;
                }
                if (!closed) break;
                continue;
            }
            if (p + 1u < len && src[p + 1u] == '/')
            {
                uint64_t q = p + 2u;
                while (q < len)
                {
                    const __m512i cv = _mm512_loadu_si512((const void*)(src + q));
                    const uint64_t cnl = (uint64_t)_mm512_cmpeq_epi8_mask(cv, vnl);
                    if (cnl != 0u)
                    {
                        const uint64_t cbs = (uint64_t)_mm512_cmpeq_epi8_mask(cv, vbs);
                        const uint64_t ccr = (uint64_t)_mm512_cmpeq_epi8_mask(cv, vcr);
                        if (ccr == 0u)
                        {
                            const uint64_t unl = cnl & ~(cbs << 1);
                            if (unl != 0u)
                            {
                                const uint64_t np = q + (uint64_t)__builtin_ctzll(unl);
                                result = np + 1u < len ? np + 1u : len;
                                break;
                            }
                            q += 64u - (cbs >> 63);
                            continue;
                        }
                        const uint64_t np = q + (uint64_t)__builtin_ctzll(cnl);
                        if (np >= len) { result = len; break; }
                        if (np > 0u && (src[np - 1u] == '\\' || (np > 1u && src[np - 1u] == '\r' && src[np - 2u] == '\\')))
                        {
                            q = np + 1u;
                            continue;
                        }
                        result = np + 1u < len ? np + 1u : len;
                        break;
                    }
                    q += 64u;
                }
                break;
            }
            pos = p + 1u;
            continue;
        }
        {
            const __m512i vqc = (c == '"') ? vdq : vsq;
            uint64_t q = p + 1u;
            uint64_t prev_esc = 0u;
            while (q < len)
            {
                const __m512i qv = _mm512_loadu_si512((const void*)(src + q));
                const uint64_t qm = (uint64_t)_mm512_cmpeq_epi8_mask(qv, vqc);
                const uint64_t qnl = (uint64_t)_mm512_cmpeq_epi8_mask(qv, vnl);
                const uint64_t qbs = (uint64_t)_mm512_cmpeq_epi8_mask(qv, vbs);
                const uint64_t qcr = (uint64_t)_mm512_cmpeq_epi8_mask(qv, vcr);
                if (__builtin_expect(qcr != 0u && qbs != 0u, 0))
                {
                    if (prev_esc != 0u && q < len) q += (src[q] == '\r' && q + 1u < len && src[q + 1u] == '\n') ? 2u : 1u;
                    while (q < len)
                    {
                        const uint8_t qc = src[q];
                        if (qc == '\\' && q + 1u < len)
                        {
                            q += (src[q + 1u] == '\r' && q + 2u < len && src[q + 2u] == '\n') ? 3u : 2u;
                            continue;
                        }
                        if (qc == c) { q += 1u; break; }
                        if (qc == '\n') break;
                        q += 1u;
                    }
                    break;
                }
                uint64_t stop;
                if (__builtin_expect((qbs | prev_esc) == 0u, 1))
                {
                    stop = qm | qnl;
                }
                else
                {
                    const uint64_t esc = ref_escaped_mask_fast(qbs, &prev_esc);
                    stop = (qm | qnl) & ~esc;
                }
                if (stop != 0u)
                {
                    const uint32_t sb = (uint32_t)__builtin_ctzll(stop);
                    const uint64_t sp = q + (uint64_t)sb;
                    if (sp >= len) { q = len; break; }
                    q = (src[sp] == c) ? (sp + 1u) : sp;
                    break;
                }
                q += 64u;
            }
            pos = q < len ? q : len;
        }
    }
    return result;
}

static inline __attribute__((always_inline)) __m512i ref_skip_events(__m512i cur, __m512i next)
{
    static const uint8_t first[64] __attribute__((aligned(64))) = {
        ['/'] = 1 | 4, ['*'] = 2, ['#'] = 8, ['"'] = 16, ['\''] = 16,
    };
    static const uint8_t follow[128] __attribute__((aligned(64))) = {
        ['*'] = 1, ['/'] = 2 | 4, ['d'] = 8,
    };
    const __m512i a = _mm512_permutexvar_epi8(_mm512_min_epu8(cur, _mm512_set1_epi8(63)), _mm512_load_si512(first));
    const __m512i b = _mm512_permutex2var_epi8(_mm512_load_si512(follow), _mm512_min_epu8(next, _mm512_set1_epi8(127)),
                                              _mm512_load_si512(follow + 64u));
    return _mm512_and_si512(a, _mm512_xor_si512(b, _mm512_set1_epi8(8 | 16)));
}

// Returns the position of the depth-0 directive the scan stops at, and its kind.
__attribute__((noinline))
static uint64_t ref_scan(const uint8_t* restrict src, uint64_t pos, uint64_t len, bool allow_elif_else, int* out_kind)
{
    uint32_t nest = 0u;
    bool in_bc = false;
    bool done = false;
    uint64_t stop_at = UINT64_MAX;
    int kind = STOP_NONE;
    const __m512i vslash = _mm512_set1_epi8('/');
    const __m512i vstar = _mm512_set1_epi8('*');
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i vbs = _mm512_set1_epi8('\\');

    while (pos < len && !done)
    {
        if (__builtin_expect(in_bc, 0))
        {
            uint64_t bc_pos = pos;
            pos = len;
            while (bc_pos < len)
            {
                const uint8_t* const b = src + bc_pos;
                const __mmask64 s0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b), vstar);
                const __mmask64 s1 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b + 64u), vstar);
                const uint64_t lo = _mm512_mask_cmpeq_epi8_mask(s0, _mm512_loadu_si512(b + 1u), vslash);
                const uint64_t hi = _mm512_mask_cmpeq_epi8_mask(s1, _mm512_loadu_si512(b + 65u), vslash);
                if ((lo | hi) == 0u)
                {
                    bc_pos += 128u;
                    continue;
                }
                const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);
                pos = bc_pos + off + 2u;
                in_bc = false;
                break;
            }
            continue;
        }

        const __m512i cur = _mm512_loadu_si512(src + pos);
        const __m512i next = _mm512_loadu_si512(src + pos + 1u);
        const __m512i flags = ref_skip_events(cur, next);
        const uint64_t opens = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(1));
        const uint64_t closes = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(2));
        const uint64_t pairs = opens | closes;
        const uint64_t stops = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(4 | 8 | 16));
        const uint64_t overlaps = pairs & ((pairs >> 1) | (UINT64_C(1) << 63));
        if (__builtin_expect((overlaps | stops) == 0u, 1))
        {
            in_bc = (opens > closes);
            pos += 64u;
            continue;
        }

        const uint64_t line_stops = _mm512_test_epi8_mask(flags, _mm512_set1_epi8(4 | 16));
        const uint64_t events = opens | stops;
        uint64_t remaining = UINT64_MAX;
        bool jumped = false;
        while (!done)
        {
            const uint64_t ev = (in_bc ? closes : events) & remaining;
            if (ev == 0u) break;
            const uint32_t b = (uint32_t)__builtin_ctzll(ev);
            const uint64_t hpos = pos + b;
            if (in_bc || ((opens >> b) & 1u) != 0u)
            {
                in_bc = !in_bc;
                if (b >= 62u)
                {
                    pos = hpos + 2u;
                    jumped = true;
                    break;
                }
                remaining = UINT64_MAX << (b + 2u);
                continue;
            }
            if (((line_stops >> b) & 1u) != 0u)
            {
                const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vnl);
                const uint64_t bs = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vbs);
                const uint64_t slash = _mm512_cmpeq_epi8_mask(cur, vslash);
                const uint32_t after_off = b + 1u + (uint32_t)(src[hpos] == '/');
                const uint64_t nl_after = (after_off < 64u) ? (nl & (~UINT64_C(0) << after_off)) : 0u;
                if (nl_after != 0u)
                {
                    const uint32_t nb = (uint32_t)__builtin_ctzll(nl_after);
                    const uint64_t between = ((UINT64_C(1) << nb) - 1u) & (~UINT64_C(0) << after_off);
                    const uint64_t check_sp = (src[hpos] == '/') ? bs : ((uint64_t)slash | bs);
                    if ((check_sp & between) == 0u)
                    {
                        if (nb == 63u)
                        {
                            pos += 64u;
                            jumped = true;
                            break;
                        }
                        remaining = UINT64_MAX << (nb + 1u);
                        continue;
                    }
                }
                pos = (src[hpos] == '/') ? ref_warp_line(src, hpos + 2u, len) : ref_warp_directive_line(src, hpos, len);
                jumped = true;
                break;
            }
            remaining = ev & (ev - 1u);
            uint64_t q = hpos + 1u;
            uint8_t c0 = src[q];
            if (__builtin_expect(c0 != 'e' && c0 != 'i', 0))
            {
                if (c0 != ' ' && c0 != '\t') continue;
                while (q < len && (src[q] == ' ' || src[q] == '\t')) q += 1u;
                c0 = src[q];
                if (c0 != 'e' && c0 != 'i') continue;
            }
            if (__builtin_expect(hpos > 0u && src[hpos - 1u] != '\n', 0) && !ref_is_line_start_hash(src, hpos)) continue;
            uint16_t d2 = 0u;
            if (q + 1u < len) memcpy(&d2, src + q, 2u);
            if (d2 == (uint16_t)('e' | ('n' << 8)) && q + 5u <= len && memcmp(src + q + 2u, "dif", 3u) == 0 && !ident_lut[src[q + 5u]])
            {
                if (nest > 0u) nest -= 1u;
                else
                {
                    stop_at = hpos;
                    kind = STOP_ENDIF;
                    done = true;
                }
            }
            else if (d2 == (uint16_t)('i' | ('f' << 8)))
            {
                if (!ident_lut[src[q + 2u]] ||
                    (q + 5u <= len && memcmp(src + q + 2u, "def", 3u) == 0 && !ident_lut[src[q + 5u]]) ||
                    (q + 6u <= len && memcmp(src + q + 2u, "ndef", 4u) == 0 && !ident_lut[src[q + 6u]]))
                {
                    nest += 1u;
                }
            }
            else if (nest == 0u && allow_elif_else && d2 == (uint16_t)('e' | ('l' << 8)))
            {
                if (q + 4u <= len && memcmp(src + q + 2u, "se", 2u) == 0 && !ident_lut[src[q + 4u]])
                {
                    stop_at = hpos;
                    kind = STOP_ELSE;
                    done = true;
                }
                else if (q + 4u <= len && memcmp(src + q + 2u, "if", 2u) == 0 && !ident_lut[src[q + 4u]])
                {
                    stop_at = hpos;
                    kind = STOP_ELIF;
                    done = true;
                }
            }
        }
        if (!done && !jumped) pos += 64u;
    }
    *out_kind = kind;
    return stop_at;
}

// ---------------------------------------------------------------------------------------------------------------
// new: segmented fills.
// ---------------------------------------------------------------------------------------------------------------
typedef struct
{
    uint64_t blocks;
    uint64_t fallbacks;
    uint64_t fallback_bytes;
    uint64_t cands;
} NewStats;
static NewStats g_ns;

// A chain starts at each bit of x (and at bit 0 if cin) and runs upward through the bits r sets; it marks every
// position it visits and the first position past the run. cout says the chain is still running past bit 63.
static inline __attribute__((always_inline)) uint64_t seg_fill(uint64_t x, uint64_t r, uint64_t cin, uint64_t* cout)
{
    unsigned long long s;
    const unsigned char c = _addcarry_u64((unsigned char)cin, x & r, r, &s);
    *cout = c;
    return (s ^ r) | x;
}

// The directive after a '#' at h: +1 for #if/#ifdef/#ifndef, -1 for #endif, 2 for #else, 3 for #elif, 0 otherwise.
// Spaces and tabs may follow the '#'. Branch-free but for the blank run longer than 31.
static inline __attribute__((always_inline)) int classify_directive(const uint8_t* src, uint64_t h)
{
    const __m256i v = _mm256_loadu_si256((const void*)(src + h + 1u));
    const uint32_t blank = (uint32_t)_mm256_cmpeq_epi8_mask(v, _mm256_set1_epi8(' ')) |
                           (uint32_t)_mm256_cmpeq_epi8_mask(v, _mm256_set1_epi8('\t'));
    uint64_t q = h + 1u + (uint64_t)_tzcnt_u32(~blank);
    if (__builtin_expect(blank == UINT32_MAX, 0))
    {
        while (src[q] == ' ' || src[q] == '\t') q += 1u;
    }
    uint64_t w;
    memcpy(&w, src + q, 8u);
    const uint32_t w2 = (uint32_t)(w & 0xffffu);
    const uint64_t w4 = w & UINT64_C(0xffffffff);
    const uint64_t w5 = w & UINT64_C(0xffffffffff);
    const uint64_t w6 = w & UINT64_C(0xffffffffffff);
    const uint32_t n2 = !ident_lut[(uint8_t)(w >> 16)];
    const uint32_t n4 = !ident_lut[(uint8_t)(w >> 32)];
    const uint32_t n5 = !ident_lut[(uint8_t)(w >> 40)];
    const uint32_t n6 = !ident_lut[(uint8_t)(w >> 48)];
    const uint32_t is_if = (w2 == (uint32_t)('i' | ('f' << 8))) & n2;
    const uint32_t is_ifdef = (w5 == (UINT64_C(0x66656466) << 8 | 'i')) & n5;                 // "ifdef"
    const uint32_t is_ifndef = (w6 == (UINT64_C(0x6665646e66) << 8 | 'i')) & n6;              // "ifndef"
    const uint32_t is_endif = (w5 == (UINT64_C(0x6669646e) << 8 | 'e')) & n5;                 // "endif"
    const uint32_t is_else = (w4 == (UINT64_C(0x65736c) << 8 | 'e')) & n4;                    // "else"
    const uint32_t is_elif = (w4 == (UINT64_C(0x66696c) << 8 | 'e')) & n4;                    // "elif"
    return (int)(is_if | is_ifdef | is_ifndef) - (int)is_endif + 2 * (int)is_else + 3 * (int)is_elif;
}

// One logical line, exactly, from its start at p (in_bc says the line starts inside a block comment). Reports the
// '#' that begins a directive at or after min_h, and returns the next line's start, which is outside any comment.
__attribute__((noinline))
static uint64_t scalar_line(const uint8_t* src, uint64_t p, uint64_t len, bool in_bc, bool at_start, uint64_t min_h, uint64_t* out_h)
{
    *out_h = UINT64_MAX;
    if (in_bc)
    {
        while (p < len && !(src[p] == '*' && src[p + 1u] == '/')) p += 1u;
        p += 2u;
    }
    else if (at_start)
    {
        uint64_t q = p;
        while (src[q] == ' ' || src[q] == '\t') q += 1u;
        if (src[q] == '#' && q >= min_h) *out_h = q;
    }
    bool done = false;
    while (p < len && !done)
    {
        const uint8_t c = src[p];
        if (c == '\n')
        {
            p += 1u;
            done = !(p >= 2u && src[p - 2u] == '\\');
        }
        else if (c == '/' && src[p + 1u] == '*')
        {
            p += 2u;
            while (p < len && !(src[p] == '*' && src[p + 1u] == '/')) p += 1u;
            p += 2u;
        }
        else if (c == '/' && src[p + 1u] == '/')
        {
            p += 2u;
            for (;;)
            {
                while (p < len && src[p] != '\n') p += 1u;
                p += 1u;
                if (p >= len || !(p >= 2u && src[p - 2u] == '\\')) break;
            }
            done = true;
        }
        else if (c == '"' || c == '\'')
        {
            p += 1u;
            while (p < len && src[p] != c && src[p] != '\n')
            {
                p += (src[p] == '\\' && p + 1u < len) ? 2u : 1u;
            }
            if (p < len && src[p] == c) p += 1u;
        }
        else
        {
            p += 1u;
        }
    }
    return p < len ? p : len;
}

__attribute__((noinline))
static uint64_t new_scan(const uint8_t* restrict src, uint64_t pos, uint64_t len, bool allow_elif_else, int* out_kind)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i vbs = _mm512_set1_epi8('\\');
    const __m512i vsl = _mm512_set1_epi8('/');
    const __m512i vst = _mm512_set1_epi8('*');
    const __m512i vdq = _mm512_set1_epi8('"');
    const __m512i vsq = _mm512_set1_epi8('\'');
    const __m512i vhs = _mm512_set1_epi8('#');
    const __m512i vsp = _mm512_set1_epi8(' ');
    const __m512i vtb = _mm512_set1_epi8('\t');
    const __m512i vcr = _mm512_set1_epi8('\r');

    uint32_t nest = 0u;
    uint64_t stop_at = UINT64_MAX;
    int kind = STOP_NONE;
    uint64_t in_bc = 0u;       // inside a block comment at the block's first byte
    uint64_t ls_carry = 1u;    // the block's first byte is in a line's leading blanks (a line starts at pos)
    uint64_t poison = 0u;      // the block's first byte is in a line's tail after a quote or //
    uint64_t bs_carry = 0u;    // the byte before the block is a backslash
    uint64_t edge_o = 0u;      // the byte before the block opened a comment with the block's first byte
    uint64_t edge_c = 0u;      // ... or closed one
    uint64_t ls_pos = pos;     // start of the logical line in progress at the block's first byte
    uint64_t ls_in_bc = 0u;    // whether that line started inside a block comment
    bool done = false;

    while (pos < len && !done)
    {
        const __m512i cur = _mm512_loadu_si512(src + pos);
        const __m512i next = _mm512_loadu_si512(src + pos + 1u);
        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(cur, vsl);
        const __mmask64 k_st = _mm512_cmpeq_epi8_mask(cur, vst);
        const uint64_t opens = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_sl, next, vst);
        const uint64_t closes = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_st, next, vsl);
        const uint64_t lcom = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_sl, next, vsl);
        const uint64_t quotes = (uint64_t)_kor_mask64(_mm512_cmpeq_epi8_mask(cur, vdq), _mm512_cmpeq_epi8_mask(cur, vsq));
        const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vnl);
        const uint64_t bs = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vbs);
        const uint64_t hash = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vhs);
        const uint64_t ws = (uint64_t)_kor_mask64(_mm512_cmpeq_epi8_mask(cur, vsp), _mm512_cmpeq_epi8_mask(cur, vtb));
        const uint64_t cr = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vcr);
#ifdef SKIP_STATS
        g_ns.blocks += 1u;
#endif

        const uint64_t eol = nl & ~((bs << 1) | bs_carry);
        uint64_t bc_out;
        const uint64_t ic = seg_fill(opens, ~closes, in_bc, &bc_out);
        uint64_t poison_out;
        const uint64_t tail = seg_fill((quotes | lcom) & ~ic, ~eol, poison, &poison_out);
        // An opener in a line's tail may be inside a literal; /*/ and */* read by state; a pair split over the
        // block's edge with another pair on its second byte; and CR line ends. All go to the exact line scanner.
        const uint64_t amb = (opens & tail) | (opens & (closes >> 1)) | (closes & (opens >> 1)) | cr |
                             (edge_o & closes & 1u) | (edge_c & opens & 1u);
        if (__builtin_expect(amb != 0u, 0))
        {
            const uint64_t block_end = pos + 64u;
            uint64_t p = ls_pos;
            bool sc_bc = ls_in_bc != 0u;
#ifdef SKIP_STATS
            g_ns.fallbacks += 1u;
#endif
            while (p < block_end && p < len && !done)
            {
                uint64_t h;
                const uint64_t np = scalar_line(src, p, len, sc_bc, true, pos, &h);
#ifdef SKIP_STATS
                g_ns.fallback_bytes += np - p;
#endif
                sc_bc = false;
                p = np;
                if (h != UINT64_MAX)
                {
                    const int d = classify_directive(src, h);
#ifdef SKIP_STATS
        #ifdef SKIP_STATS
            g_ns.cands += 1u;
#endif
#endif
                    if (d == 1) nest += 1u;
                    else if (d == -1)
                    {
                        if (nest > 0u) nest -= 1u;
                        else { stop_at = h; kind = STOP_ENDIF; done = true; }
                    }
                    else if (d >= 2 && nest == 0u && allow_elif_else)
                    {
                        stop_at = h; kind = d; done = true;
                    }
                }
            }
            pos = p;
            in_bc = 0u; ls_carry = 1u; poison = 0u; bs_carry = 0u; edge_o = 0u; edge_c = 0u;
            ls_pos = p; ls_in_bc = 0u;
            continue;
        }

        uint64_t lead_out;
        const uint64_t lead = seg_fill((eol << 1) | ls_carry, ws, 0u, &lead_out);
        uint64_t dirs = hash & lead & ~ws & ~ic;
        while (__builtin_expect(dirs != 0u, 0))
        {
            const uint64_t h = pos + (uint64_t)_tzcnt_u64(dirs);
            dirs &= dirs - 1u;
            const int d = classify_directive(src, h);
#ifdef SKIP_STATS
            g_ns.cands += 1u;
#endif
            if (d == 1) nest += 1u;
            else if (d == -1)
            {
                if (nest > 0u) nest -= 1u;
                else { stop_at = h; kind = STOP_ENDIF; done = true; break; }
            }
            else if (d >= 2 && nest == 0u && allow_elif_else)
            {
                stop_at = h; kind = d; done = true; break;
            }
        }

        // The line in progress at the next block's first byte, and whether it began inside a comment.
        const uint64_t has_eol = (uint64_t)(eol != 0u);
        const uint64_t last = 63u - (uint64_t)_lzcnt_u64(eol | 1u);
        ls_pos = has_eol ? (pos + last + 1u) : ls_pos;
        ls_in_bc = has_eol ? ((ic >> last) & 1u) : ls_in_bc;
        in_bc = bc_out;
        ls_carry = lead_out | (eol >> 63);
        poison = poison_out;
        bs_carry = bs >> 63;
        edge_o = opens >> 63;
        edge_c = closes >> 63;
        pos += 64u;
    }
    *out_kind = kind;
    return stop_at;
}

// ---------------------------------------------------------------------------------------------------------------
// newk: the same scanner with every mask and carry kept in mask registers (KADDQ for the fills), no mask moved to a
// general register on the common path, and the exact scanner restarted from the last block start that was outside a
// line's tail (where the lexical state is the comment flag and the leading-blank flag alone).
// ---------------------------------------------------------------------------------------------------------------
static inline __attribute__((always_inline)) __mmask64 k_fill(__mmask64 x, __mmask64 r, __mmask64 cin, __mmask64* cout)
{
    const __mmask64 x2 = _kor_mask64(x, cin);
    const __mmask64 s = _kadd_mask64(_kand_mask64(x2, r), r);
    const __mmask64 f = _kor_mask64(_kxor_mask64(s, r), x2);
    *cout = _kshiftri_mask64(_kand_mask64(f, r), 63);
    return f;
}

__attribute__((noinline))
static uint64_t newk_scan(const uint8_t* restrict src, uint64_t pos, uint64_t len, bool allow_elif_else, int* out_kind)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i vbs = _mm512_set1_epi8('\\');
    const __m512i vsl = _mm512_set1_epi8('/');
    const __m512i vst = _mm512_set1_epi8('*');
    const __m512i vdq = _mm512_set1_epi8('"');
    const __m512i vsq = _mm512_set1_epi8('\'');
    const __m512i vhs = _mm512_set1_epi8('#');
    const __m512i vsp = _mm512_set1_epi8(' ');
    const __m512i vtb = _mm512_set1_epi8('\t');
    const __m512i vcr = _mm512_set1_epi8('\r');
    const __mmask64 k_zero = _cvtu64_mask64(0u);

    uint32_t nest = 0u;
    uint64_t stop_at = UINT64_MAX;
    int kind = STOP_NONE;
    __mmask64 k_in_bc = k_zero;
    __mmask64 k_poison = k_zero;
    __mmask64 k_ls = _cvtu64_mask64(1u);
    __mmask64 k_bs = k_zero;
    __mmask64 k_eo = k_zero;
    __mmask64 k_ec = k_zero;
    uint64_t clean_pos = pos;
    __mmask64 k_clean_bc = k_zero;
    __mmask64 k_clean_ls = _cvtu64_mask64(1u);
    bool done = false;

    while (pos < len && !done)
    {
        const __m512i cur = _mm512_loadu_si512(src + pos);
        const __m512i next = _mm512_loadu_si512(src + pos + 1u);
        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(cur, vsl);
        const __mmask64 k_st = _mm512_cmpeq_epi8_mask(cur, vst);
        const __mmask64 opens = _mm512_mask_cmpeq_epi8_mask(k_sl, next, vst);
        const __mmask64 closes = _mm512_mask_cmpeq_epi8_mask(k_st, next, vsl);
        const __mmask64 lcom = _mm512_mask_cmpeq_epi8_mask(k_sl, next, vsl);
        const __mmask64 quotes = _kor_mask64(_mm512_cmpeq_epi8_mask(cur, vdq), _mm512_cmpeq_epi8_mask(cur, vsq));
        const __mmask64 nl = _mm512_cmpeq_epi8_mask(cur, vnl);
        const __mmask64 bs = _mm512_cmpeq_epi8_mask(cur, vbs);
        const __mmask64 hash = _mm512_cmpeq_epi8_mask(cur, vhs);
        const __mmask64 ws = _kor_mask64(_mm512_cmpeq_epi8_mask(cur, vsp), _mm512_cmpeq_epi8_mask(cur, vtb));
        const __mmask64 cr = _mm512_cmpeq_epi8_mask(cur, vcr);

        // The last block start outside a line's tail: there the comment flag and the leading-blank flag are the state.
        const unsigned char clean = _kortestz_mask64_u8(k_poison, k_poison);
        clean_pos = clean ? pos : clean_pos;
        k_clean_bc = _kor_mask64(_kand_mask64(k_clean_bc, k_poison), _kandn_mask64(k_poison, k_in_bc));
        k_clean_ls = _kor_mask64(_kand_mask64(k_clean_ls, k_poison), _kandn_mask64(k_poison, k_ls));

        const __mmask64 eol = _kandn_mask64(_kor_mask64(_kshiftli_mask64(bs, 1), k_bs), nl);
        __mmask64 bc_out;
        const __mmask64 ic = k_fill(opens, _knot_mask64(closes), k_in_bc, &bc_out);
        __mmask64 poison_out;
        const __mmask64 tail = k_fill(_kandn_mask64(ic, _kor_mask64(quotes, lcom)), _knot_mask64(eol), k_poison, &poison_out);
        const __mmask64 amb = _kor_mask64(
            _kor_mask64(_kor_mask64(_kand_mask64(opens, tail), _kand_mask64(opens, _kshiftri_mask64(closes, 1))),
                        _kor_mask64(_kand_mask64(closes, _kshiftri_mask64(opens, 1)), cr)),
            _kor_mask64(_kand_mask64(k_eo, closes), _kand_mask64(k_ec, opens)));
        if (__builtin_expect(!_kortestz_mask64_u8(amb, amb), 0))
        {
            const uint64_t block_end = pos + 64u;
            uint64_t p = clean_pos;
            bool sc_bc = (_cvtmask64_u64(k_clean_bc) & 1u) != 0u;
            bool sc_start = (_cvtmask64_u64(k_clean_ls) & 1u) != 0u;
#ifdef SKIP_STATS
            g_ns.fallbacks += 1u;
#endif
            while (p < block_end && p < len && !done)
            {
                uint64_t h;
                const uint64_t np = scalar_line(src, p, len, sc_bc, sc_start, pos, &h);
#ifdef SKIP_STATS
                g_ns.fallback_bytes += np - p;
#endif
                sc_bc = false;
                sc_start = true;
                p = np;
                if (h != UINT64_MAX)
                {
                    const int d = classify_directive(src, h);
#ifdef SKIP_STATS
                    g_ns.cands += 1u;
#endif
                    if (d == 1) nest += 1u;
                    else if (d == -1)
                    {
                        if (nest > 0u) nest -= 1u;
                        else { stop_at = h; kind = STOP_ENDIF; done = true; }
                    }
                    else if (d >= 2 && nest == 0u && allow_elif_else)
                    {
                        stop_at = h; kind = d; done = true;
                    }
                }
            }
            pos = p;
            k_in_bc = k_zero; k_poison = k_zero; k_ls = _cvtu64_mask64(1u); k_bs = k_zero; k_eo = k_zero; k_ec = k_zero;
            clean_pos = p; k_clean_bc = k_zero; k_clean_ls = _cvtu64_mask64(1u);
            continue;
        }

        __mmask64 lead_out;
        const __mmask64 lead = k_fill(_kor_mask64(_kshiftli_mask64(eol, 1), k_ls), ws, k_zero, &lead_out);
        const __mmask64 k_dirs = _kandn_mask64(ic, _kandn_mask64(ws, _kand_mask64(hash, lead)));
        if (__builtin_expect(!_kortestz_mask64_u8(k_dirs, k_dirs), 0))
        {
            uint64_t dirs = _cvtmask64_u64(k_dirs);
            do
            {
                const uint64_t h = pos + (uint64_t)_tzcnt_u64(dirs);
                dirs &= dirs - 1u;
                const int d = classify_directive(src, h);
#ifdef SKIP_STATS
                g_ns.cands += 1u;
#endif
                if (d == 1) nest += 1u;
                else if (d == -1)
                {
                    if (nest > 0u) nest -= 1u;
                    else { stop_at = h; kind = STOP_ENDIF; done = true; break; }
                }
                else if (d >= 2 && nest == 0u && allow_elif_else)
                {
                    stop_at = h; kind = d; done = true; break;
                }
            } while (dirs != 0u);
        }

        k_in_bc = bc_out;
        k_poison = poison_out;
        k_ls = _kor_mask64(lead_out, _kshiftri_mask64(eol, 63));
        k_bs = _kshiftri_mask64(bs, 63);
        k_eo = _kshiftri_mask64(opens, 63);
        k_ec = _kshiftri_mask64(closes, 63);
        pos += 64u;
    }
    *out_kind = kind;
    return stop_at;
}

// ---------------------------------------------------------------------------------------------------------------
// cand: candidates first. The block loop looks only for '#', "/*" and "*/". It keeps the end of the last "*/" seen
// (after any "*/" the text is outside a block comment, whether or not it closed one) and the first "/*" after it.
// A '#' is judged where it stands: its keyword, the blanks before it on its line, and whether an opener is pending.
// A pending opener with a quote or // before it on its own line, and the overlaps /*/ and */*, hand the whole
// segment to the engine's scanner (ref), so the answer is the engine's in every case.
// ---------------------------------------------------------------------------------------------------------------
#define CAND_NONE UINT64_MAX
typedef struct
{
    uint64_t bails;
} CandStats;
static CandStats g_cs;

__attribute__((noinline))
static uint64_t cand_scan(const uint8_t* restrict src, uint64_t pos, uint64_t len, bool allow_elif_else, int* out_kind)
{
    const uint64_t start = pos;
    const __m512i vsl = _mm512_set1_epi8('/');
    const __m512i vst = _mm512_set1_epi8('*');
    const __m512i vhs = _mm512_set1_epi8('#');
    uint32_t nest = 0u;
    uint64_t stop_at = UINT64_MAX;
    int kind = STOP_NONE;
    uint64_t last_c_end = pos;      // just past the last "*/" (or the start): outside a block comment there
    uint64_t first_o = CAND_NONE;   // the first "/*" at or after last_c_end
    uint64_t edge_o = 0u;
    uint64_t edge_c = 0u;
    bool done = false;
    bool bail = false;

    while (pos < len && !done)
    {
        const __m512i cur = _mm512_loadu_si512(src + pos);
        const __m512i next = _mm512_loadu_si512(src + pos + 1u);
        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(cur, vsl);
        const __mmask64 k_st = _mm512_cmpeq_epi8_mask(cur, vst);
        const uint64_t opens = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_sl, next, vst);
        const uint64_t closes = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_st, next, vsl);
        uint64_t hash = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vhs);
        const uint64_t overlap = (opens & (closes >> 1)) | (closes & (opens >> 1)) | (edge_o & closes & 1u) | (edge_c & opens & 1u);
        if (__builtin_expect(overlap != 0u, 0))
        {
            bail = true;
            break;
        }
        while (__builtin_expect(hash != 0u, 0))
        {
            const uint32_t b = (uint32_t)_tzcnt_u64(hash);
            const uint64_t h = pos + b;
            hash &= hash - 1u;
            const int d = classify_directive(src, h);
            if (d == 0) continue;
            // Only blanks between the line's start and the '#'.
            uint64_t q = h;
            while (q > start && (src[q - 1u] == ' ' || src[q - 1u] == '\t')) q -= 1u;
            if (q > start && src[q - 1u] != '\n') continue;
            // The comment state at h: the delimiters before h in this block, then the carried ones.
            const uint64_t below = (UINT64_C(1) << b) - 1u;
            const uint64_t cb = closes & below;
            const uint64_t ob = opens & below;
            uint64_t fo;
            if (cb != 0u)
            {
                const uint32_t lc = 63u - (uint32_t)_lzcnt_u64(cb);
                const uint64_t oa = ob & ~((UINT64_C(2) << lc) - 1u);
                fo = oa != 0u ? pos + (uint64_t)_tzcnt_u64(oa) : CAND_NONE;
            }
            else
            {
                fo = first_o != CAND_NONE ? first_o : (ob != 0u ? pos + (uint64_t)_tzcnt_u64(ob) : CAND_NONE);
            }
            if (__builtin_expect(fo != CAND_NONE, 0))
            {
                // An opener is pending. It counts unless a quote or // precedes it on its line: then the engine decides.
                uint64_t ls = fo;
                bool plain = true;
                while (ls > start && src[ls - 1u] != '\n')
                {
                    const uint8_t c = src[ls - 1u];
                    if (c == '"' || c == '\'' || (c == '/' && src[ls] == '/')) plain = false;
                    ls -= 1u;
                }
                if (!plain)
                {
                    bail = true;
                    break;
                }
                continue;
            }
            if (d == 1) nest += 1u;
            else if (d == -1)
            {
                if (nest > 0u) nest -= 1u;
                else { stop_at = h; kind = STOP_ENDIF; done = true; break; }
            }
            else if (nest == 0u && allow_elif_else)
            {
                stop_at = h; kind = d; done = true; break;
            }
        }
        if (bail) break;
        // Carry the comment facts past this block.
        const uint64_t has_c = (uint64_t)(closes != 0u);
        const uint32_t lc = 63u - (uint32_t)_lzcnt_u64(closes | 1u);
        const uint64_t oa = has_c ? (opens & ~((UINT64_C(2) << lc) - 1u)) : opens;
        const uint64_t o_new = oa != 0u ? pos + (uint64_t)_tzcnt_u64(oa) : CAND_NONE;
        first_o = has_c ? o_new : (first_o != CAND_NONE ? first_o : o_new);
        last_c_end = has_c ? (pos + lc + 2u) : last_c_end;
        edge_o = opens >> 63;
        edge_c = closes >> 63;
        pos += 64u;
    }
    (void)last_c_end;
    uint64_t result = stop_at;
    if (bail)
    {
        g_cs.bails += 1u;
        result = ref_scan(src, start, len, allow_elif_else, &kind);
    }
    *out_kind = kind;
    return result;
}

// ---------------------------------------------------------------------------------------------------------------
typedef struct
{
    const uint8_t* text;
    uint64_t len;
    uint64_t stop;
    uint32_t allow;
    uint32_t kind;
} Seg;

int main(int argc, char** argv)
{
    int result = 1;
    if (argc >= 2)
    {
        const int reps = argc >= 3 ? atoi(argv[2]) : 1;
        const char* const which = argc >= 4 ? argv[3] : "both";
        FILE* const f = fopen(argv[1], "rb");
        if (f != NULL)
        {
            fseek(f, 0, SEEK_END);
            const long fsz = ftell(f);
            fseek(f, 0, SEEK_SET);
            uint8_t* const blob = aligned_alloc(64u, ((size_t)fsz + 1024u + 63u) & ~(size_t)63u);
            memset(blob + fsz, 0, 1024u);
            if (fread(blob, 1u, (size_t)fsz, f) == (size_t)fsz)
            {
                uint32_t nseg = 0u;
                uint64_t o = 0u;
                while (o + 32u <= (uint64_t)fsz)
                {
                    uint64_t hdr[4];
                    memcpy(hdr, blob + o, 32u);
                    o += 32u + hdr[0];
                    nseg += 1u;
                }
                Seg* const segs = calloc(nseg, sizeof(Seg));
                // Each segment gets a copy with a '\n' before it and zero bytes after it, as the source arena has.
                uint64_t total = 0u;
                o = 0u;
                for (uint32_t i = 0u; i < nseg; i += 1u)
                {
                    uint64_t hdr[4];
                    memcpy(hdr, blob + o, 32u);
                    total += hdr[0] + 512u;
                    o += 32u + hdr[0];
                }
                uint8_t* const arena = aligned_alloc(64u, (total + 4096u + 63u) & ~UINT64_C(63));
                memset(arena, 0, total + 4096u);
                uint64_t w = 64u;
                uint64_t bytes = 0u;
                o = 0u;
                for (uint32_t i = 0u; i < nseg; i += 1u)
                {
                    uint64_t hdr[4];
                    memcpy(hdr, blob + o, 32u);
                    arena[w - 1u] = '\n';
                    memcpy(arena + w, blob + o + 32u, hdr[0]);
                    segs[i] = (Seg){ .text = arena + w, .len = hdr[0], .stop = hdr[1], .allow = (uint32_t)hdr[2], .kind = (uint32_t)hdr[3] };
                    bytes += hdr[1];
                    w += hdr[0] + 512u;
                    o += 32u + hdr[0];
                }
                const bool do_ref = strcmp(which, "ref") == 0 || strcmp(which, "both") == 0;
                const bool do_new = strcmp(which, "new") == 0 || strcmp(which, "both") == 0;
                const bool do_newk = strcmp(which, "newk") == 0 || strcmp(which, "both") == 0;
                const bool do_cand = strcmp(which, "cand") == 0 || strcmp(which, "both") == 0;
                const bool do_hyb = strncmp(which, "hyb", 3u) == 0;
                const uint64_t hyb_min = do_hyb ? strtoull(which + 3, NULL, 10) : 0u;
                uint32_t bad_ref = 0u;
                uint32_t bad_new = 0u;
                for (uint32_t i = 0u; i < nseg; i += 1u)
                {
                    int k = 0;
                    if (do_ref)
                    {
                        const uint64_t s = ref_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (s != segs[i].stop || (uint32_t)k != segs[i].kind)
                        {
                            if (bad_ref < 5u) fprintf(stderr, "ref mismatch seg %u: got %llu kind %d, want %llu kind %u\n", i, (unsigned long long)s, k, (unsigned long long)segs[i].stop, segs[i].kind);
                            bad_ref += 1u;
                        }
                    }
                    if (do_new)
                    {
                        const uint64_t s = new_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (s != segs[i].stop || (uint32_t)k != segs[i].kind)
                        {
                            if (bad_new < 5u) fprintf(stderr, "new mismatch seg %u: got %llu kind %d, want %llu kind %u (len %llu)\n", i, (unsigned long long)s, k, (unsigned long long)segs[i].stop, segs[i].kind, (unsigned long long)segs[i].len);
                            bad_new += 1u;
                        }
                    }
                    if (do_hyb)
                    {
                        const uint64_t s = segs[i].stop >= hyb_min ? cand_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k)
                                                                  : ref_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (s != segs[i].stop || (uint32_t)k != segs[i].kind) bad_new += 1u;
                    }
                    if (do_cand)
                    {
                        const uint64_t s = cand_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (s != segs[i].stop || (uint32_t)k != segs[i].kind)
                        {
                            if (bad_new < 5u) fprintf(stderr, "cand mismatch seg %u: got %llu kind %d, want %llu kind %u (len %llu)\n", i, (unsigned long long)s, k, (unsigned long long)segs[i].stop, segs[i].kind, (unsigned long long)segs[i].len);
                            bad_new += 1u;
                        }
                    }
                    if (do_newk)
                    {
                        const uint64_t s = newk_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (s != segs[i].stop || (uint32_t)k != segs[i].kind)
                        {
                            if (bad_new < 5u) fprintf(stderr, "newk mismatch seg %u: got %llu kind %d, want %llu kind %u (len %llu)\n", i, (unsigned long long)s, k, (unsigned long long)segs[i].stop, segs[i].kind, (unsigned long long)segs[i].len);
                            bad_new += 1u;
                        }
                    }
                }
                printf("segments %u, bytes to the stops %llu, mismatches ref %u new %u\n", nseg, (unsigned long long)bytes, bad_ref, bad_new);
                if (do_new || do_newk)
                {
                    printf("new: blocks %llu, directive lines %llu, fallbacks %llu (%llu bytes scalar)\n", (unsigned long long)g_ns.blocks,
                           (unsigned long long)g_ns.cands, (unsigned long long)g_ns.fallbacks, (unsigned long long)g_ns.fallback_bytes);
                }
                if (do_cand || do_hyb) printf("cand: segments handed to ref %llu\n", (unsigned long long)g_cs.bails);
                if (do_hyb)
                {
                    uint64_t nlong = 0u;
                    uint64_t blong = 0u;
                    for (uint32_t i = 0u; i < nseg; i += 1u)
                    {
                        if (segs[i].stop >= hyb_min) { nlong += 1u; blong += segs[i].stop; }
                    }
                    printf("hyb: threshold %llu: %llu segments, %llu bytes go to cand\n", (unsigned long long)hyb_min, (unsigned long long)nlong, (unsigned long long)blong);
                }
                uint64_t sink = 0u;
                for (int r = 0; r < reps; r += 1)
                {
                    for (uint32_t i = 0u; i < nseg; i += 1u)
                    {
                        int k = 0;
                        if (do_ref) sink += ref_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (do_new) sink += new_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (do_newk) sink += newk_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (do_cand) sink += cand_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        if (do_hyb)
                        {
                            sink += segs[i].stop >= hyb_min ? cand_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k)
                                                            : ref_scan(segs[i].text, 0u, segs[i].len, segs[i].allow != 0u, &k);
                        }
                        sink += (uint64_t)k;
                    }
                }
                printf("reps %d which %s sink %llu\n", reps, which, (unsigned long long)sink);
                result = (bad_ref | bad_new) != 0u;
            }
            fclose(f);
        }
    }
    return result;
}
