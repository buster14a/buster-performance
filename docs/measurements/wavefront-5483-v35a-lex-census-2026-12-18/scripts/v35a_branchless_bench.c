// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Part 3b: True zero-branch-per-comment, zero-CLMUL 64B AVX-512 kernels (kA3, kB5, kB6)
// Built with: clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror

#define _GNU_SOURCE
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>

#define WF_LIKELY(x)   __builtin_expect(!!(x), 1)
#define WF_UNLIKELY(x) __builtin_expect(!!(x), 0)

enum
{
    T_EOF = 0, T_IDENT = 1, T_INT = 2, T_STR = 3, T_CHAR = 4,
    T_LPAREN = 16, T_RPAREN = 17, T_LBRACE = 18, T_RBRACE = 19,
    T_LBRACKET = 20, T_RBRACKET = 21, T_SEMI = 22, T_COMMA = 23,
    T_COLON = 24, T_QUESTION = 25, T_DOT = 26, T_ARROW = 27, T_BITNOT = 28,
    T_ASSIGN = 32, T_ADD_ASSIGN = 33, T_SUB_ASSIGN = 34, T_MUL_ASSIGN = 35,
    T_DIV_ASSIGN = 36, T_MOD_ASSIGN = 37, T_AND_ASSIGN = 38, T_OR_ASSIGN = 39,
    T_XOR_ASSIGN = 40, T_SHL_ASSIGN = 41, T_SHR_ASSIGN = 42,
    T_LOR = 43, T_LAND = 44, T_BITOR = 45, T_BITXOR = 46, T_AMP = 47,
    T_EQ = 48, T_NE = 49, T_LT = 50, T_LE = 51, T_GT = 52, T_GE = 53,
    T_SHL = 54, T_SHR = 55, T_PLUS = 56, T_MINUS = 57, T_STAR = 58,
    T_SLASH = 59, T_PERCENT = 60, T_LNOT = 61, T_DEC = 62, T_INC = 63,
};

#define CLS_STR    0x81u
#define CLS_CHAR   0x82u
#define CLS_HASH   0x83u
#define CLS_BSLASH 0x84u
#define CLS_RARE   0x85u
#define CLS_SLASH  0x86u
#define CLS_DUP    0x40u

static const uint8_t lut_lo[64] __attribute__((aligned(64))) = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, T_LNOT, CLS_STR, CLS_HASH,
    T_IDENT, T_PERCENT, T_AMP | CLS_DUP, CLS_CHAR,
    T_LPAREN, T_RPAREN, T_STAR, T_PLUS | CLS_DUP,
    T_COMMA, T_MINUS | CLS_DUP, T_DOT, CLS_SLASH,
    T_INT, T_INT, T_INT, T_INT, T_INT, T_INT, T_INT, T_INT,
    T_INT, T_INT, T_COLON, T_SEMI,
    T_LT | CLS_DUP, T_ASSIGN, T_GT | CLS_DUP, T_QUESTION,
};
static const uint8_t lut_hi[64] __attribute__((aligned(64))) = {
    CLS_RARE, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT,
    T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT,
    T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT,
    T_IDENT, T_IDENT, T_IDENT, T_LBRACKET, CLS_BSLASH, T_RBRACKET, T_BITXOR, T_IDENT,
    CLS_RARE, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT,
    T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT,
    T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT, T_IDENT,
    T_IDENT, T_IDENT, T_IDENT, T_LBRACE, T_BITOR | CLS_DUP, T_RBRACE, T_BITNOT, 0,
};
static const uint8_t iota64[64] __attribute__((aligned(64))) = {
     0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,15,
    16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,
    32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,
    48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,
};
static const uint8_t shift1_64[64] __attribute__((aligned(64))) = {
     1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,15,16,
    17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,
    33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,
    49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,
};
static const uint8_t op_first[128] __attribute__((aligned(64))) = {
    ['='] = 1, ['!'] = 1, ['*'] = 1, ['%'] = 1, ['^'] = 1,
    ['+'] = 1 | 2, ['-'] = 1 | 4 | 8, ['>'] = 1 | 8, ['<'] = 1 | 16,
    ['&'] = 1 | 32, ['|'] = 1 | 64,
};
static const uint8_t op_second[128] __attribute__((aligned(64))) = {
    ['='] = 1, ['+'] = 2, ['-'] = 4, ['>'] = 8, ['<'] = 16, ['&'] = 32, ['|'] = 64,
};
#define M_LO(c, ch) ((((uint32_t)(c) + (uint32_t)(ch)) & 127u))
#define M_HI(c, ch) ((((uint32_t)(c) + (uint32_t)(ch)) & 127u) - 64u)
static const uint8_t op_merge_lo[64] __attribute__((aligned(64))) = {
    [M_LO(T_AMP | CLS_DUP, '&')]   = T_LAND,
    [M_LO(T_PLUS | CLS_DUP, '+')]  = T_INC,
    [M_LO(T_MINUS | CLS_DUP, '-')] = T_DEC,
    [M_LO(T_BITOR | CLS_DUP, '=')] = T_OR_ASSIGN,
    [M_LO(T_AMP | CLS_DUP, '=')]   = T_AND_ASSIGN,
    [M_LO(T_LT | CLS_DUP, '<')]    = T_SHL,
    [M_LO(T_LT | CLS_DUP, '=')]    = T_LE,
    [M_LO(T_GT | CLS_DUP, '=')]    = T_GE,
    [M_LO(T_GT | CLS_DUP, '>')]    = T_SHR,
    [M_LO(T_PLUS | CLS_DUP, '=')]  = T_ADD_ASSIGN,
    [M_LO(T_MINUS | CLS_DUP, '=')] = T_SUB_ASSIGN,
    [M_LO(T_MINUS | CLS_DUP, '>')] = T_ARROW,
};
static const uint8_t op_merge_hi[64] __attribute__((aligned(64))) = {
    [M_HI(T_ASSIGN, '=')]          = T_EQ,
    [M_HI(T_BITOR | CLS_DUP, '|')] = T_LOR,
    [M_HI(T_BITXOR, '=')]          = T_XOR_ASSIGN,
    [M_HI(T_STAR, '=')]            = T_MUL_ASSIGN,
    [M_HI(T_SLASH, '=')]           = T_DIV_ASSIGN,
    [M_HI(T_PERCENT, '=')]         = T_MOD_ASSIGN,
    [M_HI(T_LNOT, '=')]            = T_NE,
};

// 128-byte LUT for kA3 warp: bit0='/', bit1='*', bit2='#', bit3='"', bit4='\'', bit5='\n', bit6=ws(' ','\t','\r')
static const uint8_t warp_lut_lo[64] __attribute__((aligned(64))) = {
    ['\t'] = 0x40, ['\n'] = 0x20, ['\r'] = 0x40, [' '] = 0x40,
    ['"']  = 0x08, ['#']  = 0x04, ['\''] = 0x10, ['*'] = 0x02, ['/'] = 0x01,
};
static const uint8_t warp_lut_hi[64] __attribute__((aligned(64))) = { 0 };

#define TILE_CAP 65536u
static uint8_t  g_out_kind[TILE_CAP + 128u] __attribute__((aligned(64)));
static uint8_t  g_out_len[TILE_CAP + 128u]  __attribute__((aligned(64)));
static uint8_t  g_out_rel[TILE_CAP + 128u]  __attribute__((aligned(64)));
static uint32_t g_blk_base[TILE_CAP + 128u] __attribute__((aligned(64)));

typedef struct { uint64_t count, hash, aux; } KerRes;

static inline uint64_t skip_dir_line(const uint8_t* src, uint64_t pos, uint64_t len)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    uint64_t p = pos + 1u;
    while (p < len)
    {
        const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src + p), vnl);
        if (nl != 0u)
        {
            p += (uint64_t)__builtin_ctzll(nl) + 1u;
            if (p >= 2u && (src[p - 2u] == '\\' || (p >= 3u && src[p - 2u] == '\r' && src[p - 3u] == '\\'))) continue;
            return p < len ? p : len;
        }
        p += 64u;
    }
    return len;
}

static inline uint64_t skip_line_cmt(const uint8_t* src, uint64_t pos, uint64_t len)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    while (pos < len)
    {
        const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src + pos), vnl);
        if (nl != 0u)
        {
            pos += (uint64_t)__builtin_ctzll(nl) + 1u;
            if (pos >= len) break;
            if (src[pos - 2u] == '\\' || (pos >= 3u && src[pos - 2u] == '\r' && src[pos - 3u] == '\\')) continue;
            break;
        }
        pos += 64u;
    }
    return pos < len ? pos : len;
}

static inline uint64_t skip_string_lit(const uint8_t* src, uint64_t pos, uint64_t len)
{
    const uint8_t q = src[pos];
    uint64_t p = pos + 1u;
    while (p < len)
    {
        const uint8_t c = src[p++];
        if (c == '\\' && p < len) { p += 1u; continue; }
        if (c == q || c == '\n') break;
    }
    return p < len ? p : len;
}

// Branchless single-block /* ... */ mask computation (exact whenever <=1 active open & <=1 active close and none on lane 63).
// Returns non-zero in *out_need_fb ONLY when >=2 relevant transitions occur or lane 63 splits /* or */.
static inline uint64_t compute_bc_mask_branchless(
    uint64_t in_bc, uint64_t opens, uint64_t closes,
    uint64_t* out_next_in_bc, uint64_t* out_need_fb)
{
    if (in_bc)
    {
        // Only the FIRST close matters (opens before close are ignored in C!).
        const uint64_t c0 = closes & (0u - closes);
        const uint64_t c2 = c0 << 1;
        const uint64_t up_to_c = c0 ? (c2 | (c2 - 1u)) : ~UINT64_C(0);
        // Any open strictly after c0+1 re-opens a block comment
        const uint64_t o_after = opens & ~up_to_c;
        // If there's another close after o_after, or >=2 opens after, or c0/o_after on bit 63 -> fallback
        const uint64_t c_after = closes & ~up_to_c;
        const uint64_t need_fb = ((c0 | o_after) >> 63) | _blsr_u64(o_after) | (c_after & -(o_after ? (o_after << 2) : 0u))
                               | ((o_after != 0u && c_after != 0u) ? 1u : 0u);
        const uint64_t from_o  = o_after ? (0u - o_after) : 0u;
        *out_next_in_bc = (uint64_t)(c0 == 0u || o_after != 0u);
        *out_need_fb    = need_fb;
        return up_to_c | from_o;
    }
    else
    {
        // Only opens matter when in_bc == 0! Any closes before opens+2 are ignored.
        const uint64_t o0 = opens & (0u - opens);
        const uint64_t after_o2 = (o0 && ((o0 >> 62) == 0u)) ? (0u - (o0 << 2)) : 0u;
        const uint64_t c_valid  = closes & after_o2;
        const uint64_t c0       = c_valid & (0u - c_valid);
        const uint64_t c2       = c0 << 1;
        const uint64_t up_to_c  = c0 ? (c2 | (c2 - 1u)) : ~UINT64_C(0);
        const uint64_t o_after  = opens & ~up_to_c; // any second /* after */
        const uint64_t need_fb  = ((o0 | c0) >> 63) | o_after;
        const uint64_t from_o   = o0 ? (0u - o0) : 0u;
        *out_next_in_bc = (uint64_t)(o0 != 0u && c0 == 0u);
        *out_need_fb    = need_fb;
        return from_o & up_to_c;
    }
}

// =========================================================================
// Kernel A3: Part 3(a) TRUE Branchless 64B Comment + Whitespace + #if Warp
// Zero branches on /* open, /* interior, */ close, or single-block /*...*/!
// =========================================================================
static __attribute__((noinline)) KerRes kA3_true_branchless_warp64(const uint8_t* src, uint64_t len)
{
    const __m512i wlo = _mm512_load_si512(warp_lut_lo);
    const __m512i whi = _mm512_load_si512(warp_lut_hi);
    const __m512i v_01 = _mm512_set1_epi8(0x01); // '/'
    const __m512i v_02 = _mm512_set1_epi8(0x02); // '*'
    const __m512i v_1c = _mm512_set1_epi8(0x1c); // '#' | '"' | '\''
    const __m512i v_20 = _mm512_set1_epi8(0x20); // '\n'
    const __m512i v_60 = _mm512_set1_epi8(0x60); // ws + '\n'
    const __m512i v_7f = _mm512_set1_epi8(0x7f);

    uint64_t pos = 0u;
    uint64_t in_bc = 0u;
    uint64_t hash_lines = 0u;
    uint64_t dead_bytes = 0u;

    while (pos < len)
    {
        const __m512i v = _mm512_loadu_si512(src + pos);
        const __m512i vc = _mm512_min_epu8(v, v_7f);
        const __m512i f = _mm512_permutex2var_epi8(wlo, vc, whi);
        const uint64_t sl = (uint64_t)_mm512_test_epi8_mask(f, v_01);
        const uint64_t st = (uint64_t)_mm512_test_epi8_mask(f, v_02);
        const uint64_t sp = (uint64_t)_mm512_test_epi8_mask(f, v_1c);
        const uint64_t ws = (uint64_t)_mm512_test_epi8_mask(f, v_60);

        const uint64_t n64_sl = (uint64_t)(src[pos + 64u] == '/') << 63;
        const uint64_t n64_st = (uint64_t)(src[pos + 64u] == '*') << 63;
        const uint64_t opens  = sl & ((st >> 1) | n64_st);
        const uint64_t closes = st & ((sl >> 1) | n64_sl);
        const uint64_t lcmts  = sl & ((sl >> 1) | n64_sl);

        uint64_t next_in_bc = 0u, need_fb = 0u;
        const uint64_t bc_mask = compute_bc_mask_branchless(in_bc, opens, closes, &next_in_bc, &need_fb);
        const uint64_t active_stops = (sp | lcmts) & ~bc_mask;

        if (WF_LIKELY((need_fb | active_stops) == 0u))
        {
            const uint64_t chunk_m = (len - pos >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << (len - pos)) - 1u);
            dead_bytes += (uint64_t)__builtin_popcountll((bc_mask | ws) & chunk_m);
            in_bc = next_in_bc;
            pos += 64u;
            continue;
        }

        // Exact fallback for blocks with #, ", ', //, or >=2 comments
        uint64_t rem = (len - pos >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << (len - pos)) - 1u);
        const uint64_t events = opens | sp | lcmts;
        bool jumped = false;
        while (true)
        {
            const uint64_t ev = (in_bc ? closes : events) & rem;
            if (ev == 0u) break;
            const uint32_t b = (uint32_t)__builtin_ctzll(ev);
            const uint64_t hp = pos + b;
            if (in_bc || ((opens >> b) & 1u) != 0u)
            {
                in_bc ^= 1u;
                if (b >= 62u) { pos = hp + 2u; jumped = true; break; }
                rem &= UINT64_MAX << (b + 2u);
                continue;
            }
            const uint8_t ch = src[hp];
            if (ch == '/')
            {
                const uint64_t nl = (uint64_t)_mm512_test_epi8_mask(f, v_20);
                const uint64_t nla = (b + 2u < 64u) ? (nl & (UINT64_MAX << (b + 2u))) : 0u;
                if (nla != 0u)
                {
                    const uint32_t nb = (uint32_t)__builtin_ctzll(nla);
                    if (nb == 63u) { pos += 64u; jumped = true; break; }
                    rem &= UINT64_MAX << (nb + 1u);
                    continue;
                }
                pos = skip_line_cmt(src, hp + 2u, len);
                jumped = true;
                break;
            }
            if (ch == '"' || ch == '\'')
            {
                uint64_t p2 = skip_string_lit(src, hp, len);
                if (p2 < pos + 64u) { rem &= UINT64_MAX << (p2 - pos); continue; }
                pos = p2; jumped = true; break;
            }
            rem &= ~(UINT64_C(1) << b);
            bool at_sol = true;
            uint64_t back = hp;
            while (back > 0u)
            {
                uint8_t prev = src[back - 1u];
                if (prev == '\n') break;
                if (prev != ' ' && prev != '\t' && prev != '\r') { at_sol = false; break; }
                back -= 1u;
            }
            if (at_sol) hash_lines += 1u;
        }
        if (!jumped) pos += 64u;
    }
    return (KerRes){ hash_lines, dead_bytes, in_bc };
}

// =========================================================================
// Kernel B5: Part 3(b) TRUE Branchless 64B Structural Token-Start + Class Bitmask Extraction
// Zero branches on /* open, /* interior, */ close, inline /*...*/!
// Zero VPCOMPRESSB, zero tile writes — pure bitmask extraction floor on FULL C files!
// =========================================================================
static __attribute__((noinline)) KerRes kB5_true_branchless_tokmask64(const uint8_t* src, uint64_t len)
{
    const __m512i vlo   = _mm512_load_si512(lut_lo);
    const __m512i vhi   = _mm512_load_si512(lut_hi);
    const __m512i v_mlo = _mm512_load_si512(op_merge_lo);
    const __m512i v_mhi = _mm512_load_si512(op_merge_hi);
    const __m512i f_lo  = _mm512_load_si512(op_first);
    const __m512i f_hi  = _mm512_load_si512(op_first + 64u);
    const __m512i s_lo  = _mm512_load_si512(op_second);
    const __m512i s_hi  = _mm512_load_si512(op_second + 64u);
    const __m512i v2    = _mm512_set1_epi8(2);
    const __m512i v_80  = _mm512_set1_epi8((char)0x80);
    const __m512i v_40  = _mm512_set1_epi8(0x40);
    const __m512i v127  = _mm512_set1_epi8(127);
    const __m512i vsl   = _mm512_set1_epi8('/');
    const __m512i vst   = _mm512_set1_epi8('*');
    const __m512i vnl   = _mm512_set1_epi8('\n');

    uint64_t pos = 0u;
    uint64_t in_bc = 0u;
    uint64_t prev_word_bit = 0u;
    uint64_t total_toks = 0u;
    __m512i  acc = _mm512_setzero_si512();

    while (pos < len)
    {
        const __m512i v = _mm512_loadu_si512(src + pos);
        const __m512i v_next = _mm512_loadu_si512(src + pos + 1u);

        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(v, vsl);
        const __mmask64 k_st = _mm512_cmpeq_epi8_mask(v, vst);
        const uint64_t opens  = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_sl, v_next, vst);
        const uint64_t closes = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_st, v_next, vsl);

        uint64_t next_in_bc = 0u, need_fb = 0u;
        const uint64_t bc_mask = compute_bc_mask_branchless(in_bc, opens, closes, &next_in_bc, &need_fb);

        __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(vlo, v, vhi), _mm512_and_si512(v, v_80));
        uint64_t ws   = (uint64_t)_mm512_testn_epi8_mask(cls, cls) | bc_mask;
        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
        uint64_t hi_raw = (uint64_t)_mm512_movepi8_mask(cls);
        uint64_t hi   = hi_raw & ~bc_mask;

        if (WF_LIKELY((need_fb | hi) == 0u))
        {
            const uint64_t active = ~ws;
            const uint64_t punct  = active & ~word;
            uint64_t starts = (word & ~((word << 1) | prev_word_bit)) | punct;

            const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
            const __m512i second = _mm512_permutex2var_epi8(s_lo, _mm512_min_epu8(v_next, v127), s_hi);
            const uint64_t m_all_raw = (uint64_t)_mm512_mask_test_epi8_mask((__mmask64)active, first, second);
            const __m512i cls_c  = _mm512_andnot_si512(v_40, cls);
            const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls, v_next), v_mhi);
            cls = _mm512_mask_mov_epi8(cls_c, (__mmask64)m_all_raw, merged);
            starts &= ~(m_all_raw << 1);
            if (WF_UNLIKELY((int64_t)m_all_raw < 0))
            {
                starts &= ~(UINT64_C(1) << 63);
                pos += 63u;
                prev_word_bit = 0u;
                in_bc = 0u;
            }
            else
            {
                pos += 64u;
                prev_word_bit = word >> 63;
                in_bc = next_in_bc;
            }
            total_toks += (uint64_t)__builtin_popcountll(starts);
            acc = _mm512_xor_si512(acc, _mm512_maskz_mov_epi8((__mmask64)starts, cls));
            continue;
        }

        // Fallback: guaranteed strictly forward progress!
        if (in_bc && need_fb)
        {
            // closes != 0 is guaranteed when in_bc && need_fb
            const uint32_t c = (uint32_t)__builtin_ctzll(closes);
            in_bc = 0u;
            prev_word_bit = 0u;
            pos += (uint64_t)c + 2u;
            continue;
        }
        // Either !need_fb (so bc_mask is exact and hi != 0) OR (!in_bc && need_fb, so hi_raw != 0)
        const uint64_t stop_m = need_fb ? hi_raw : hi;
        const uint64_t eff_ws = need_fb ? (uint64_t)_mm512_testn_epi8_mask(cls, cls) : ws;
        const uint32_t sp = (uint32_t)__builtin_ctzll(stop_m);
        const uint64_t cmask = (UINT64_C(1) << sp) - 1u;
        const uint64_t active = (~eff_ws) & cmask;
        if (active != 0u)
        {
            const uint64_t cword  = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)active, cls, v2);
            const uint64_t punct  = active & ~cword;
            uint64_t starts = (cword & ~((cword << 1) | prev_word_bit)) | punct;
            const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
            const __m512i second = _mm512_permutex2var_epi8(s_lo, _mm512_min_epu8(v_next, v127), s_hi);
            const uint64_t m_all = (uint64_t)_mm512_mask_test_epi8_mask((__mmask64)(cmask & (cmask >> 1)), first, second);
            const __m512i cls_c  = _mm512_andnot_si512(v_40, cls);
            const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls, v_next), v_mhi);
            cls = _mm512_mask_mov_epi8(cls_c, (__mmask64)m_all, merged);
            starts &= ~(m_all << 1);
            total_toks += (uint64_t)__builtin_popcountll(starts);
            acc = _mm512_xor_si512(acc, _mm512_maskz_mov_epi8((__mmask64)starts, cls));
        }
        prev_word_bit = 0u;
        in_bc = 0u;
        const uint64_t hp = pos + sp;
        const uint8_t sc = src[hp];
        if (sc == '/' && src[hp + 1u] == '*') { in_bc = 1u; pos = hp + 2u; }
        else if (sc == '/' && src[hp + 1u] == '/')
        {
            const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
            const uint64_t nla = (sp + 2u < 64u) ? (nl & (UINT64_MAX << (sp + 2u))) : 0u;
            if (nla != 0u && src[pos + __builtin_ctzll(nla) - 1u] != '\\') pos = pos + (uint64_t)__builtin_ctzll(nla) + 1u;
            else pos = skip_line_cmt(src, hp + 2u, len);
        }
        else if (sc == '#') pos = skip_dir_line(src, hp, len);
        else if (sc == '"' || sc == '\'') { pos = skip_string_lit(src, hp, len); total_toks += 1u; }
        else if (sc == '/') { const bool ie = src[hp + 1u] == '='; pos = hp + (ie ? 2u : 1u); total_toks += 1u; }
        else if (sc == '\\' && (src[hp + 1u] == '\n' || (src[hp + 1u] == '\r' && src[hp + 2u] == '\n'))) pos = hp + (src[hp + 1u] == '\r' ? 3u : 2u);
        else pos = hp + 1u;
    }
    uint64_t tmp[8] __attribute__((aligned(64)));
    _mm512_store_si512(tmp, acc);
    return (KerRes){ total_toks, tmp[0] ^ tmp[1] ^ tmp[2] ^ tmp[3] ^ tmp[4] ^ tmp[5] ^ tmp[6] ^ tmp[7], in_bc };
}

// =========================================================================
// Kernel B6: Same true-branchless 64B comment core + real VPCOMPRESSB compact tile emission
// =========================================================================
static __attribute__((noinline)) KerRes kB6_true_branchless_emit64(const uint8_t* src, uint64_t len)
{
    const __m512i vlo    = _mm512_load_si512(lut_lo);
    const __m512i vhi    = _mm512_load_si512(lut_hi);
    const __m512i v_iota = _mm512_load_si512(iota64);
    const __m512i v_sh1  = _mm512_load_si512(shift1_64);
    const __m512i v_mlo  = _mm512_load_si512(op_merge_lo);
    const __m512i v_mhi  = _mm512_load_si512(op_merge_hi);
    const __m512i f_lo   = _mm512_load_si512(op_first);
    const __m512i f_hi   = _mm512_load_si512(op_first + 64u);
    const __m512i s_lo   = _mm512_load_si512(op_second);
    const __m512i s_hi   = _mm512_load_si512(op_second + 64u);
    const __m512i v2     = _mm512_set1_epi8(2);
    const __m512i v_80   = _mm512_set1_epi8((char)0x80);
    const __m512i v_40   = _mm512_set1_epi8(0x40);
    const __m512i v127   = _mm512_set1_epi8(127);
    const __m512i vsl    = _mm512_set1_epi8('/');
    const __m512i vst    = _mm512_set1_epi8('*');
    const __m512i vnl    = _mm512_set1_epi8('\n');

    uint64_t pos = 0u;
    uint64_t in_bc = 0u;
    uint32_t prev_len = 0u;
    uint32_t count = 0u;
    uint32_t blk_idx = 0u;
    uint64_t total_toks = 0u;
    uint64_t kind_sum = 0u;

    while (pos < len)
    {
        if (WF_UNLIKELY(count >= 49152u))
        {
            total_toks += count;
            for (uint32_t i = 0u; i < count; i += 64u) kind_sum += g_out_kind[i];
            count = 0u; blk_idx = 0u; prev_len = 0u;
        }
        const __m512i v = _mm512_loadu_si512(src + pos);
        const __m512i v_next = _mm512_loadu_si512(src + pos + 1u);

        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(v, vsl);
        const __mmask64 k_st = _mm512_cmpeq_epi8_mask(v, vst);
        const uint64_t opens  = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_sl, v_next, vst);
        const uint64_t closes = (uint64_t)_mm512_mask_cmpeq_epi8_mask(k_st, v_next, vsl);

        uint64_t next_in_bc = 0u, need_fb = 0u;
        const uint64_t bc_mask = compute_bc_mask_branchless(in_bc, opens, closes, &next_in_bc, &need_fb);

        __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(vlo, v, vhi), _mm512_and_si512(v, v_80));
        uint64_t ws   = (uint64_t)_mm512_testn_epi8_mask(cls, cls) | bc_mask;
        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
        uint64_t hi_raw = (uint64_t)_mm512_movepi8_mask(cls);
        uint64_t hi   = hi_raw & ~bc_mask;

        if (WF_LIKELY((need_fb | hi) == 0u))
        {
            const int64_t prev_w = -(int64_t)(prev_len != 0u);
            const uint32_t ext = (uint32_t)__builtin_ctzll(~(word & (uint64_t)prev_w));
            if (count + (uint32_t)prev_w < TILE_CAP) g_out_len[count + (uint32_t)prev_w] = (uint8_t)(prev_len + ext);
            const uint64_t skip_m = ~UINT64_C(0) << ext;

            const uint64_t active = (~ws) & skip_m;
            const uint64_t cword  = word & skip_m;
            const uint64_t punct  = active & ~cword;
            uint64_t starts = (cword & ~(cword << 1)) | punct;
            uint64_t ends   = (cword & ~(cword >> 1)) | punct;

            const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
            const __m512i second = _mm512_permutex2var_epi8(s_lo, _mm512_min_epu8(v_next, v127), s_hi);
            const uint64_t m_all_raw = (uint64_t)_mm512_mask_test_epi8_mask((__mmask64)active, first, second);
            const __m512i cls_c  = _mm512_andnot_si512(v_40, cls);
            const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls, v_next), v_mhi);
            cls = _mm512_mask_mov_epi8(cls_c, (__mmask64)m_all_raw, merged);
            starts &= ~(m_all_raw << 1);
            ends   &= ~m_all_raw;

            const uint32_t ntok = (uint32_t)__builtin_popcountll(starts);
            const __m512i sp_v = _mm512_maskz_compress_epi8((__mmask64)starts, v_iota);
            const __m512i ep_v = _mm512_maskz_compress_epi8((__mmask64)ends, v_sh1);
            const __m512i pk   = _mm512_permutexvar_epi8(sp_v, cls);
            const __m512i pl   = _mm512_sub_epi8(ep_v, sp_v);
            _mm512_storeu_si512(g_out_kind + count, pk);
            _mm512_storeu_si512(g_out_len + count, pl);
            _mm512_storeu_si512(g_out_rel + count, sp_v);
            g_blk_base[blk_idx & 65535u] = (uint32_t)pos;
            blk_idx += (ntok != 0u);
            count += ntok;
            if (WF_UNLIKELY((int64_t)m_all_raw < 0))
            {
                count -= 1u;
                pos += g_out_rel[count];
                prev_len = 0u;
                in_bc = 0u;
            }
            else
            {
                prev_len = (uint32_t)__builtin_clzll(~word);
                pos += 64u;
                in_bc = next_in_bc;
            }
            continue;
        }

        if (in_bc && need_fb)
        {
            const uint32_t c = (uint32_t)__builtin_ctzll(closes);
            in_bc = 0u;
            prev_len = 0u;
            pos += (uint64_t)c + 2u;
            continue;
        }
        const uint64_t stop_m = need_fb ? hi_raw : hi;
        const uint64_t eff_ws = need_fb ? (uint64_t)_mm512_testn_epi8_mask(cls, cls) : ws;
        const uint64_t eff_w  = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~eff_ws, cls, v2);
        const int64_t prev_w = -(int64_t)(prev_len != 0u);
        const uint32_t ext = (uint32_t)__builtin_ctzll(~(eff_w & (uint64_t)prev_w));
        if (count + (uint32_t)prev_w < TILE_CAP) g_out_len[count + (uint32_t)prev_w] = (uint8_t)(prev_len + ext);
        const uint64_t skip_m = ~UINT64_C(0) << ext;
        const uint32_t sp = (uint32_t)__builtin_ctzll(stop_m);
        const uint64_t cmask = ((UINT64_C(1) << sp) - 1u) & skip_m;
        const uint64_t active = (~eff_ws) & cmask;
        if (active != 0u)
        {
            const uint64_t cword = eff_w & cmask;
            const uint64_t punct = active & ~cword;
            uint64_t starts = (cword & ~(cword << 1)) | punct;
            uint64_t ends   = (cword & ~(cword >> 1)) | punct;
            const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
            const __m512i second = _mm512_permutex2var_epi8(s_lo, _mm512_min_epu8(v_next, v127), s_hi);
            const uint64_t m_all = (uint64_t)_mm512_mask_test_epi8_mask((__mmask64)(cmask & (cmask >> 1)), first, second);
            const __m512i cls_c  = _mm512_andnot_si512(v_40, cls);
            const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls, v_next), v_mhi);
            cls = _mm512_mask_mov_epi8(cls_c, (__mmask64)m_all, merged);
            starts &= ~(m_all << 1);
            ends   &= ~m_all;
            const uint32_t ntok = (uint32_t)__builtin_popcountll(starts);
            const __m512i sp_v = _mm512_maskz_compress_epi8((__mmask64)starts, v_iota);
            const __m512i ep_v = _mm512_maskz_compress_epi8((__mmask64)ends, v_sh1);
            _mm512_storeu_si512(g_out_kind + count, _mm512_permutexvar_epi8(sp_v, cls));
            _mm512_storeu_si512(g_out_len + count, _mm512_sub_epi8(ep_v, sp_v));
            _mm512_storeu_si512(g_out_rel + count, sp_v);
            count += ntok;
        }
        prev_len = 0u;
        in_bc = 0u;
        const uint64_t hp = pos + sp;
        const uint8_t sc = src[hp];
        if (sc == '/' && src[hp + 1u] == '*') { in_bc = 1u; pos = hp + 2u; }
        else if (sc == '/' && src[hp + 1u] == '/')
        {
            const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
            const uint64_t nla = (sp + 2u < 64u) ? (nl & (UINT64_MAX << (sp + 2u))) : 0u;
            if (nla != 0u && src[pos + __builtin_ctzll(nla) - 1u] != '\\') pos = pos + (uint64_t)__builtin_ctzll(nla) + 1u;
            else pos = skip_line_cmt(src, hp + 2u, len);
        }
        else if (sc == '#') pos = skip_dir_line(src, hp, len);
        else if (sc == '"' || sc == '\'')
        {
            const uint64_t end = skip_string_lit(src, hp, len);
            g_out_kind[count] = (sc == '"') ? T_STR : T_CHAR;
            g_out_len[count] = (uint8_t)((end - hp) < 255u ? (end - hp) : 255u);
            g_out_rel[count] = 0u;
            count += 1u;
            pos = end;
        }
        else if (sc == '/')
        {
            const bool ie = src[hp + 1u] == '=';
            g_out_kind[count] = ie ? T_DIV_ASSIGN : T_SLASH;
            g_out_len[count] = ie ? 2u : 1u;
            g_out_rel[count] = 0u;
            count += 1u;
            pos = hp + (ie ? 2u : 1u);
        }
        else if (sc == '\\' && (src[hp + 1u] == '\n' || (src[hp + 1u] == '\r' && src[hp + 2u] == '\n'))) pos = hp + (src[hp + 1u] == '\r' ? 3u : 2u);
        else pos = hp + 1u;
    }
    total_toks += count;
    for (uint32_t i = 0u; i < count; i += 64u) kind_sum += g_out_kind[i];
    return (KerRes){ total_toks, kind_sum, blk_idx };
}

static uint8_t* load_file_padded(const char* path, uint64_t* out_len)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror(path); exit(1); }
    struct stat st;
    if (fstat(fd, &st) != 0) { perror("fstat"); exit(1); }
    uint64_t len = (uint64_t)st.st_size;
    size_t alloc = (size_t)((len + 4096u + 4095u) & ~(uint64_t)4095u);
    uint8_t* buf = (uint8_t*)mmap(NULL, alloc, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (buf == MAP_FAILED) { perror("mmap"); exit(1); }
    (void)madvise(buf, alloc, MADV_HUGEPAGE);
    uint64_t got = 0u;
    while (got < len)
    {
        ssize_t r = read(fd, buf + got, (size_t)(len - got));
        if (r <= 0) { perror("read"); exit(1); }
        got += (uint64_t)r;
    }
    close(fd);
    memset(buf + len, 0, 256u);
    *out_len = len;
    return buf;
}

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char** argv)
{
    if (argc < 4) return 2;
    const char* path = argv[1];
    const char* ker  = argv[2];
    uint32_t reps    = (uint32_t)strtoul(argv[3], NULL, 10);
    uint64_t len = 0u;
    uint8_t* buf = load_file_padded(path, &len);
    if (strcmp(ker, "verify") == 0)
    {
        KerRes r3 = kA3_true_branchless_warp64(buf, len);
        KerRes r5 = kB5_true_branchless_tokmask64(buf, len);
        KerRes r6 = kB6_true_branchless_emit64(buf, len);
        printf("FILE=%s len=%llu\n", path, (unsigned long long)len);
        printf("  kA3_brless64: hash_lines=%llu dead_bytes=%llu in_bc=%llu\n", (unsigned long long)r3.count, (unsigned long long)r3.hash, (unsigned long long)r3.aux);
        printf("  kB5_brlessTM: toks=%llu acc=%016llx in_bc=%llu\n", (unsigned long long)r5.count, (unsigned long long)r5.hash, (unsigned long long)r5.aux);
        printf("  kB6_brlessEM: toks=%llu kind_sum=%llu blks=%llu\n", (unsigned long long)r6.count, (unsigned long long)r6.hash, (unsigned long long)r6.aux);
        return 0;
    }
    volatile uint64_t sink = 0u;
    double t0 = now_sec();
    for (uint32_t r = 0u; r < reps; r += 1u)
    {
        KerRes res = {0, 0, 0};
        if (strcmp(ker, "kA3_brless64") == 0) res = kA3_true_branchless_warp64(buf, len);
        else if (strcmp(ker, "kB5_brlessTM") == 0) res = kB5_true_branchless_tokmask64(buf, len);
        else if (strcmp(ker, "kB6_brlessEM") == 0) res = kB6_true_branchless_emit64(buf, len);
        else return 2;
        sink ^= res.count ^ res.hash;
    }
    double dt = now_sec() - t0;
    double tot = (double)len * (double)reps;
    printf("KERNEL=%s bytes=%llu reps=%u wall_s=%.6f GB_s=%.3f sink=%016llx\n",
           ker, (unsigned long long)len, reps, dt, (tot / 1e9) / dt, (unsigned long long)sink);
    return 0;
}
