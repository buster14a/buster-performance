// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Disposable Part 3 standalone 64 B branchless AVX-512 LEX microbenchmark for buster#5483 V3.5-A.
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

// Token kind constants matching c_wavefront_base.h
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


// Rolling 64K-token tile scratch matching WfTile (resident in L2/L1)
#define TILE_CAP 65536u
static uint8_t  g_out_kind[TILE_CAP + 128u] __attribute__((aligned(64)));
static uint8_t  g_out_len[TILE_CAP + 128u]  __attribute__((aligned(64)));
static uint32_t g_out_data[TILE_CAP + 128u] __attribute__((aligned(64)));
static uint8_t  g_out_rel[TILE_CAP + 128u]  __attribute__((aligned(64)));
static uint32_t g_blk_base[TILE_CAP + 128u] __attribute__((aligned(64)));

typedef struct
{
    uint64_t count;
    uint64_t hash;
    uint64_t aux;
} KerRes;

// =========================================================================
// Kernel 0: Pure 64B AVX-512 streaming read floor (2x unrolled 128B/iter)
// =========================================================================
static __attribute__((noinline)) KerRes k0_read_floor(const uint8_t* src, uint64_t len)
{
    __m512i a0 = _mm512_setzero_si512();
    __m512i a1 = _mm512_setzero_si512();
    uint64_t pos = 0u;
    for (; pos + 128u <= len; pos += 128u)
    {
        a0 = _mm512_xor_si512(a0, _mm512_loadu_si512(src + pos));
        a1 = _mm512_xor_si512(a1, _mm512_loadu_si512(src + pos + 64u));
    }
    for (; pos < len; pos += 64u)
    {
        a0 = _mm512_xor_si512(a0, _mm512_loadu_si512(src + pos));
    }
    __m512i ax = _mm512_xor_si512(a0, a1);
    uint64_t tmp[8] __attribute__((aligned(64)));
    _mm512_store_si512(tmp, ax);
    return (KerRes){ len, tmp[0] ^ tmp[1] ^ tmp[2] ^ tmp[3] ^ tmp[4] ^ tmp[5] ^ tmp[6] ^ tmp[7], 0u };
}

// =========================================================================
// Helper: scalar C17 comment + directive-line warp oracle for Part 3(a)
// Counts: (total directive '#' lines outside comments/quotes, total bytes inside /* */ + // + ws)
// =========================================================================
static __attribute__((noinline)) KerRes kA_oracle_scalar(const uint8_t* src, uint64_t len)
{
    uint64_t pos = 0u;
    uint64_t hash_lines = 0u;
    uint64_t dead_bytes = 0u; // /* */, //, ws/nl
    bool in_bc = false;
    bool line_start = true;
    while (pos < len)
    {
        uint8_t c = src[pos];
        if (in_bc)
        {
            dead_bytes += 1u;
            if (c == '*' && pos + 1u < len && src[pos + 1u] == '/')
            {
                dead_bytes += 1u;
                pos += 2u;
                in_bc = false;
                continue;
            }
            if (c == '\n') line_start = true;
            pos += 1u;
            continue;
        }
        if (c == '/' && pos + 1u < len && src[pos + 1u] == '*')
        {
            in_bc = true;
            dead_bytes += 2u;
            pos += 2u;
            continue;
        }
        if (c == '/' && pos + 1u < len && src[pos + 1u] == '/')
        {
            while (pos < len && src[pos] != '\n')
            {
                dead_bytes += 1u;
                pos += 1u;
            }
            continue;
        }
        if (c == '"' || c == '\'')
        {
            uint8_t q = c;
            line_start = false;
            pos += 1u;
            while (pos < len)
            {
                uint8_t d = src[pos++];
                if (d == '\\' && pos < len) { pos += 1u; continue; }
                if (d == q) break;
                if (d == '\n') { line_start = true; break; }
            }
            continue;
        }
        if (c == '\n') { dead_bytes += 1u; line_start = true; pos += 1u; continue; }
        if (c == ' ' || c == '\t' || c == '\r') { dead_bytes += 1u; pos += 1u; continue; }
        if (c == '#' && line_start) { hash_lines += 1u; }
        line_start = false;
        pos += 1u;
    }
    return (KerRes){ hash_lines, dead_bytes, 0u };
}

// =========================================================================
// Kernel A1: Part 3(a) — 64B Branchless Comment + Whitespace + Skipped-#if Fast-Warp
// Respects project_wavefront_lex_zen5_lessons:
//  - Branchless in_bc toggle on 64B fast path (never kicks multiline /* out of fast loop!)
//  - Minimal kmovq (merges masks in k-domain before single GPR test)
//  - Zero CLMUL spills
//  - Handles /* */, //, quotes, and line-start # directives cleanly
// =========================================================================
static __attribute__((noinline)) KerRes kA1_warp_branchless_64B(const uint8_t* src, uint64_t len)
{
    const __m512i vslash = _mm512_set1_epi8('/');
    const __m512i vstar  = _mm512_set1_epi8('*');
    const __m512i vhash  = _mm512_set1_epi8('#');
    const __m512i vdq    = _mm512_set1_epi8('"');
    const __m512i vsq    = _mm512_set1_epi8('\'');
    const __m512i vnl    = _mm512_set1_epi8('\n');

    uint64_t pos = 0u;
    uint64_t hash_lines = 0u;
    uint64_t blocks = 0u;
    uint64_t in_bc = 0u; // 0 or 1, kept branchless on fast path!

    while (pos < len)
    {
        blocks += 1u;
        const __m512i cur = _mm512_loadu_si512(src + pos);
        const __m512i nxt = _mm512_loadu_si512(src + pos + 1u);

        const __mmask64 k_sl = _mm512_cmpeq_epi8_mask(cur, vslash);
        const __mmask64 k_st = _mm512_cmpeq_epi8_mask(cur, vstar);
        const __mmask64 k_op = _mm512_mask_cmpeq_epi8_mask(k_sl, nxt, vstar);
        const __mmask64 k_cl = _mm512_mask_cmpeq_epi8_mask(k_st, nxt, vslash);
        const __mmask64 k_lc = _mm512_mask_cmpeq_epi8_mask(k_sl, nxt, vslash);
        const __mmask64 k_hs = _mm512_cmpeq_epi8_mask(cur, vhash);
        const __mmask64 k_qt = _kor_mask64(_mm512_cmpeq_epi8_mask(cur, vdq), _mm512_cmpeq_epi8_mask(cur, vsq));

        // Combine in k-domain!
        const __mmask64 k_stops = _kor_mask64(_kor_mask64(k_lc, k_hs), k_qt);
        const uint64_t opens  = (uint64_t)k_op;
        const uint64_t closes = (uint64_t)k_cl;
        const uint64_t stops  = (uint64_t)k_stops;

        // Branchless active mask: when in_bc==1, ignore opens & stops completely unless closes != 0!
        const uint64_t active_stops = stops & (in_bc - 1u);
        const uint64_t pairs = opens | closes;
        const uint64_t overlaps = pairs & ((pairs >> 1) | (UINT64_C(1) << 63));
        // If in_bc==1 and closes==0, BOTH active_stops==0 and we don't care about opens/overlaps!
        const uint64_t need_slow = in_bc ? closes : (overlaps | active_stops);

        if (WF_LIKELY(need_slow == 0u))
        {
            // Branchless in_bc update:
            // If in_bc==1 (here closes==0), stays 1.
            // If in_bc==0 (here overlaps==0 & stops==0): enters in_bc iff opens > closes!
            in_bc = in_bc | (uint64_t)(opens > closes);
            pos += 64u;
            continue;
        }

        // Fast in-block event resolver for blocks with stops or close-while-in_bc
        const uint64_t events = opens | stops;
        uint64_t rem = UINT64_MAX;
        if (pos + 64u > len)
        {
            rem = (UINT64_C(1) << (len - pos)) - 1u;
        }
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
                if (b >= 62u)
                {
                    pos = hp + 2u;
                    jumped = true;
                    break;
                }
                rem &= UINT64_MAX << (b + 2u);
                continue;
            }
            const uint8_t ch = src[hp];
            if (ch == '/')
            {
                // // comment: find \n in current 64B chunk first
                const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(cur, vnl);
                const uint64_t nla = (b + 2u < 64u) ? (nl & (UINT64_MAX << (b + 2u))) : 0u;
                if (nla != 0u)
                {
                    const uint32_t nb = (uint32_t)__builtin_ctzll(nla);
                    if (nb == 63u) { pos += 64u; jumped = true; break; }
                    rem &= UINT64_MAX << (nb + 1u);
                    continue;
                }
                // Cross-64B // warp
                uint64_t p2 = hp + 2u;
                while (p2 < len)
                {
                    const uint64_t m = (uint64_t)_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src + p2), vnl);
                    if (m != 0u) { p2 += (uint64_t)__builtin_ctzll(m) + 1u; break; }
                    p2 += 64u;
                }
                pos = p2 < len ? p2 : len;
                jumped = true;
                break;
            }
            if (ch == '"' || ch == '\'')
            {
                uint64_t p2 = hp + 1u;
                while (p2 < len)
                {
                    uint8_t d = src[p2++];
                    if (d == '\\' && p2 < len) { p2 += 1u; continue; }
                    if (d == ch || d == '\n') break;
                }
                if (p2 < pos + 64u)
                {
                    rem &= UINT64_MAX << (p2 - pos);
                    continue;
                }
                pos = p2;
                jumped = true;
                break;
            }
            // '#' directive candidate: verify only ws since previous '\n'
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
    return (KerRes){ hash_lines, blocks, in_bc };
}

// =========================================================================
// Kernel A2: Part 3(a) — 128B Dual-Load Candidates-First Comment + #if Warp (#5264 style)
// Scans 128B/iter checking ONLY /*, */, # (ignoring quotes/newlines unless # found!)
// =========================================================================
static __attribute__((noinline)) KerRes kA2_warp_candidates_128B(const uint8_t* src, uint64_t len)
{
    const __m512i vslash = _mm512_set1_epi8('/');
    const __m512i vstar  = _mm512_set1_epi8('*');
    const __m512i vhash  = _mm512_set1_epi8('#');
    uint64_t pos = 0u;
    uint64_t hash_lines = 0u;
    uint64_t in_bc = 0u;
    uint64_t blocks = 0u;

    while (pos < len)
    {
        blocks += 1u;
        const uint8_t* const b = src + pos;
        const __m512i c0 = _mm512_loadu_si512(b);
        const __m512i c1 = _mm512_loadu_si512(b + 64u);
        const __m512i n0 = _mm512_loadu_si512(b + 1u);
        const __m512i n1 = _mm512_loadu_si512(b + 65u);

        if (in_bc)
        {
            const __mmask64 s0 = _mm512_cmpeq_epi8_mask(c0, vstar);
            const __mmask64 s1 = _mm512_cmpeq_epi8_mask(c1, vstar);
            const uint64_t cl0 = (uint64_t)_mm512_mask_cmpeq_epi8_mask(s0, n0, vslash);
            const uint64_t cl1 = (uint64_t)_mm512_mask_cmpeq_epi8_mask(s1, n1, vslash);
            if (WF_LIKELY((cl0 | cl1) == 0u))
            {
                pos += 128u;
                continue;
            }
            const uint32_t off = cl0 != 0u ? (uint32_t)__builtin_ctzll(cl0) : 64u + (uint32_t)__builtin_ctzll(cl1);
            pos += off + 2u;
            in_bc = 0u;
            continue;
        }

        // Fast 128B scan for '#' ONLY when no '/*' or '//' opens? Actually check '#', '/*', '//'
        const __mmask64 h0 = _mm512_cmpeq_epi8_mask(c0, vhash);
        const __mmask64 h1 = _mm512_cmpeq_epi8_mask(c1, vhash);
        const __mmask64 sl0 = _mm512_cmpeq_epi8_mask(c0, vslash);
        const __mmask64 sl1 = _mm512_cmpeq_epi8_mask(c1, vslash);
        const __mmask64 op0 = _mm512_mask_cmpeq_epi8_mask(sl0, n0, vstar);
        const __mmask64 op1 = _mm512_mask_cmpeq_epi8_mask(sl1, n1, vstar);
        const __mmask64 any_k = _kor_mask64(_kor_mask64(h0, h1), _kor_mask64(op0, op1));
        if (WF_LIKELY(_kortestz_mask64_u8(any_k, any_k)))
        {
            pos += 128u;
            continue;
        }
        // Check first event in [0..128)
        const uint64_t e0 = (uint64_t)_kor_mask64(h0, op0);
        const uint64_t e1 = (uint64_t)_kor_mask64(h1, op1);
        const uint32_t off = e0 != 0u ? (uint32_t)__builtin_ctzll(e0) : 64u + (uint32_t)__builtin_ctzll(e1);
        const uint64_t hp = pos + off;
        if (hp >= len) break;
        if (src[hp] == '/')
        {
            in_bc = 1u;
            pos = hp + 2u;
            continue;
        }
        // '#' found: verify line-start (and not inside // or quote on same line!)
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
        pos = hp + 1u;
    }
    return (KerRes){ hash_lines, blocks, in_bc };
}

// =========================================================================
// Helper: skip directive line (handles \n and \\\n splices)
// =========================================================================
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
            if (p >= 2u && (src[p - 2u] == '\\' || (p >= 3u && src[p - 2u] == '\r' && src[p - 3u] == '\\')))
            {
                continue;
            }
            return p < len ? p : len;
        }
        p += 64u;
    }
    return len;
}

static inline uint64_t skip_line_cmt(const uint8_t* src, uint64_t pos, uint64_t len)
{
    const __m512i vnl = _mm512_set1_epi8('\n');
    const __m512i vsl = _mm512_set1_epi8('/');
    while (pos < len)
    {
        const __m512i v = _mm512_loadu_si512(src + pos);
        const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
        if (nl != 0u)
        {
            const uint64_t sl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vsl);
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

// =========================================================================
// Kernel B1: Faithful standalone clone of current wf_lex_tile_core 64B loop
// (stock VPERMT2B op-merge + hi_mask + wf_bc_warp + VPCOMPRESSB + 256B stores)
// =========================================================================
static __attribute__((noinline)) KerRes kB1_stock_core_64B(const uint8_t* src, uint64_t len)
{
    const __m512i vlo = _mm512_load_si512(lut_lo);
    const __m512i vhi = _mm512_load_si512(lut_hi);
    const __m512i v_iota = _mm512_load_si512(iota64);
    const __m512i v_sh1  = _mm512_load_si512(shift1_64);
    const __m512i v_mlo  = _mm512_load_si512(op_merge_lo);
    const __m512i v_mhi  = _mm512_load_si512(op_merge_hi);
    const __m512i v2     = _mm512_set1_epi8(2);
    const __m512i v_80   = _mm512_set1_epi8((char)0x80);
    const __m512i v_40   = _mm512_set1_epi8(0x40);
    const __m512i f_lo   = _mm512_load_si512(op_first);
    const __m512i f_hi   = _mm512_load_si512(op_first + 64u);
    const __m512i s_lo   = _mm512_load_si512(op_second);
    const __m512i s_hi   = _mm512_load_si512(op_second + 64u);
    const __m512i v_eq   = _mm512_set1_epi8('=');
    const __m512i v_gt   = _mm512_set1_epi8('>');
    const __m512i v_lt   = _mm512_set1_epi8('<');

    uint64_t pos = 0u;
    uint64_t total_toks = 0u;
    uint64_t kind_sum = 0u;
    uint32_t count = 0u;
    uint32_t prev_len = 0u;

    while (pos < len)
    {
        if (WF_UNLIKELY(count >= 49152u))
        {
            total_toks += count;
            for (uint32_t i = 0u; i < count; i += 64u) kind_sum += g_out_kind[i];
            count = 0u;
            prev_len = 0u;
        }
        _mm_prefetch((const char*)(src + pos + 1024u), _MM_HINT_T0);
        __m512i v = _mm512_loadu_si512(src + pos);
        __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(vlo, v, vhi), _mm512_and_si512(v, v_80));

        uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);
        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
        uint64_t hi_mask = (uint64_t)_mm512_movepi8_mask(cls);

        const int64_t prev_w = -(int64_t)(prev_len != 0u);
        const uint32_t ext = (uint32_t)__builtin_ctzll(~(word & (uint64_t)prev_w));
        if (count + (uint32_t)prev_w < TILE_CAP) g_out_len[count + (uint32_t)prev_w] = (uint8_t)(prev_len + ext);
        uint64_t skip_m = ~UINT64_C(0) << ext;

        uint64_t emit_mask = skip_m;
        uint64_t emit_op_mask = ~UINT64_C(0);
        uint32_t post_special = 0u;
        uint64_t sp_next_pos = 0u;
        uint32_t sp_lit_off = 0u;
        uint32_t sp_lit_aux = 0u;
        uint64_t bc_pos = 0u;

        if (WF_UNLIKELY(hi_mask != 0u))
        {
            uint64_t rem = hi_mask;
            uint64_t masked = 0u;
            const uint64_t slash = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/'));
            const uint64_t star  = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*'));
            const uint64_t opens = slash & (star >> 1);
            const uint64_t closes = slash & (star << 1);
            const uint64_t lines = slash & (slash >> 1);
            for (;;)
            {
                const uint64_t first = _blsi_u64(rem);
                const uint64_t min_close = (first & opens) << 3;
                const uint64_t last = _blsi_u64(closes & (0u - min_close));
                if (last != 0u)
                {
                    const uint64_t cm = (last - first) | last;
                    masked |= cm;
                    rem &= ~cm;
                    if (rem == 0u) break;
                    continue;
                }
                if ((lines & first) != 0u)
                {
                    const uint64_t nl = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\n'));
                    const uint64_t nla = nl & (0u - (first << 2));
                    if (nla == 0u) break;
                    const uint32_t nb = (uint32_t)__builtin_ctzll(nla);
                    if (src[pos + nb - 1u] == '\\') break;
                    const uint64_t cm = _blsi_u64(nla) - first;
                    masked |= cm;
                    rem &= ~cm;
                    if (rem == 0u) break;
                    continue;
                }
                break;
            }
            if (masked != 0u)
            {
                const __mmask64 keep_k = (__mmask64)~masked;
                ws |= masked;
                word &= ~masked;
                cls = _mm512_maskz_mov_epi8(keep_k, cls);
                v   = _mm512_maskz_mov_epi8(keep_k, v);
                hi_mask = rem;
            }
            if (hi_mask != 0u)
            {
                prev_len = 0u;
                const uint32_t sp = (uint32_t)__builtin_ctzll(hi_mask);
                const uint64_t cmask = ((UINT64_C(1) << sp) - 1u) & skip_m;
                const uint8_t sc = src[pos + sp];
                const bool pre_empty = (((~ws) & cmask) == 0u);
                if (sc == '/' && src[pos + sp + 1u] == '*')
                {
                    bc_pos = pos + (sp < 62u ? 63u : sp + 2u);
                    if (pre_empty) goto b1_bc_warp;
                    sp_next_pos = bc_pos;
                    post_special = 2u;
                }
                else if (sc == '#' && pre_empty)
                {
                    pos = skip_dir_line(src, pos + sp, len);
                    continue;
                }
                else
                {
                    if (sc == '"' && sp < 63u)
                    {
                        const uint64_t rem_hi = hi_mask & (~UINT64_C(0) << (sp + 1u));
                        if (rem_hi != 0u)
                        {
                            const uint32_t qe = (uint32_t)__builtin_ctzll(rem_hi);
                            if (src[pos + qe] == '"' && pos + qe < len)
                            {
                                sp_lit_off = (uint32_t)(pos + sp);
                                sp_lit_aux = qe - sp + 1u;
                                sp_next_pos = pos + qe + 1u;
                                post_special = 4u;
                            }
                        }
                    }
                    else if (sc == '\'' && sp + 2u < 64u && pos + sp + 2u < len &&
                             src[pos + sp + 1u] != '\\' && src[pos + sp + 2u] == '\'')
                    {
                        sp_lit_off = (uint32_t)(pos + sp);
                        sp_lit_aux = (uint32_t)src[pos + sp + 1u];
                        sp_next_pos = pos + sp + 3u;
                        post_special = 5u;
                    }
                    if (post_special == 0u)
                    {
                        sp_next_pos = pos + sp;
                        post_special = 1u;
                    }
                }
                if (pre_empty) { pos = sp_next_pos; goto b1_post; }
                emit_mask = cmask;
                emit_op_mask = cmask & (cmask >> 1);
            }
        }

        {
            const uint64_t active = (~ws) & emit_mask;
            const uint64_t cword = word & emit_mask;
            const uint64_t punct = active & ~cword;
            uint64_t starts = (cword & ~(cword << 1)) | punct;
            uint64_t ends   = (cword & ~(cword >> 1)) | punct;

            const __m512i v_next = _mm512_loadu_si512(src + pos + 1u);
            const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
            const __m512i idx    = _mm512_min_epu8(v_next, _mm512_set1_epi8(127));
            const __m512i second = _mm512_permutex2var_epi8(s_lo, idx, s_hi);
            const uint64_t m_all_raw = (uint64_t)_mm512_mask_test_epi8_mask((__mmask64)emit_op_mask, first, second);
            uint64_t m_all = m_all_raw;
            const __m512i cls_clean = _mm512_andnot_si512(v_40, cls);
            const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls, v_next), v_mhi);

            if (WF_LIKELY((m_all & (m_all << 1)) == 0u))
            {
                cls = _mm512_mask_mov_epi8(cls_clean, (__mmask64)m_all, merged);
                starts &= ~(m_all << 1);
                ends   &= ~m_all;
            }
            else
            {
                const uint64_t m_eq = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, v_eq);
                const uint64_t m_dup = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, v);
                const uint64_t m_sh_eq = m_dup & (m_eq >> 1) & (uint64_t)_kor_mask64(
                    _mm512_cmpeq_epi8_mask(v, v_lt), _mm512_cmpeq_epi8_mask(v, v_gt));
                m_all &= ~(m_sh_eq | (m_sh_eq << 1));
                if ((m_all & (m_all << 1)) != 0u)
                {
                    uint64_t keep = 0, rem_m = m_all;
                    while (rem_m) { uint32_t bit = (uint32_t)__builtin_ctzll(rem_m); keep |= UINT64_C(1) << bit; rem_m &= ~(UINT64_C(3) << bit); }
                    m_all = keep;
                }
                cls = _mm512_mask_mov_epi8(cls_clean, (__mmask64)m_all, merged);
                starts &= ~(m_all << 1);
                ends   &= ~m_all;
                if (m_sh_eq != 0u)
                {
                    const __mmask64 m_shl_eq = (__mmask64)(m_sh_eq & (uint64_t)_mm512_cmpeq_epi8_mask(v, v_lt));
                    cls = _mm512_mask_mov_epi8(cls, m_shl_eq, _mm512_set1_epi8(T_SHL_ASSIGN));
                    cls = _mm512_mask_mov_epi8(cls, (__mmask64)m_sh_eq & ~m_shl_eq, _mm512_set1_epi8(T_SHR_ASSIGN));
                    starts &= ~((m_sh_eq << 1) | (m_sh_eq << 2));
                    ends   &= ~(m_sh_eq | (m_sh_eq << 1));
                }
            }

            const uint32_t ntok = (uint32_t)__builtin_popcountll(starts);
            const __m512i sp_v = _mm512_maskz_compress_epi8((__mmask64)starts, v_iota);
            const __m512i ep_v = _mm512_maskz_compress_epi8((__mmask64)ends, v_sh1);
            const __m512i pk   = _mm512_permutexvar_epi8(sp_v, cls);
            const __m512i pl   = _mm512_sub_epi8(ep_v, sp_v);
            const __m512i vbase = _mm512_set1_epi32((int)pos);
            _mm512_storeu_si512(g_out_kind + count, pk);
            _mm512_storeu_si512(g_out_len + count, pl);
            _mm512_storeu_si512(g_out_data + count, _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_castsi512_si128(sp_v))));
            _mm512_storeu_si512(g_out_data + count + 16u, _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 1))));
            if (WF_UNLIKELY(ntok > 32u))
            {
                _mm512_storeu_si512(g_out_data + count + 32u, _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 2))));
                if (ntok > 48u)
                    _mm512_storeu_si512(g_out_data + count + 48u, _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 3))));
            }
            count += ntok;
            if (WF_LIKELY(post_special == 0u))
            {
                if (WF_UNLIKELY((int64_t)m_all_raw < 0))
                {
                    count -= 1u;
                    pos = g_out_data[count];
                    prev_len = 0u;
                    continue;
                }
                prev_len = (uint32_t)__builtin_clzll(~word);
                pos += 64u;
                continue;
            }
        }
        pos = sp_next_pos;
    b1_post:;
        if (post_special == 2u)
        {
            bc_pos = pos;
        b1_bc_warp:;
            const __m512i vslash = _mm512_set1_epi8('/');
            const __m512i vstar  = _mm512_set1_epi8('*');
            pos = len;
            while (bc_pos < len)
            {
                const uint8_t* const b = src + bc_pos;
                const __mmask64 s0 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b), vstar);
                const __mmask64 s1 = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(b + 64u), vstar);
                const uint64_t lo = _mm512_mask_cmpeq_epi8_mask(s0, _mm512_loadu_si512(b + 1u), vslash);
                const uint64_t hi = _mm512_mask_cmpeq_epi8_mask(s1, _mm512_loadu_si512(b + 65u), vslash);
                if ((lo | hi) == 0u) { bc_pos += 128u; continue; }
                const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);
                pos = bc_pos + off + 2u;
                if (src[pos] != '\n') break;
                pos += 1u;
                if (src[pos] == '/' && src[pos + 1u] == '*') { bc_pos = pos + 2u; pos = len; continue; }
                if (src[pos] == '/' && src[pos + 1u] == '/') pos = skip_line_cmt(src, pos + 2u, len);
                if (src[pos] == '#') pos = skip_dir_line(src, pos, len);
                break;
            }
            continue;
        }
        else if (post_special == 1u)
        {
            if (pos < len)
            {
                const uint8_t c0 = src[pos];
                if (c0 == '#') pos = skip_dir_line(src, pos, len);
                else if (c0 == '"' || c0 == '\'')
                {
                    const uint64_t end = skip_string_lit(src, pos, len);
                    g_out_kind[count] = (c0 == '"') ? T_STR : T_CHAR;
                    g_out_len[count]  = (uint8_t)((end - pos) < 255u ? (end - pos) : 255u);
                    g_out_data[count] = (uint32_t)pos;
                    count += 1u;
                    pos = end;
                }
                else if (c0 == '/' && src[pos + 1u] == '/') pos = skip_line_cmt(src, pos + 2u, len);
                else if (c0 == '/')
                {
                    const bool is_eq = src[pos + 1u] == '=';
                    g_out_kind[count] = is_eq ? T_DIV_ASSIGN : T_SLASH;
                    g_out_len[count] = is_eq ? 2u : 1u;
                    g_out_data[count] = (uint32_t)pos;
                    count += 1u;
                    pos += is_eq ? 2u : 1u;
                }
                else if (c0 == '\\' && (src[pos + 1u] == '\n' || (src[pos + 1u] == '\r' && src[pos + 2u] == '\n')))
                {
                    pos += (src[pos + 1u] == '\r') ? 3u : 2u;
                }
                else { pos += 1u; }
            }
        }
        else if (post_special == 4u)
        {
            g_out_kind[count] = T_STR;
            g_out_len[count] = (uint8_t)sp_lit_aux;
            g_out_data[count] = sp_lit_off;
            count += 1u;
        }
        else
        {
            g_out_kind[count] = T_CHAR;
            g_out_len[count] = 3u;
            g_out_data[count] = sp_lit_aux;
            count += 1u;
        }
    }
    total_toks += count;
    for (uint32_t i = 0u; i < count; i += 64u) kind_sum += g_out_kind[i];
    return (KerRes){ total_toks, kind_sum, 0u };
}

// =========================================================================
// Kernel B2: Part 3(b) — Pure 64B Branchless Structural Token-Start + Class Bitmask Extraction
// NO VPCOMPRESSB, NO 256B tile writes — measures the exact Zen 5 AVX-512 bitmask extraction floor!
// Keeps in_bc branchless; handles /* */, //, #, strings/chars, and full 2-char op merge!
// =========================================================================
static __attribute__((noinline)) KerRes kB2_branchless_tokmask_only(const uint8_t* src, uint64_t len)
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
    uint64_t total_toks = 0u;
    uint64_t prev_word_bit = 0u;
    uint64_t in_bc = 0u;
    __m512i  acc_cls = _mm512_setzero_si512();

    while (pos < len)
    {
        __m512i v = _mm512_loadu_si512(src + pos);
        if (in_bc)
        {
            // Branchless-friendly 128B block comment warp when already inside /* ... */
            const __m512i v1 = _mm512_loadu_si512(src + pos + 64u);
            const __mmask64 s0 = _mm512_cmpeq_epi8_mask(v, vst);
            const __mmask64 s1 = _mm512_cmpeq_epi8_mask(v1, vst);
            const uint64_t lo = (uint64_t)_mm512_mask_cmpeq_epi8_mask(s0, _mm512_loadu_si512(src + pos + 1u), vsl);
            const uint64_t hi = (uint64_t)_mm512_mask_cmpeq_epi8_mask(s1, _mm512_loadu_si512(src + pos + 65u), vsl);
            if (WF_LIKELY((lo | hi) == 0u)) { pos += 128u; continue; }
            const uint32_t off = lo != 0u ? (uint32_t)__builtin_ctzll(lo) : 64u + (uint32_t)__builtin_ctzll(hi);
            pos += off + 2u;
            in_bc = 0u;
            prev_word_bit = 0u;
            continue;
        }

        __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(vlo, v, vhi), _mm512_and_si512(v, v_80));
        uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);
        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
        uint64_t hi_mask = (uint64_t)_mm512_movepi8_mask(cls);

        uint64_t emit_mask = ~UINT64_C(0);
        uint64_t emit_op_mask = ~UINT64_C(0);
        uint64_t next_pos = pos + 64u;
        uint64_t extra_toks = 0u;
        bool jumped = false;

        if (WF_UNLIKELY(hi_mask != 0u))
        {
            uint64_t rem = hi_mask;
            uint64_t masked = 0u;
            const uint64_t slash = (uint64_t)_mm512_cmpeq_epi8_mask(v, vsl);
            const uint64_t star  = (uint64_t)_mm512_cmpeq_epi8_mask(v, vst);
            const uint64_t opens = slash & (star >> 1);
            const uint64_t closes = slash & (star << 1);
            const uint64_t lines = slash & (slash >> 1);
            for (;;)
            {
                const uint64_t first = _blsi_u64(rem);
                const uint64_t min_close = (first & opens) << 3;
                const uint64_t last = _blsi_u64(closes & (0u - min_close));
                if (last != 0u)
                {
                    const uint64_t cm = (last - first) | last;
                    masked |= cm; rem &= ~cm;
                    if (rem == 0u) break;
                    continue;
                }
                if ((lines & first) != 0u)
                {
                    const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
                    const uint64_t nla = nl & (0u - (first << 2));
                    if (nla == 0u) break;
                    const uint32_t nb = (uint32_t)__builtin_ctzll(nla);
                    if (src[pos + nb - 1u] == '\\') break;
                    const uint64_t cm = _blsi_u64(nla) - first;
                    masked |= cm; rem &= ~cm;
                    if (rem == 0u) break;
                    continue;
                }
                // #5242 Part B: in-block plain "..." absorption!
                const uint32_t sp_i = (uint32_t)__builtin_ctzll(first);
                if (src[pos + sp_i] == '"')
                {
                    const uint64_t rem2 = rem & ~first;
                    if (rem2 != 0u)
                    {
                        const uint32_t qe = (uint32_t)__builtin_ctzll(rem2);
                        if (src[pos + qe] == '"' && pos + qe < len)
                        {
                            const uint64_t cm = ((UINT64_C(1) << qe) - first) | (UINT64_C(1) << qe);
                            masked |= cm; rem &= ~cm;
                            extra_toks += 1u;
                            if (rem == 0u) break;
                            continue;
                        }
                    }
                }
                else if (src[pos + sp_i] == '\'' && sp_i + 2u < 64u && pos + sp_i + 2u < len &&
                         src[pos + sp_i + 1u] != '\\' && src[pos + sp_i + 2u] == '\'')
                {
                    const uint64_t cm = UINT64_C(7) << sp_i;
                    masked |= cm; rem &= ~cm;
                    extra_toks += 1u;
                    if (rem == 0u) break;
                    continue;
                }
                break;
            }
            if (masked != 0u)
            {
                const __mmask64 keep_k = (__mmask64)~masked;
                ws |= masked;
                word &= ~masked;
                cls = _mm512_maskz_mov_epi8(keep_k, cls);
                v   = _mm512_maskz_mov_epi8(keep_k, v);
                hi_mask = rem;
            }
            if (hi_mask != 0u)
            {
                const uint32_t sp = (uint32_t)__builtin_ctzll(hi_mask);
                emit_mask = (UINT64_C(1) << sp) - 1u;
                emit_op_mask = emit_mask & (emit_mask >> 1);
                const uint8_t sc = src[pos + sp];
                jumped = true;
                if (sc == '/' && src[pos + sp + 1u] == '*') { in_bc = 1u; next_pos = pos + (sp < 62u ? 63u : sp + 2u); }
                else if (sc == '/' && src[pos + sp + 1u] == '/') { next_pos = skip_line_cmt(src, pos + sp + 2u, len); }
                else if (sc == '#') { next_pos = skip_dir_line(src, pos + sp, len); }
                else if (sc == '"' || sc == '\'') { next_pos = skip_string_lit(src, pos + sp, len); extra_toks += 1u; }
                else if (sc == '/') { const bool ie = src[pos + sp + 1u] == '='; next_pos = pos + sp + (ie ? 2u : 1u); extra_toks += 1u; }
                else if (sc == '\\' && (src[pos + sp + 1u] == '\n' || (src[pos + sp + 1u] == '\r' && src[pos + sp + 2u] == '\n'))) { next_pos = pos + sp + (src[pos + sp + 1u] == '\r' ? 3u : 2u); }
                else { next_pos = pos + sp + 1u; }
            }
        }

        const uint64_t active = (~ws) & emit_mask;
        const uint64_t cword  = word & emit_mask;
        const uint64_t punct  = active & ~cword;
        uint64_t starts = (cword & ~((cword << 1) | prev_word_bit)) | punct;

        const __m512i v_next = _mm512_loadu_si512(src + pos + 1u);
        const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
        const __m512i idx    = _mm512_min_epu8(v_next, v127);
        const __m512i second = _mm512_permutex2var_epi8(s_lo, idx, s_hi);
        const uint64_t m_all_raw = (uint64_t)_mm512_mask_test_epi8_mask((__mmask64)emit_op_mask, first, second);
        uint64_t m_all = m_all_raw;
        const __m512i cls_clean = _mm512_andnot_si512(v_40, cls);
        const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls, v_next), v_mhi);
        if (WF_LIKELY((m_all & (m_all << 1)) == 0u))
        {
            cls = _mm512_mask_mov_epi8(cls_clean, (__mmask64)m_all, merged);
            starts &= ~(m_all << 1);
        }
        else
        {
            const uint64_t m_eq = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, _mm512_set1_epi8('='));
            const uint64_t m_dup = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, v);
            const uint64_t m_sh_eq = m_dup & (m_eq >> 1) & (uint64_t)_kor_mask64(
                _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('<')), _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('>')));
            m_all &= ~(m_sh_eq | (m_sh_eq << 1));
            if ((m_all & (m_all << 1)) != 0u)
            {
                uint64_t keep = 0u, rm = m_all;
                while (rm) { uint32_t bit = (uint32_t)__builtin_ctzll(rm); keep |= UINT64_C(1) << bit; rm &= ~(UINT64_C(3) << bit); }
                m_all = keep;
            }
            cls = _mm512_mask_mov_epi8(cls_clean, (__mmask64)m_all, merged);
            starts &= ~(m_all << 1);
            if (m_sh_eq != 0u)
            {
                const __mmask64 m_shl_eq = (__mmask64)(m_sh_eq & (uint64_t)_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('<')));
                cls = _mm512_mask_mov_epi8(cls, m_shl_eq, _mm512_set1_epi8(T_SHL_ASSIGN));
                cls = _mm512_mask_mov_epi8(cls, (__mmask64)m_sh_eq & ~m_shl_eq, _mm512_set1_epi8(T_SHR_ASSIGN));
                starts &= ~((m_sh_eq << 1) | (m_sh_eq << 2));
            }
        }
        if (WF_UNLIKELY(!jumped && (int64_t)m_all_raw < 0))
        {
            starts &= ~(UINT64_C(1) << 63);
            next_pos = pos + 63u;
            prev_word_bit = 0u;
        }
        else
        {
            prev_word_bit = jumped ? 0u : (word >> 63);
        }
        acc_cls = _mm512_xor_si512(acc_cls, _mm512_maskz_mov_epi8((__mmask64)starts, cls));
        total_toks += (uint64_t)__builtin_popcountll(starts) + extra_toks;
        pos = next_pos;
    }
    uint64_t tmp[8] __attribute__((aligned(64)));
    _mm512_store_si512(tmp, acc_cls);
    return (KerRes){ total_toks, tmp[0] ^ tmp[1] ^ tmp[2] ^ tmp[3] ^ tmp[4] ^ tmp[5] ^ tmp[6] ^ tmp[7], 0u };
}

// =========================================================================
// Kernel B3: Part 3(b) — Full Branchless-Comment + In-Block String + #5221 Compact Side-Stream Emit
// (Stores 1-byte sp_v + 1-byte pk + 1-byte pl -> ZERO 4x cvtepu8/add32 256B out_data widening!)
// Keeps stock first/second VPERMT2B op-merge.
// =========================================================================
static __attribute__((noinline)) KerRes kB3_branchless_compact_emit(const uint8_t* src, uint64_t len, bool use_fp03_opmerge)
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
    const __m512i v_20   = _mm512_set1_epi8(0x20);
    const __m512i v127   = _mm512_set1_epi8(127);
    const __m512i vsl    = _mm512_set1_epi8('/');
    const __m512i vst    = _mm512_set1_epi8('*');
    const __m512i vnl    = _mm512_set1_epi8('\n');
    const __m512i v_eq   = _mm512_set1_epi8('=');
    const __m512i v_gt   = _mm512_set1_epi8('>');
    const __m512i v_mn   = _mm512_set1_epi8('-');

    uint64_t pos = 0u;
    uint64_t total_toks = 0u;
    uint64_t kind_sum = 0u;
    uint32_t count = 0u;
    uint32_t blk_idx = 0u;
    uint32_t prev_len = 0u;
    uint64_t in_bc = 0u;

    while (pos < len)
    {
        if (WF_UNLIKELY(count >= 49152u))
        {
            total_toks += count;
            for (uint32_t i = 0u; i < count; i += 64u) kind_sum += g_out_kind[i];
            count = 0u;
            blk_idx = 0u;
            prev_len = 0u;
        }
        if (in_bc)
        {
            const __m512i v0 = _mm512_loadu_si512(src + pos);
            const __m512i v1 = _mm512_loadu_si512(src + pos + 64u);
            const __mmask64 s0 = _mm512_cmpeq_epi8_mask(v0, vst);
            const __mmask64 s1 = _mm512_cmpeq_epi8_mask(v1, vst);
            const uint64_t lo = (uint64_t)_mm512_mask_cmpeq_epi8_mask(s0, _mm512_loadu_si512(src + pos + 1u), vsl);
            const uint64_t hi = (uint64_t)_mm512_mask_cmpeq_epi8_mask(s1, _mm512_loadu_si512(src + pos + 65u), vsl);
            if (WF_LIKELY((lo | hi) == 0u)) { pos += 128u; continue; }
            const uint32_t off = lo != 0u ? (uint32_t)__builtin_ctzll(lo) : 64u + (uint32_t)__builtin_ctzll(hi);
            pos += off + 2u;
            in_bc = 0u;
            prev_len = 0u;
            continue;
        }

        __m512i v = _mm512_loadu_si512(src + pos);
        __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(vlo, v, vhi), _mm512_and_si512(v, v_80));
        uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);
        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
        uint64_t hi_mask = (uint64_t)_mm512_movepi8_mask(cls);

        const int64_t prev_w = -(int64_t)(prev_len != 0u);
        const uint32_t ext = (uint32_t)__builtin_ctzll(~(word & (uint64_t)prev_w));
        if (count + (uint32_t)prev_w < TILE_CAP) g_out_len[count + (uint32_t)prev_w] = (uint8_t)(prev_len + ext);
        uint64_t skip_m = ~UINT64_C(0) << ext;

        uint64_t emit_mask = skip_m;
        uint64_t emit_op_mask = ~UINT64_C(0);
        uint64_t next_pos = pos + 64u;
        bool jumped = false;
        uint8_t post_kind = 0u;
        uint8_t post_len = 0u;
        uint32_t post_off = 0u;
        uint64_t str_open = 0u, str_close = 0u;

        if (WF_UNLIKELY(hi_mask != 0u))
        {
            uint64_t rem = hi_mask;
            uint64_t masked = 0u;
            const uint64_t slash = (uint64_t)_mm512_cmpeq_epi8_mask(v, vsl);
            const uint64_t star  = (uint64_t)_mm512_cmpeq_epi8_mask(v, vst);
            const uint64_t opens = slash & (star >> 1);
            const uint64_t closes = slash & (star << 1);
            const uint64_t lines = slash & (slash >> 1);
            for (;;)
            {
                const uint64_t first = _blsi_u64(rem);
                const uint64_t min_close = (first & opens) << 3;
                const uint64_t last = _blsi_u64(closes & (0u - min_close));
                if (last != 0u)
                {
                    const uint64_t cm = (last - first) | last;
                    masked |= cm; rem &= ~cm;
                    if (rem == 0u) break;
                    continue;
                }
                if ((lines & first) != 0u)
                {
                    const uint64_t nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);
                    const uint64_t nla = nl & (0u - (first << 2));
                    if (nla == 0u) break;
                    const uint32_t nb = (uint32_t)__builtin_ctzll(nla);
                    if (src[pos + nb - 1u] == '\\') break;
                    const uint64_t cm = _blsi_u64(nla) - first;
                    masked |= cm; rem &= ~cm;
                    if (rem == 0u) break;
                    continue;
                }
                // #5242 Part B: in-block plain "..." & 'c' absorption without exiting chunk!
                const uint32_t sp_i = (uint32_t)__builtin_ctzll(first);
                if (src[pos + sp_i] == '"' && ((first >> 1) & word) == 0u)
                {
                    const uint64_t rem2 = rem & ~first;
                    if (rem2 != 0u)
                    {
                        const uint32_t qe = (uint32_t)__builtin_ctzll(rem2);
                        if (src[pos + qe] == '"' && pos + qe < len)
                        {
                            const uint64_t close_b = UINT64_C(1) << qe;
                            const uint64_t cm = (close_b - first) | close_b;
                            masked |= cm; rem &= ~cm;
                            str_open |= first; str_close |= close_b;
                            if (rem == 0u) break;
                            continue;
                        }
                    }
                }
                else if (src[pos + sp_i] == '\'' && ((first >> 1) & word) == 0u &&
                         sp_i + 2u < 64u && pos + sp_i + 2u < len &&
                         src[pos + sp_i + 1u] != '\\' && src[pos + sp_i + 2u] == '\'')
                {
                    const uint64_t close_b = UINT64_C(1) << (sp_i + 2u);
                    const uint64_t cm = UINT64_C(7) << sp_i;
                    masked |= cm; rem &= ~cm;
                    str_open |= first; str_close |= close_b;
                    if (rem == 0u) break;
                    continue;
                }
                break;
            }
            if (masked != 0u)
            {
                const __mmask64 keep_k = (__mmask64)~masked;
                ws |= masked;
                word &= ~masked;
                cls = _mm512_maskz_mov_epi8(keep_k, cls);
                v   = _mm512_maskz_mov_epi8(keep_k, v);
                if (str_open != 0u) cls = _mm512_mask_mov_epi8(cls, (__mmask64)str_open, _mm512_set1_epi8(T_STR));
                hi_mask = rem;
            }
            if (hi_mask != 0u)
            {
                prev_len = 0u;
                const uint32_t sp = (uint32_t)__builtin_ctzll(hi_mask);
                emit_mask = ((UINT64_C(1) << sp) - 1u) & skip_m;
                emit_op_mask = emit_mask & (emit_mask >> 1);
                const uint8_t sc = src[pos + sp];
                jumped = true;
                if (sc == '/' && src[pos + sp + 1u] == '*') { in_bc = 1u; next_pos = pos + (sp < 62u ? 63u : sp + 2u); }
                else if (sc == '/' && src[pos + sp + 1u] == '/') { next_pos = skip_line_cmt(src, pos + sp + 2u, len); }
                else if (sc == '#') { next_pos = skip_dir_line(src, pos + sp, len); }
                else if (sc == '"' || sc == '\'')
                {
                    next_pos = skip_string_lit(src, pos + sp, len);
                    post_kind = (sc == '"') ? T_STR : T_CHAR;
                    post_len = (uint8_t)((next_pos - (pos + sp)) < 255u ? (next_pos - (pos + sp)) : 255u);
                    post_off = (uint32_t)(pos + sp);
                }
                else if (sc == '/')
                {
                    const bool ie = src[pos + sp + 1u] == '=';
                    next_pos = pos + sp + (ie ? 2u : 1u);
                    post_kind = ie ? T_DIV_ASSIGN : T_SLASH;
                    post_len = ie ? 2u : 1u;
                    post_off = (uint32_t)(pos + sp);
                }
                else if (sc == '\\' && (src[pos + sp + 1u] == '\n' || (src[pos + sp + 1u] == '\r' && src[pos + sp + 2u] == '\n')))
                {
                    next_pos = pos + sp + (src[pos + sp + 1u] == '\r' ? 3u : 2u);
                }
                else { next_pos = pos + sp + 1u; }
                if ((((~ws) & emit_mask) | (str_open & emit_mask)) == 0u)
                {
                    if (post_kind != 0u)
                    {
                        g_out_kind[count] = post_kind;
                        g_out_len[count] = post_len;
                        g_out_data[count] = post_off;
                        count += 1u;
                    }
                    pos = next_pos;
                    continue;
                }
            }
        }

        const uint64_t active = (~ws) & emit_mask;
        const uint64_t cword  = word & emit_mask;
        const uint64_t punct  = active & ~cword;
        uint64_t starts = (cword & ~(cword << 1)) | punct | (str_open & emit_mask);
        uint64_t ends   = (cword & ~(cword >> 1)) | punct | (str_close & emit_mask);

        const __m512i v_next = _mm512_loadu_si512(src + pos + 1u);
        const __m512i cls_clean = _mm512_andnot_si512(v_40, cls);
        uint64_t m_all_raw;
        if (use_fp03_opmerge)
        {
            const __mmask64 k_eq  = _mm512_mask_cmpeq_epi8_mask(_mm512_test_epi8_mask(cls_clean, v_20), v_next, v_eq);
            const __mmask64 k_dup = _mm512_mask_cmpeq_epi8_mask(_mm512_test_epi8_mask(cls, v_40), v_next, v);
            const __mmask64 k_arr = _mm512_mask_cmpeq_epi8_mask(_mm512_cmpeq_epi8_mask(v, v_mn), v_next, v_gt);
            m_all_raw = (uint64_t)_kor_mask64(_kor_mask64(k_eq, k_dup), k_arr) & emit_op_mask;
        }
        else
        {
            const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
            const __m512i idx    = _mm512_min_epu8(v_next, v127);
            const __m512i second = _mm512_permutex2var_epi8(s_lo, idx, s_hi);
            m_all_raw = (uint64_t)_mm512_mask_test_epi8_mask((__mmask64)emit_op_mask, first, second);
        }
        uint64_t m_all = m_all_raw;
        const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls, v_next), v_mhi);
        if (WF_LIKELY((m_all & (m_all << 1)) == 0u))
        {
            cls = _mm512_mask_mov_epi8(cls_clean, (__mmask64)m_all, merged);
            starts &= ~(m_all << 1);
            ends   &= ~m_all;
        }
        else
        {
            const uint64_t m_eq = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, v_eq);
            const uint64_t m_dup = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, v);
            const uint64_t m_sh_eq = m_dup & (m_eq >> 1) & (uint64_t)_kor_mask64(
                _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('<')), _mm512_cmpeq_epi8_mask(v, v_gt));
            m_all &= ~(m_sh_eq | (m_sh_eq << 1));
            if ((m_all & (m_all << 1)) != 0u)
            {
                uint64_t keep = 0u, rm = m_all;
                while (rm) { uint32_t bit = (uint32_t)__builtin_ctzll(rm); keep |= UINT64_C(1) << bit; rm &= ~(UINT64_C(3) << bit); }
                m_all = keep;
            }
            cls = _mm512_mask_mov_epi8(cls_clean, (__mmask64)m_all, merged);
            starts &= ~(m_all << 1);
            ends   &= ~m_all;
            if (m_sh_eq != 0u)
            {
                const __mmask64 m_shl_eq = (__mmask64)(m_sh_eq & (uint64_t)_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('<')));
                cls = _mm512_mask_mov_epi8(cls, m_shl_eq, _mm512_set1_epi8(T_SHL_ASSIGN));
                cls = _mm512_mask_mov_epi8(cls, (__mmask64)m_sh_eq & ~m_shl_eq, _mm512_set1_epi8(T_SHR_ASSIGN));
                starts &= ~((m_sh_eq << 1) | (m_sh_eq << 2));
                ends   &= ~(m_sh_eq | (m_sh_eq << 1));
            }
        }

        const uint32_t ntok = (uint32_t)__builtin_popcountll(starts);
        const __m512i sp_v = _mm512_maskz_compress_epi8((__mmask64)starts, v_iota);
        const __m512i ep_v = _mm512_maskz_compress_epi8((__mmask64)ends, v_sh1);
        const __m512i pk   = _mm512_permutexvar_epi8(sp_v, cls);
        const __m512i pl   = _mm512_sub_epi8(ep_v, sp_v);

        // #5221 Compact side-stream emission: 3x 64B stores (kind, len, rel_off) + 4B block base (ZERO 4x cvtepu8/add32!)
        _mm512_storeu_si512(g_out_kind + count, pk);
        _mm512_storeu_si512(g_out_len + count, pl);
        _mm512_storeu_si512(g_out_rel + count, sp_v);
        g_blk_base[blk_idx & 65535u] = (uint32_t)pos;
        blk_idx += 1u;
        count += ntok;

        if (post_kind != 0u)
        {
            g_out_kind[count] = post_kind;
            g_out_len[count] = post_len;
            g_out_rel[count] = 0u;
            count += 1u;
        }
        if (WF_UNLIKELY(!jumped && (int64_t)m_all_raw < 0))
        {
            count -= 1u;
            pos = pos + g_out_rel[count];
            prev_len = 0u;
            continue;
        }
        prev_len = jumped ? 0u : (uint32_t)__builtin_clzll(~word);
        pos = next_pos;
    }
    total_toks += count;
    for (uint32_t i = 0u; i < count; i += 64u) kind_sum += g_out_kind[i];
    return (KerRes){ total_toks, kind_sum, blk_idx };
}


// =========================================================================
// Kernel B0: 100% Branchless 64B Active-Bytes Token-Start + Class Bitmask Floor
// Zero branches in the 64B loop (load + VPERMT2B LUT + op-merge + starts/ends)!
// =========================================================================
static __attribute__((noinline)) KerRes kB0_pure_active_64B(const uint8_t* src, uint64_t len)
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

    uint64_t total_toks = 0u;
    uint64_t prev_word = 0u;
    uint64_t prev_merge = 0u;
    __m512i  acc = _mm512_setzero_si512();

    for (uint64_t pos = 0u; pos < len; pos += 64u)
    {
        const __m512i v      = _mm512_loadu_si512(src + pos);
        const __m512i v_next = _mm512_loadu_si512(src + pos + 1u);
        const __m512i cls0   = _mm512_or_si512(_mm512_permutex2var_epi8(vlo, v, vhi), _mm512_and_si512(v, v_80));
        const __mmask64 k_ws = _mm512_testn_epi8_mask(cls0, cls0);
        const uint64_t ws    = (uint64_t)k_ws;
        const uint64_t word  = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls0, v2);
        const uint64_t punct = (~ws) & ~word;
        const __m512i first  = _mm512_permutex2var_epi8(f_lo, v, f_hi);
        const __m512i second = _mm512_permutex2var_epi8(s_lo, _mm512_min_epu8(v_next, v127), s_hi);
        const __mmask64 km   = _mm512_test_epi8_mask(first, second);
        const uint64_t m_all = (uint64_t)km;
        const __m512i cls_c  = _mm512_andnot_si512(v_40, cls0);
        const __m512i merged = _mm512_permutex2var_epi8(v_mlo, _mm512_add_epi8(cls0, v_next), v_mhi);
        const __m512i cls    = _mm512_mask_mov_epi8(cls_c, km, merged);
        const uint64_t starts = ((word & ~((word << 1) | prev_word)) | punct) & ~((m_all << 1) | prev_merge);
        prev_word  = word >> 63;
        prev_merge = m_all >> 63;
        total_toks += (uint64_t)__builtin_popcountll(starts);
        acc = _mm512_xor_si512(acc, _mm512_maskz_mov_epi8((__mmask64)starts, cls));
    }
    uint64_t tmp[8] __attribute__((aligned(64)));
    _mm512_store_si512(tmp, acc);
    return (KerRes){ total_toks, tmp[0] ^ tmp[1] ^ tmp[2] ^ tmp[3] ^ tmp[4] ^ tmp[5] ^ tmp[6] ^ tmp[7], 0u };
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

// Extract active-code + whitespace bytes only (strip /* */, //, and # lines) into a separate padded buffer
static uint8_t* extract_active_only(const uint8_t* src, uint64_t len, uint64_t* out_len)
{
    size_t alloc = (size_t)((len + 4096u + 4095u) & ~(uint64_t)4095u);
    uint8_t* dst = (uint8_t*)mmap(NULL, alloc, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (dst == MAP_FAILED) { perror("mmap active"); exit(1); }
    (void)madvise(dst, alloc, MADV_HUGEPAGE);
    uint64_t p = 0u, o = 0u;
    bool in_bc = false, line_start = true;
    while (p < len)
    {
        uint8_t c = src[p];
        if (in_bc)
        {
            if (c == '*' && p + 1u < len && src[p + 1u] == '/') { p += 2u; in_bc = false; continue; }
            if (c == '\n') line_start = true;
            p += 1u;
            continue;
        }
        if (c == '/' && p + 1u < len && src[p + 1u] == '*') { in_bc = true; p += 2u; continue; }
        if (c == '/' && p + 1u < len && src[p + 1u] == '/')
        {
            while (p < len && src[p] != '\n') p += 1u;
            continue;
        }
        if (c == '#' && line_start)
        {
            p = skip_dir_line(src, p, len);
            line_start = true;
            continue;
        }
        if (c == '"' || c == '\'')
        {
            uint64_t end = skip_string_lit(src, p, len);
            memcpy(dst + o, src + p, (size_t)(end - p));
            o += (end - p);
            p = end;
            line_start = false;
            continue;
        }
        dst[o++] = c;
        if (c == '\n') line_start = true;
        else if (c != ' ' && c != '\t' && c != '\r') line_start = false;
        p += 1u;
    }
    memset(dst + o, 0, 256u);
    *out_len = o;
    return dst;
}

static double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char** argv)
{
    if (argc < 4)
    {
        fprintf(stderr, "usage: %s <file> <kernel> <reps> [active_only=0|1]\n", argv[0]);
        fprintf(stderr, "kernels: verify, k0_read, kA1_warp64, kA2_cand128, kB1_stock, kB2_tokmask, kB3_compact_vpermt, kB4_compact_fp03\n");
        return 2;
    }
    const char* path = argv[1];
    const char* ker = argv[2];
    uint32_t reps = (uint32_t)strtoul(argv[3], NULL, 10);
    int active_only = (argc >= 5) ? atoi(argv[4]) : 0;

    uint64_t raw_len = 0u;
    uint8_t* raw_buf = load_file_padded(path, &raw_len);
    uint64_t len = raw_len;
    const uint8_t* buf = raw_buf;
    if (active_only)
    {
        buf = extract_active_only(raw_buf, raw_len, &len);
    }

    if (strcmp(ker, "verify") == 0)
    {
        KerRes ra0 = kA_oracle_scalar(buf, len);
        KerRes ra1 = kA1_warp_branchless_64B(buf, len);
        KerRes ra2 = kA2_warp_candidates_128B(buf, len);
        KerRes rb1 = kB1_stock_core_64B(buf, len);
        KerRes rb2 = kB2_branchless_tokmask_only(buf, len);
        KerRes rb3 = kB3_branchless_compact_emit(buf, len, false);
        KerRes rb4 = kB3_branchless_compact_emit(buf, len, true);
        printf("FILE=%s active_only=%d len=%llu\n", path, active_only, (unsigned long long)len);
        printf("  kA_oracle:  hash_lines=%llu dead_bytes=%llu\n", (unsigned long long)ra0.count, (unsigned long long)ra0.hash);
        printf("  kA1_warp64: hash_lines=%llu blocks=%llu in_bc=%llu (match_oracle=%s)\n",
               (unsigned long long)ra1.count, (unsigned long long)ra1.hash, (unsigned long long)ra1.aux,
               ra1.count == ra0.count ? "EXACT" : "DIFF");
        printf("  kA2_cand128:hash_lines=%llu blocks=%llu in_bc=%llu (delta_vs_oracle=%lld)\n",
               (unsigned long long)ra2.count, (unsigned long long)ra2.hash, (unsigned long long)ra2.aux,
               (long long)ra2.count - (long long)ra0.count);
        printf("  kB1_stock:  toks=%llu kind_sum=%llu\n", (unsigned long long)rb1.count, (unsigned long long)rb1.hash);
        printf("  kB2_tokmsk: toks=%llu cls_xor=%016llx (delta_toks=%lld)\n",
               (unsigned long long)rb2.count, (unsigned long long)rb2.hash, (long long)rb2.count - (long long)rb1.count);
        printf("  kB3_cmp_vp: toks=%llu kind_sum=%llu blks=%llu (delta_toks=%lld)\n",
               (unsigned long long)rb3.count, (unsigned long long)rb3.hash, (unsigned long long)rb3.aux,
               (long long)rb3.count - (long long)rb1.count);
        printf("  kB4_cmp_fp: toks=%llu kind_sum=%llu blks=%llu (match_kB3=%s)\n",
               (unsigned long long)rb4.count, (unsigned long long)rb4.hash, (unsigned long long)rb4.aux,
               (rb4.count == rb3.count && rb4.hash == rb3.hash) ? "EXACT" : "DIFF");
        return (ra1.count == ra0.count && rb4.count == rb3.count && rb4.hash == rb3.hash) ? 0 : 1;
    }

    // Warmup 1 pass before timed loop? No: perf stat wraps the whole binary, so keep warmup = 0 and use reps >= 100!
    // Touch pages cleanly during mmap read (already done by read()).
    volatile uint64_t sink = 0u;
    double t0 = now_sec();
    for (uint32_t r = 0u; r < reps; r += 1u)
    {
        KerRes res = {0, 0, 0};
        if (strcmp(ker, "k0_read") == 0) res = k0_read_floor(buf, len);
        else if (strcmp(ker, "kB0_pure_active") == 0) res = kB0_pure_active_64B(buf, len);
        else if (strcmp(ker, "kA1_warp64") == 0) res = kA1_warp_branchless_64B(buf, len);
        else if (strcmp(ker, "kA2_cand128") == 0) res = kA2_warp_candidates_128B(buf, len);
        else if (strcmp(ker, "kB1_stock") == 0) res = kB1_stock_core_64B(buf, len);
        else if (strcmp(ker, "kB2_tokmask") == 0) res = kB2_branchless_tokmask_only(buf, len);
        else if (strcmp(ker, "kB3_compact_vpermt") == 0) res = kB3_branchless_compact_emit(buf, len, false);
        else if (strcmp(ker, "kB4_compact_fp03") == 0) res = kB3_branchless_compact_emit(buf, len, true);
        else { fprintf(stderr, "unknown kernel %s\n", ker); return 2; }
        sink ^= res.count ^ res.hash;
    }
    double dt = now_sec() - t0;
    double total_bytes = (double)len * (double)reps;
    printf("KERNEL=%s active_only=%d bytes=%llu reps=%u total_MB=%.3f wall_s=%.6f GB_s=%.3f sink=%016llx\n",
           ker, active_only, (unsigned long long)len, reps, total_bytes / 1e6, dt, (total_bytes / 1e9) / dt,
           (unsigned long long)sink);
    return 0;
}
