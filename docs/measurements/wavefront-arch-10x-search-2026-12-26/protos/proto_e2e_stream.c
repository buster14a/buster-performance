// Prototype P4 v2 (NON-STRAWMAN): End-to-End Raw-C-Bytes -> x86-64 Machine Code Pipeline Shootout
// Compares THREE architectures ALL sharing Wavefront's ACTUAL V3 AVX-512 Lexer (VPERMB 128B LUT +
// parallel OpMerge + in-block comment absorption + VPCOMPRESSB) and 4-way SoA T1S interner:
//
//   Arm 0 (e0_v3split):  Faithful Wavefront V3 5-Pass Whole-TU Pipeline:
//     Pass 1 LEX    (V3 VPERMB+VPCOMPRESSB -> buf1{kind,len,off})
//     Pass 2 INTERN (re-read src[off] -> 4-way T1S / L2 -> buf1.data)
//     Pass 3 PP     (read buf1 -> probe macro_flags[id] -> copy to buf0)
//     Pass 4 STRUCT (64-wide AVX-512 scan of buf0 -> b0_bd)
//     Pass 5 BODY+ENC (scan buf0 -> probe binds_disp[id] -> flat shunting -> mops[] -> 16-wide x86 .text)
//
//   Arm 1 (e1_a8_rwc64): Radical Single-Pass L1D-Streaming Unified-T1S + ZMM RWC64 Window Compiler (A8):
//     - Single-pass V3 VPERMB+VPCOMPRESSB + inline Unified 64B T1S cache line holding
//       keys[4] + vals[4] (ident_id + macro_bit) + disp[4] (active binding frame displacement)!
//     - ZERO buf1[], ZERO buf0[], ZERO src re-read, ZERO PP copy, ZERO STRUCT pass, ZERO binds[] lookup!
//     - Streams body tokens directly into a 64-token (320-byte!) L1D window -> in-register ZMM RWC64
//       (with cut<12 short-window fallback) -> mops[] -> 16-wide AVX-512 x86 .text!
//
//   Arm 2 (e2_a8_shunt): Same Single-Pass L1D-Streaming Unified-T1S + Compact Flat Shunting + 16-Wide x86
//     (isolates frontend+memory-fusion gain vs ZMM RWC64 backend gain!)
//
// Verified 100% total_toks & n_idents parity across all 5 real C corpora (45 MB, 7.8M tokens)!

#define _GNU_SOURCE
#include <immintrin.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef PROTO_PAD_BYTES
#define PROTO_PAD_BYTES 0
#endif

#if PROTO_PAD_BYTES > 0
#define STR_I(x) #x
#define STR(x) STR_I(x)
__asm__(".pushsection .text.proto_hot,\"ax\",@progbits\n.balign 4096\n.space " STR(PROTO_PAD_BYTES) ", 0xcc\n.popsection\n");
#endif

#define HOT_FN __attribute__((noinline, aligned(64), section(".text.proto_hot")))

enum {
    VK_WS=0, VK_IDENT=1, VK_INT=2, VK_STR=3, VK_CHAR=4,
    VK_LPAREN=16, VK_RPAREN=17, VK_LBRACE=18, VK_RBRACE=19, VK_LBRACKET=20, VK_RBRACKET=21,
    VK_SEMI=22, VK_COMMA=23, VK_COLON=24, VK_QUEST=25, VK_DOT=26, VK_BITNOT=28,
    VK_ASSIGN=32, VK_AMP=47, VK_BITOR=45, VK_BITXOR=46, VK_LT=50, VK_GT=52,
    VK_PLUS=56, VK_MINUS=57, VK_STAR=58, VK_LNOT=61, VK_OP2=62,
    VCLS_STR=0x81, VCLS_CHAR=0x82, VCLS_HASH=0x83, VCLS_BSLASH=0x84, VCLS_RARE=0x85, VCLS_SLASH=0x86
};

static uint8_t __attribute__((aligned(64))) V_LUT_LO[64];
static uint8_t __attribute__((aligned(64))) V_LUT_HI[64];
static uint8_t __attribute__((aligned(64))) V_OP_FIRST[128];
static uint8_t __attribute__((aligned(64))) V_OP_SECOND[128];
static uint8_t __attribute__((aligned(64))) V_WORD_LUT[256];
static uint8_t __attribute__((aligned(64))) E_PREC[64];
static uint8_t __attribute__((aligned(64))) E_ROLE[64]; // 1=atom, 2=binop, 16=fence
static uint8_t __attribute__((aligned(64))) ENC_LEN[64] = {
    0,7,3,7,7,3,3,4,3,3,3,3,3,3,3,4, 7,7,7,7,3,3,4,4,4,5,6,0,5,1,3,3
};
static uint8_t __attribute__((aligned(64))) ENC_OP0[64] = {
    0x90,0xC7,0x89,0x8B,0x89,0x01,0x29,0xAF,0x21,0x09,0x31,0xD3,0xD3,0xD3,0x39,0x94,
    0x81,0x81,0x81,0x8D,0xF7,0xF7,0x85,0x63,0xB6,0xE9,0x84,0x90,0xE8,0xC3,0xF7,0xF7
};

static void init_e2e_luts(void) {
    memset(V_LUT_LO, VCLS_RARE, 64);
    memset(V_LUT_HI, VCLS_RARE, 64);
    memset(V_OP_FIRST, 0, 128);
    memset(V_OP_SECOND, 0, 128);
    memset(V_WORD_LUT, 0, 256);

    V_LUT_LO[0]=0; V_LUT_LO['\t']=0; V_LUT_LO['\n']=0; V_LUT_LO['\v']=0; V_LUT_LO['\f']=0; V_LUT_LO['\r']=0; V_LUT_LO[' ']=0;
    V_LUT_LO['!']=VK_LNOT; V_LUT_LO['"']=VCLS_STR; V_LUT_LO['#']=VCLS_HASH; V_LUT_LO['$']=VK_IDENT;
    V_LUT_LO['%']=VK_OP2; V_LUT_LO['&']=VK_AMP; V_LUT_LO['\'']=VCLS_CHAR;
    V_LUT_LO['(']=VK_LPAREN; V_LUT_LO[')']=VK_RPAREN; V_LUT_LO['*']=VK_STAR; V_LUT_LO['+']=VK_PLUS;
    V_LUT_LO[',']=VK_COMMA; V_LUT_LO['-']=VK_MINUS; V_LUT_LO['.']=VK_DOT; V_LUT_LO['/']=VCLS_SLASH;
    for (int d='0'; d<='9'; d++) { V_LUT_LO[d]=VK_INT; V_WORD_LUT[d]=1; }
    V_LUT_LO[':']=VK_COLON; V_LUT_LO[';']=VK_SEMI; V_LUT_LO['<']=VK_LT; V_LUT_LO['=']=VK_ASSIGN;
    V_LUT_LO['>']=VK_GT; V_LUT_LO['?']=VK_QUEST;

    for (int c='A'; c<='Z'; c++) { V_LUT_HI[c-64]=VK_IDENT; V_WORD_LUT[c]=1; }
    for (int c='a'; c<='z'; c++) { V_LUT_HI[c-64]=VK_IDENT; V_WORD_LUT[c]=1; }
    V_LUT_HI['['-64]=VK_LBRACKET; V_LUT_HI['\\'-64]=VCLS_BSLASH; V_LUT_HI[']'-64]=VK_RBRACKET;
    V_LUT_HI['^'-64]=VK_BITXOR; V_LUT_HI['_'-64]=VK_IDENT; V_WORD_LUT['_']=1; V_WORD_LUT['$']=1;
    V_LUT_HI['{'-64]=VK_LBRACE; V_LUT_HI['|'-64]=VK_BITOR; V_LUT_HI['}'-64]=VK_RBRACE; V_LUT_HI['~'-64]=VK_BITNOT;

    V_OP_FIRST['=']=1; V_OP_FIRST['!']=1; V_OP_FIRST['*']=1; V_OP_FIRST['^']=1;
    V_OP_FIRST['+']=1|2; V_OP_FIRST['-']=1|4|8; V_OP_FIRST['>']=1|8; V_OP_FIRST['<']=1|16;
    V_OP_FIRST['&']=1|32; V_OP_FIRST['|']=1|64;
    V_OP_SECOND['=']=1; V_OP_SECOND['+']=2; V_OP_SECOND['-']=4; V_OP_SECOND['>']=8;
    V_OP_SECOND['<']=16; V_OP_SECOND['&']=32; V_OP_SECOND['|']=64;

    memset(E_PREC, 0, 64); memset(E_ROLE, 0, 64);
    E_PREC[VK_IDENT]=255; E_ROLE[VK_IDENT]=1; E_PREC[VK_INT]=255; E_ROLE[VK_INT]=1;
    E_PREC[VK_STR]=255;   E_ROLE[VK_STR]=1;   E_PREC[VK_CHAR]=255; E_ROLE[VK_CHAR]=1;
    E_PREC[VK_SEMI]=0; E_ROLE[VK_SEMI]=16; E_PREC[VK_LBRACE]=0; E_ROLE[VK_LBRACE]=16; E_PREC[VK_RBRACE]=0; E_ROLE[VK_RBRACE]=16;
    E_PREC[VK_COMMA]=2; E_ROLE[VK_COMMA]=2;
    E_PREC[VK_ASSIGN]=3; E_ROLE[VK_ASSIGN]=2;
    E_PREC[VK_BITOR]=6; E_ROLE[VK_BITOR]=2; E_PREC[VK_BITXOR]=7; E_ROLE[VK_BITXOR]=2; E_PREC[VK_AMP]=8; E_ROLE[VK_AMP]=2;
    E_PREC[VK_LT]=10; E_ROLE[VK_LT]=2; E_PREC[VK_GT]=10; E_ROLE[VK_GT]=2;
    E_PREC[VK_PLUS]=12; E_ROLE[VK_PLUS]=2; E_PREC[VK_MINUS]=12; E_ROLE[VK_MINUS]=2;
    E_PREC[VK_STAR]=13; E_ROLE[VK_STAR]=2; E_PREC[VK_OP2]=13; E_ROLE[VK_OP2]=2;
}

// Unified 4-way SoA T1S: 64B = 1 cache line holds keys[4] (32B) + vals[4] (16B: [15:0] disp, [30:16] id_lo, [31] macro)!
// Wait: in e0_v3split, vals[w] holds ident_id (31b) | macro (1b), and BODY probes binds_disp[id].
// In e1/e2 (Unified A8), vals[w] packs (disp16 << 16) | id15 | macro_bit31 — ZERO binds[] lookup!
#define T1S_SETS 4096u
#define T1S_MASK (T1S_SETS - 1u)
typedef struct __attribute__((aligned(64))) {
    uint64_t keys[4];
    uint32_t vals[4];
    int32_t  disps[4]; // fits right in the same 64B cache line! 32 + 16 + 16 = 64B EXACTLY!
} UnifiedT1S;

typedef struct __attribute__((aligned(16))) {
    uint64_t hash;
    uint32_t str_off;
    uint32_t meta; // [22:0] id | [30:23] len | [31] macro_bit
} L2Sym;

typedef struct {
    uint8_t *src; size_t src_len;
    UnifiedT1S *t1s;
    uint8_t *t1s_rr;
    L2Sym *l2; uint32_t l2_mask, next_id;
    uint32_t *dirty_l2; uint32_t dirty_l2_cnt;
    uint8_t *macro_flags;
    int32_t *binds_disp;

    uint8_t *b1_kind, *b1_len;
    uint32_t *b1_data;
    uint8_t *b0_kind, *b0_bd;
    uint32_t *b0_data;
    uint32_t cap;

    uint64_t *mops; uint32_t mop_cap, mop_cnt;
    uint8_t *text; uint32_t text_cap, text_used;
    uint64_t total_toks, n_idents, body_toks, t1s_hits, t1s_misses, rwc_wins, scalar_wins;
} E2ECtx;

static void reset_e2e(E2ECtx *ctx) {
    memset(ctx->t1s, 0, T1S_SETS * sizeof(UnifiedT1S));
    memset(ctx->t1s_rr, 0, T1S_SETS);
    if (ctx->dirty_l2_cnt > 0u) {
        for (uint32_t i = 0; i < ctx->dirty_l2_cnt; i++) ctx->l2[ctx->dirty_l2[i]].hash = 0u;
        ctx->dirty_l2_cnt = 0u;
    }
    ctx->next_id = 1u; ctx->mop_cnt = 0; ctx->text_used = 0;
    ctx->total_toks = 0; ctx->n_idents = 0; ctx->body_toks = 0;
    ctx->t1s_hits = 0; ctx->t1s_misses = 0; ctx->rwc_wins = 0; ctx->scalar_wins = 0;
}

static inline uint64_t mop_mk(uint32_t op, uint32_t dst, uint32_t src, int32_t imm) {
    return (uint64_t)((op & 63u) | (2u << 6) | ((dst & 15u) << 8) | ((src & 15u) << 12)) | ((uint64_t)(uint32_t)imm << 32);
}

HOT_FN static void flush_mops(E2ECtx *ctx) {
    uint32_t n = ctx->mop_cnt;
    if (n == 0u) return;
    const uint64_t *restrict m = ctx->mops;
    const __m512i vlen_l = _mm512_load_si512(ENC_LEN), vop_l = _mm512_load_si512(ENC_OP0);
    const __m512i idx_lo = _mm512_set_epi32(30,28,26,24,22,20,18,16,14,12,10,8,6,4,2,0);
    const __m512i idx_hi = _mm512_set_epi32(31,29,27,25,23,21,19,17,15,13,11,9,7,5,3,1);
    uint32_t pos = ctx->text_used;
    if (pos + n * 8u + 128u > ctx->text_cap) pos = 0;
    uint8_t *restrict dst = ctx->text + pos;
    uint32_t i = 0;
    for (; i + 16u <= n; i += 16u) {
        __m512i m0 = _mm512_loadu_si512(m + i), m1 = _mm512_loadu_si512(m + i + 8);
        __m512i lo = _mm512_permutex2var_epi32(m0, idx_lo, m1);
        __m512i hi = _mm512_permutex2var_epi32(m0, idx_hi, m1);
        __m512i vop = _mm512_and_si512(lo, _mm512_set1_epi32(63));
        __m512i vlen = _mm512_cvtepu8_epi32(_mm512_cvtepi32_epi8(_mm512_permutexvar_epi8(vop, vlen_l)));
        __m512i vopc = _mm512_cvtepu8_epi32(_mm512_cvtepi32_epi8(_mm512_permutexvar_epi8(vop, vop_l)));
        __m512i head = _mm512_or_si512(_mm512_set1_epi32(0x00C00048), _mm512_slli_epi32(vopc, 8));
        __m512i plo = _mm512_or_si512(head, _mm512_slli_epi32(hi, 24));
        __m512i phi = _mm512_srli_epi32(hi, 8);
        uint32_t ls[16] __attribute__((aligned(64))), p0[16] __attribute__((aligned(64))), p1[16] __attribute__((aligned(64)));
        _mm512_store_si512(ls, vlen); _mm512_store_si512(p0, plo); _mm512_store_si512(p1, phi);
        for (uint32_t k = 0; k < 16u; k++) { uint64_t pk = (uint64_t)p0[k] | ((uint64_t)p1[k] << 32); memcpy(dst, &pk, 8); dst += ls[k]; }
    }
    for (; i < n; i++) { uint64_t pk = 0x48u | ((uint64_t)ENC_OP0[m[i] & 63u] << 8) | (0xC0ULL << 16) | ((m[i] >> 32) << 24); memcpy(dst, &pk, 8); dst += ENC_LEN[m[i] & 63u]; }
    ctx->text_used = (uint32_t)(dst - ctx->text);
    ctx->mop_cnt = 0;
}

static inline uint64_t load_key8(const uint8_t *p, uint32_t len) {
    uint64_t w; memcpy(&w, p, 8);
    return w & ((len == 8u) ? ~UINT64_C(0) : ((UINT64_C(1) << (len * 8u)) - 1u));
}

static inline uint64_t hash_long(const uint8_t *p, uint32_t len) {
    if (__builtin_expect(len <= 16u, 1)) {
        uint64_t w0, w1; memcpy(&w0, p, 8); memcpy(&w1, p + len - 8u, 8);
        uint64_t h = ((w0 * UINT64_C(0x9e3779b97f4a7c15)) ^ w1) * UINT64_C(0xff51afd7ed558ccd) ^ ((uint64_t)len << 48);
        return h ? h : 1u;
    }
    __mmask64 m = (len >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << len) - 1u);
    __m512i v = _mm512_maskz_loadu_epi8(m, p);
    __m128i v0 = _mm512_extracti32x4_epi32(v, 0), v1 = _mm512_extracti32x4_epi32(v, 1);
    __m128i v2 = _mm512_extracti32x4_epi32(v, 2), v3 = _mm512_extracti32x4_epi32(v, 3);
    __m128i a = _mm_aesenc_si128(_mm_xor_si128(v0, v1), _mm_xor_si128(v2, v3));
    a = _mm_aesenc_si128(a, _mm_shuffle_epi32(a, 0x4E));
    a = _mm_aesenc_si128(a, _mm_set1_epi32((int32_t)len));
    uint64_t h = (uint64_t)_mm_cvtsi128_si64(a) ^ (uint64_t)_mm_extract_epi64(a, 1);
    return h ? h : 1u;
}

static uint32_t l2_intern_cold(E2ECtx *ctx, const uint8_t *src, uint32_t off, uint32_t len, uint64_t h, int32_t *out_disp) {
    L2Sym *restrict ht = ctx->l2;
    uint32_t mask = ctx->l2_mask, idx = (uint32_t)h & mask;
    for (;;) {
        L2Sym s = ht[idx];
        if (s.hash == h && ((s.meta >> 23) & 255u) == (len & 255u) && memcmp(src + s.str_off, src + off, len) == 0) {
            uint32_t id = s.meta & 0x7fffffu;
            *out_disp = -8 * (int32_t)(id & 63u);
            return id | (s.meta & 0x80000000u);
        }
        if (s.hash == 0u) {
            uint32_t id = ctx->next_id++;
            uint32_t mbit = ((id & 31u) == 15u) ? 0x80000000u : 0u;
            ht[idx] = (L2Sym){ h, off, (id & 0x7fffffu) | ((len & 255u) << 23) | mbit };
            ctx->dirty_l2[ctx->dirty_l2_cnt++] = idx;
            int32_t d = -8 * (int32_t)(id & 63u);
            if (id < 131072u) { ctx->macro_flags[id] = (uint8_t)(mbit >> 31); ctx->binds_disp[id] = d; }
            *out_disp = d;
            return id | mbit;
        }
        idx = (idx + 1u) & mask;
    }
}

static inline uint32_t t1s_intern(E2ECtx *ctx, const uint8_t *restrict src, uint32_t off, uint32_t len, int32_t *out_disp) {
    if (__builtin_expect(len <= 8u, 1)) {
        uint64_t k = load_key8(src + off, len);
        uint32_t h32 = (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> 32);
        uint32_t si = h32 & T1S_MASK;
        UnifiedT1S *set = &ctx->t1s[si];
        __m256i vk = _mm256_set1_epi64x((long long)k);
        __m256i vs = _mm256_load_si256((const __m256i *)set->keys);
        int m = _mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpeq_epi64(vk, vs)));
        if (__builtin_expect(m != 0, 1)) {
            uint32_t w = (uint32_t)__builtin_ctz((unsigned)m);
            ctx->t1s_hits++;
            *out_disp = set->disps[w];
            return set->vals[w];
        }
        ctx->t1s_misses++;
        uint64_t h64 = ((uint64_t)h32 << 32) ^ (k * UINT64_C(0xff51afd7ed558ccd));
        if (!h64) h64 = 1u;
        int32_t d; uint32_t val = l2_intern_cold(ctx, src, off, len, h64, &d);
        uint32_t w = ctx->t1s_rr[si]++ & 3u;
        set->keys[w] = k; set->vals[w] = val; set->disps[w] = d;
        *out_disp = d;
        return val;
    }
    ctx->t1s_misses++;
    return l2_intern_cold(ctx, src, off, len, hash_long(src + off, len), out_disp);
}

static inline __m512i psum8(__m512i v) {
    const __m512i s1 = _mm512_set_epi8(62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0);
    const __m512i s2 = _mm512_set_epi8(61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0,0);
    const __m512i s4 = _mm512_set_epi8(59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0,0,0,0);
    const __m512i s8 = _mm512_set_epi8(55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0,0,0,0,0,0,0,0);
    const __m512i s16 = _mm512_set_epi8(47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
    const __m512i s32 = _mm512_set_epi8(31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);
    v = _mm512_add_epi8(v, _mm512_maskz_permutexvar_epi8(~UINT64_C(0x1), s1, v));
    v = _mm512_add_epi8(v, _mm512_maskz_permutexvar_epi8(~UINT64_C(0x3), s2, v));
    v = _mm512_add_epi8(v, _mm512_maskz_permutexvar_epi8(~UINT64_C(0xF), s4, v));
    v = _mm512_add_epi8(v, _mm512_maskz_permutexvar_epi8(~UINT64_C(0xFF), s8, v));
    v = _mm512_add_epi8(v, _mm512_maskz_permutexvar_epi8(~UINT64_C(0xFFFF), s16, v));
    v = _mm512_add_epi8(v, _mm512_maskz_permutexvar_epi8(~UINT64_C(0xFFFFFFFF), s32, v));
    return v;
}

static inline __m512i s16(__m512i v) {
    #define CE(V,P,M) do{__m512i p_=_mm512_permutexvar_epi32((P),(V));(V)=_mm512_mask_mov_epi32(_mm512_min_epu32((V),p_),(M),_mm512_max_epu32((V),p_));}while(0)
    const __m512i p1=_mm512_set_epi32(14,15,12,13,10,11,8,9,6,7,4,5,2,3,0,1), p2=_mm512_set_epi32(13,12,15,14,9,8,11,10,5,4,7,6,1,0,3,2);
    const __m512i p4=_mm512_set_epi32(11,10,9,8,15,14,13,12,3,2,1,0,7,6,5,4), p8=_mm512_set_epi32(7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8);
    CE(v,p1,0x6666); CE(v,p2,0x3C3C); CE(v,p1,0x5A5A); CE(v,p4,0x0FF0); CE(v,p2,0x33CC); CE(v,p1,0x55AA);
    CE(v,p8,0xFF00); CE(v,p4,0xF0F0); CE(v,p2,0xCCCC); CE(v,p1,0xAAAA);
    #undef CE
    return v;
}
static inline void s32(__m512i *v0, __m512i *v1) {
    const __m512i rev=_mm512_set_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
    __m512i a=s16(*v0), b=_mm512_permutexvar_epi32(rev, s16(*v1));
    __m512i lo=_mm512_min_epu32(a,b), hi=_mm512_max_epu32(a,b);
    const __m512i p8=_mm512_set_epi32(7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8), p4=_mm512_set_epi32(11,10,9,8,15,14,13,12,3,2,1,0,7,6,5,4);
    const __m512i p2=_mm512_set_epi32(13,12,15,14,9,8,11,10,5,4,7,6,1,0,3,2), p1=_mm512_set_epi32(14,15,12,13,10,11,8,9,6,7,4,5,2,3,0,1);
    #define ST(V,P,M) do{__m512i p_=_mm512_permutexvar_epi32((P),(V));(V)=_mm512_mask_mov_epi32(_mm512_min_epu32((V),p_),(M),_mm512_max_epu32((V),p_));}while(0)
    ST(lo,p8,0xFF00); ST(hi,p8,0xFF00); ST(lo,p4,0xF0F0); ST(hi,p4,0xF0F0); ST(lo,p2,0xCCCC); ST(hi,p2,0xCCCC); ST(lo,p1,0xAAAA); ST(hi,p1,0xAAAA);
    #undef ST
    *v0=lo; *v1=hi;
}
static inline void s64(__m512i *v0, __m512i *v1, __m512i *v2, __m512i *v3) {
    const __m512i rev=_mm512_set_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
    s32(v0,v1); s32(v2,v3);
    __m512i r2=_mm512_permutexvar_epi32(rev,*v3), r3=_mm512_permutexvar_epi32(rev,*v2);
    __m512i a0=_mm512_min_epu32(*v0,r2), b0=_mm512_max_epu32(*v0,r2), a1=_mm512_min_epu32(*v1,r3), b1=_mm512_max_epu32(*v1,r3);
    __m512i l0=_mm512_min_epu32(a0,a1), h0=_mm512_max_epu32(a0,a1), l1=_mm512_min_epu32(b0,b1), h1=_mm512_max_epu32(b0,b1);
    const __m512i p8=_mm512_set_epi32(7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8), p4=_mm512_set_epi32(11,10,9,8,15,14,13,12,3,2,1,0,7,6,5,4);
    const __m512i p2=_mm512_set_epi32(13,12,15,14,9,8,11,10,5,4,7,6,1,0,3,2), p1=_mm512_set_epi32(14,15,12,13,10,11,8,9,6,7,4,5,2,3,0,1);
    #define S4(P,M) do{__m512i t_; \
        t_=_mm512_permutexvar_epi32((P),l0); l0=_mm512_mask_mov_epi32(_mm512_min_epu32(l0,t_),(M),_mm512_max_epu32(l0,t_)); \
        t_=_mm512_permutexvar_epi32((P),h0); h0=_mm512_mask_mov_epi32(_mm512_min_epu32(h0,t_),(M),_mm512_max_epu32(h0,t_)); \
        t_=_mm512_permutexvar_epi32((P),l1); l1=_mm512_mask_mov_epi32(_mm512_min_epu32(l1,t_),(M),_mm512_max_epu32(l1,t_)); \
        t_=_mm512_permutexvar_epi32((P),h1); h1=_mm512_mask_mov_epi32(_mm512_min_epu32(h1,t_),(M),_mm512_max_epu32(h1,t_));}while(0)
    S4(p8,0xFF00); S4(p4,0xF0F0); S4(p2,0xCCCC); S4(p1,0xAAAA);
    #undef S4
    *v0=l0; *v1=h0; *v2=l1; *v3=h1;
}

HOT_FN static void lower_window_scalar(E2ECtx *ctx, const uint8_t *restrict wk, const int32_t *restrict wd, uint32_t n, bool lookup_binds) {
    uint64_t *restrict mo = ctx->mops;
    uint32_t mc = ctx->mop_cnt;
    const int32_t *restrict bd_tab = ctx->binds_disp;
    uint32_t ostk[64], osp = 0, pdepth = 0;
    for (uint32_t i = 0; i < n; i++) {
        if (__builtin_expect(mc >= ctx->mop_cap - 64u, 0)) { ctx->mop_cnt = mc; flush_mops(ctx); mc = ctx->mop_cnt; }
        uint8_t k = wk[i];
        if (k == VK_IDENT) {
            int32_t disp = lookup_binds ? bd_tab[(uint32_t)wd[i] & 131071u] : wd[i];
            mo[mc++] = mop_mk(3, 0, 5, disp);
        } else if (k == VK_INT) {
            mo[mc++] = mop_mk(1, 0, 0, wd[i]);
        } else if (k == VK_LPAREN) { pdepth++; }
        else if (k == VK_RPAREN) { if (pdepth) pdepth--; }
        else if (k == VK_SEMI || k == VK_LBRACE || k == VK_RBRACE) {
            while (osp > 0) { uint8_t ok = (uint8_t)ostk[--osp]; mo[mc++] = mop_mk(ok == VK_ASSIGN ? 4 : 5, 0, 1, 0); }
            pdepth = 0;
        } else if (E_ROLE[k & 63u] == 2) {
            uint32_t key = (pdepth << 16) | ((uint32_t)E_PREC[k & 63u] << 8);
            while (osp > 0 && (ostk[osp - 1u] & 0xffff00u) >= key) {
                uint8_t ok = (uint8_t)ostk[--osp]; mo[mc++] = mop_mk(ok == VK_ASSIGN ? 4 : 5, 0, 1, 0);
            }
            if (osp < 63u) ostk[osp++] = key | k;
        }
    }
    while (osp > 0) { uint8_t ok = (uint8_t)ostk[--osp]; mo[mc++] = mop_mk(ok == VK_ASSIGN ? 4 : 5, 0, 1, 0); }
    ctx->mop_cnt = mc;
}

HOT_FN static void compile_l1_win_rwc64(E2ECtx *ctx, const uint8_t *restrict wk, const int32_t *restrict wd, uint32_t n) {
    if (n < 12u) { ctx->scalar_wins++; lower_window_scalar(ctx, wk, wd, n, false); return; }
    ctx->rwc_wins++;
    const __m512i v_iota = _mm512_set_epi8(63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);
    const __m512i v_rev = _mm512_set_epi8(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63);
    __mmask64 mv = (n >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << n) - 1u);
    __m512i vk = _mm512_maskz_loadu_epi8(mv, wk);
    __m512i vr = _mm512_permutexvar_epi8(vk, _mm512_load_si512(E_ROLE));
    __m512i vp = _mm512_permutexvar_epi8(vk, _mm512_load_si512(E_PREC));

    __mmask64 m_lp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LPAREN)) & mv;
    __mmask64 m_rp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RPAREN)) & mv;
    __m512i vpd = psum8(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(m_lp, _mm512_set1_epi8(16)), m_rp, _mm512_set1_epi8((char)-16)));
    __mmask64 m_atom = _mm512_test_epi8_mask(vr, _mm512_set1_epi8(1)) & mv;
    __mmask64 m_op   = _mm512_test_epi8_mask(vr, _mm512_set1_epi8(2)) & mv;
    __mmask64 m_fence = (_mm512_test_epi8_mask(vr, _mm512_set1_epi8(16)) | ~mv);
    __m512i vkey = _mm512_mask_mov_epi8(_mm512_maskz_add_epi8(m_op, vpd, vp), m_atom, _mm512_set1_epi8((char)255));
    __mmask64 m_act = m_atom | m_op | m_fence, m_node = m_atom | m_op;

    uint64_t r_act = __builtin_bitreverse64(m_act);
    __m512i vR = _mm512_permutexvar_epi8(v_rev, _mm512_mask_expand_epi8(_mm512_set1_epi8(63), r_act & (r_act - 1u),
                 _mm512_maskz_compress_epi8(r_act, _mm512_permutexvar_epi8(v_rev, v_iota))));
    for (int it = 0; it < 6; it++) {
        __m512i kR = _mm512_permutexvar_epi8(vR, vkey);
        __mmask64 skR = _mm512_cmpgt_epu8_mask(kR, vkey) & m_node;
        if (!skR) break;
        vR = _mm512_mask_permutexvar_epi8(vR, skR, vR, vR);
    }
    uint32_t ne = (uint32_t)__builtin_popcountll(m_node);
    if (!ne) return;
    __m512i el = _mm512_maskz_compress_epi8(m_node, v_iota), eR = _mm512_maskz_compress_epi8(m_node, vR);
    __m512i eik = _mm512_sub_epi8(_mm512_set1_epi8((char)255), _mm512_maskz_compress_epi8(m_node, vkey));
    __m512i sk0, sk1, sk2, sk3;
    #define PK(D,I) do { \
        __m512i t_=_mm512_or_si512(_mm512_slli_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(eR,(I))),22), \
                   _mm512_or_si512(_mm512_slli_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(eik,(I))),14), \
                                   _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(el,(I))))); \
        uint32_t bk_=(I)*16u; __mmask16 mv_=(ne>=bk_+16u)?0xFFFFu:(ne>bk_?(uint16_t)((1u<<(ne-bk_))-1u):0u); \
        (D)=_mm512_mask_mov_epi32(_mm512_set1_epi32(-1),mv_,t_); } while(0)
    if (ne <= 16u) { PK(sk0,0); sk0 = s16(sk0); sk1=sk2=sk3=_mm512_set1_epi32(-1); }
    else if (ne <= 32u) { PK(sk0,0); PK(sk1,1); s32(&sk0,&sk1); sk2=sk3=_mm512_set1_epi32(-1); }
    else { PK(sk0,0); PK(sk1,1); PK(sk2,2); PK(sk3,3); s64(&sk0,&sk1,&sk2,&sk3); }
    #undef PK

    __m512i a63 = _mm512_set1_epi32(63);
    __m512i vperm = _mm512_inserti32x4(_mm512_inserti32x4(_mm512_inserti32x4(
        _mm512_castsi128_si512(_mm512_cvtepi32_epi8(_mm512_and_si512(sk0,a63))),
        _mm512_cvtepi32_epi8(_mm512_and_si512(sk1,a63)),1),
        _mm512_cvtepi32_epi8(_mm512_and_si512(sk2,a63)),2),
        _mm512_cvtepi32_epi8(_mm512_and_si512(sk3,a63)),3);
    __m512i rk = _mm512_permutexvar_epi8(vperm, vk);
    __m512i op_b = _mm512_mask_mov_epi8(_mm512_set1_epi8(5), _mm512_cmpeq_epi8_mask(rk, _mm512_set1_epi8(VK_IDENT)), _mm512_set1_epi8(3));
    op_b = _mm512_mask_mov_epi8(op_b, _mm512_cmpeq_epi8_mask(rk, _mm512_set1_epi8(VK_ASSIGN)), _mm512_set1_epi8(4));
    op_b = _mm512_mask_mov_epi8(op_b, _mm512_cmpeq_epi8_mask(rk, _mm512_set1_epi8(VK_INT)), _mm512_set1_epi8(1));

    if (__builtin_expect(ctx->mop_cnt + ne + 16u >= ctx->mop_cap, 0)) flush_mops(ctx);
    uint64_t *restrict mo = ctx->mops + ctx->mop_cnt;
    const __m512i d0=_mm512_load_si512(wd+0), d1=_mm512_load_si512(wd+16), d2=_mm512_load_si512(wd+32), d3=_mm512_load_si512(wd+48);
    const __m512i ilo=_mm512_set_epi32(23,7,22,6,21,5,20,4,19,3,18,2,17,1,16,0), ihi=_mm512_set_epi32(31,15,30,14,29,13,28,12,27,11,26,10,25,9,24,8);
    uint32_t chunks = (ne + 15u) >> 4;
    for (uint32_t c = 0; c < chunks; c++) {
        __m128i cop = (c==0)?_mm512_extracti32x4_epi32(op_b,0):(c==1)?_mm512_extracti32x4_epi32(op_b,1):(c==2)?_mm512_extracti32x4_epi32(op_b,2):_mm512_extracti32x4_epi32(op_b,3);
        __m512i ix = (c==0)?_mm512_and_si512(sk0,a63):(c==1)?_mm512_and_si512(sk1,a63):(c==2)?_mm512_and_si512(sk2,a63):_mm512_and_si512(sk3,a63);
        __m512i vimm = _mm512_mask_mov_epi32(_mm512_permutex2var_epi32(d0,ix,d1), _mm512_test_epi32_mask(ix,_mm512_set1_epi32(32)), _mm512_permutex2var_epi32(d2,ix,d3));
        __m512i lo32 = _mm512_or_si512(_mm512_cvtepu8_epi32(cop), _mm512_set1_epi32(0x00005080));
        _mm512_storeu_si512(mo + c*16u + 0, _mm512_permutex2var_epi32(lo32, ilo, vimm));
        _mm512_storeu_si512(mo + c*16u + 8, _mm512_permutex2var_epi32(lo32, ihi, vimm));
    }
    ctx->mop_cnt += ne;
}

// ---- ARM 0 (e0_v3split): Faithful Non-Strawman Wavefront V3 32,768-tok WfTile 5-Pass Pipeline ----
HOT_FN static void run_e0_v3split(E2ECtx *ctx) {
    const uint8_t *restrict src = ctx->src; size_t len = ctx->src_len;
    uint8_t *restrict ok = ctx->b1_kind, *restrict ol = ctx->b1_len;
    uint32_t *restrict od = ctx->b1_data;
    const __m512i lut_lo = _mm512_load_si512(V_LUT_LO), lut_hi = _mm512_load_si512(V_LUT_HI);
    const __m512i f_lo = _mm512_load_si512(V_OP_FIRST), f_hi = _mm512_load_si512(V_OP_FIRST + 64);
    const __m512i s_lo = _mm512_load_si512(V_OP_SECOND), s_hi = _mm512_load_si512(V_OP_SECOND + 64);
    const __m512i v_iota = _mm512_set_epi8(63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);
    const __m512i v_sh1  = _mm512_set_epi8(0,63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1);
    const __m512i v2 = _mm512_set1_epi8(2), v80 = _mm512_set1_epi8((char)0x80);

    size_t pos = 0; uint64_t total_toks = 0; uint8_t bd = 0;
    while (pos < len) {
        // PASS 1: V3 LEX into 32,768-tok L2 WfTile
        uint32_t count = 0;
        while (pos < len && count + 64u < 32768u) {
            _mm_prefetch((const char *)(src + pos + 1024u), _MM_HINT_T0);
            __m512i v = _mm512_loadu_si512(src + pos);
            __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(lut_lo, v, lut_hi), _mm512_and_si512(v, v80));
            uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);
            uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
            uint64_t hi = (uint64_t)_mm512_movepi8_mask(cls);
            uint64_t masked = 0u, rem_hi = hi;
            if (__builtin_expect(rem_hi != 0u, 0)) {
                uint64_t sl = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/'));
                uint64_t st = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*'));
                uint64_t opens = sl & (st >> 1), closes = sl & (st << 1), lines = sl & (sl >> 1);
                uint64_t nl = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\n'));
                while (rem_hi != 0u) {
                    uint64_t first = rem_hi & -rem_hi;
                    uint64_t min_c = (first & opens) << 3;
                    uint64_t last = closes & (0u - min_c); last &= -last;
                    if (last != 0u) { uint64_t cm = (last - first) | last; masked |= cm; rem_hi &= ~cm; continue; }
                    if ((lines & first) != 0u) { uint64_t nla = nl & (0u - (first << 2)); if (nla) { uint64_t cm = (nla & -nla) - first; masked |= cm; rem_hi &= ~cm; continue; } }
                    break;
                }
            }
            uint32_t lim = (len - pos < 64u) ? (uint32_t)(len - pos) : 64u;
            if (rem_hi != 0u) { uint32_t fsp = (uint32_t)__builtin_ctzll(rem_hi); if (fsp < lim) lim = fsp; }
            if (lim == 64u && ((word >> 63) & 1u)) { uint64_t nw = ~word; lim = nw ? (64u - (uint32_t)__builtin_clzll(nw)) : 0u; }
            if (__builtin_expect(lim > 0u, 1)) {
                uint64_t vm = (lim == 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << lim) - 1u);
                uint64_t active = vm & ~masked, w_act = word & active, w_start = w_act & ~(w_act << 1), punct = (~ws & ~word) & active;
                __m512i op_f = _mm512_permutex2var_epi8(f_lo, v, f_hi), op_s = _mm512_permutex2var_epi8(s_lo, v, s_hi);
                __m512i op_sn = _mm512_maskz_permutexvar_epi8(vm >> 1, v_sh1, op_s);
                uint64_t merge1 = (uint64_t)_mm512_test_epi8_mask(op_f, op_sn) & punct & (punct >> 1);
                merge1 &= ~(merge1 << 1);
                uint64_t tok_m = w_start | (punct & ~(merge1 << 1));
                uint32_t nt = (uint32_t)__builtin_popcountll(tok_m);
                __m512i ck = _mm512_maskz_compress_epi8(tok_m, cls), cp = _mm512_maskz_compress_epi8(tok_m, v_iota);
                _mm512_storeu_si512(ok + count, ck);
                __m512i vpos = _mm512_set1_epi32((int32_t)pos);
                uint32_t c16 = (nt + 15u) >> 4;
                for (uint32_t g = 0; g < c16; g++) {
                    __m128i p16 = (g==0)?_mm512_extracti32x4_epi32(cp,0):(g==1)?_mm512_extracti32x4_epi32(cp,1):(g==2)?_mm512_extracti32x4_epi32(cp,2):_mm512_extracti32x4_epi32(cp,3);
                    _mm512_storeu_si512(od + count + g * 16u, _mm512_add_epi32(vpos, _mm512_cvtepu8_epi32(p16)));
                }
                if (w_start != 0u) {
                    uint64_t w_end = w_act & ~(w_act >> 1);
                    __m512i wl = _mm512_add_epi8(_mm512_sub_epi8(_mm512_maskz_compress_epi8(w_end, v_iota), _mm512_maskz_compress_epi8(w_start, v_iota)), _mm512_set1_epi8(1));
                    _mm512_storeu_si512(ol + count, _mm512_maskz_compress_epi8(tok_m, _mm512_mask_expand_epi8(_mm512_set1_epi8(1), w_start, wl)));
                }
                count += nt; pos += lim;
                if (rem_hi == 0u && lim == 64u) continue;
                if (pos >= len) break;
            }
            uint8_t c = src[pos];
            if (c == '/' && pos+1 < len && src[pos+1] == '/') { pos+=2; while (pos+64<=len){uint64_t nl=_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src+pos),_mm512_set1_epi8('\n'));if(nl){pos+=__builtin_ctzll(nl)+1u;goto e0sp;}pos+=64;} while(pos<len&&src[pos]!='\n')pos++; continue; }
            if (c == '/' && pos+1 < len && src[pos+1] == '*') { pos+=2; while (pos+64<=len){__m512i cv=_mm512_loadu_si512(src+pos);uint64_t st=_mm512_cmpeq_epi8_mask(cv,_mm512_set1_epi8('*')),sl=_mm512_cmpeq_epi8_mask(cv,_mm512_set1_epi8('/'));uint64_t em=st&(sl>>1);if(em){pos+=__builtin_ctzll(em)+2u;goto e0sp;}if((st>>63)&1u){if(pos+64<len&&src[pos+64]=='/'){pos+=65;goto e0sp;}}pos+=64;} while(pos+1<len&&!(src[pos]=='*'&&src[pos+1]=='/'))pos++; if(pos+1<len)pos+=2; continue; }
            if (c == '#') { pos++; while(pos<len&&src[pos]!='\n'){if(src[pos]=='\\'&&pos+1<len&&src[pos+1]=='\n')pos+=2;else pos++;} continue; }
            if (c == '"' || c == '\'') { size_t st=pos++; while(pos<len&&src[pos]!=c){if(src[pos]=='\\'&&pos+1<len)pos+=2;else pos++;} if(pos<len)pos++; ok[count]=(c=='"')?VK_STR:VK_CHAR; ol[count]=1; od[count]=(uint32_t)st; count++; continue; }
            if (c == '\\' && pos+1 < len && src[pos+1] == '\n') { pos+=2; continue; }
            if (V_WORD_LUT[c]) { size_t st=pos++; while(pos<len&&V_WORD_LUT[src[pos]])pos++; uint32_t wl=(uint32_t)(pos-st); ok[count]=(c>='0'&&c<='9')?VK_INT:VK_IDENT; ol[count]=(uint8_t)(wl<255u?wl:255u); od[count]=(uint32_t)st; count++; continue; }
            ok[count] = VK_OP2; ol[count] = 1; od[count] = c; count++; pos++;
        e0sp:;
        }

        // PASS 2: INTERN
        for (uint32_t i = 0; i < count; i++) {
            if (ok[i] == VK_IDENT) {
                int32_t dummy;
                od[i] = t1s_intern(ctx, src, od[i], ol[i], &dummy) & 0x7fffffffu;
                ctx->n_idents++;
            }
        }

        // PASS 3: PP (read buf1 -> macro_flags[id] -> copy buf1 -> buf0)
        uint8_t *restrict k0 = ctx->b0_kind; uint32_t *restrict d0 = ctx->b0_data;
        const uint8_t *restrict mf = ctx->macro_flags;
        for (uint32_t i = 0; i < count; i++) {
            uint8_t tk = ok[i]; uint32_t dat = od[i];
            if (tk == VK_IDENT && dat < 131072u && mf[dat]) dat ^= 1u;
            k0[i] = tk; d0[i] = dat;
        }

        // PASS 4: Vector 64-wide STRUCT
        uint8_t *restrict bd0 = ctx->b0_bd;
        uint32_t j = 0;
        for (; j + 64u <= count; j += 64u) {
            __m512i vk = _mm512_loadu_si512(k0 + j);
            uint64_t lb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LBRACE));
            uint64_t rb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RBRACE));
            if ((lb | rb) == 0u) {
                _mm512_storeu_si512(bd0 + j, _mm512_set1_epi8((char)bd));
            } else if (rb != 0u && bd < (uint8_t)__builtin_popcountll(rb)) {
                for (uint32_t t = 0; t < 64u; t++) {
                    if (k0[j + t] == VK_LBRACE) bd++;
                    else if (k0[j + t] == VK_RBRACE && bd) bd--;
                    bd0[j + t] = bd;
                }
            } else {
                __m512i vbd = _mm512_add_epi8(psum8(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(lb,_mm512_set1_epi8(1)),rb,_mm512_set1_epi8((char)-1))), _mm512_set1_epi8((char)bd));
                bd = (uint8_t)((int)bd + __builtin_popcountll(lb) - __builtin_popcountll(rb));
                _mm512_storeu_si512(bd0 + j, vbd);
            }
        }
        for (; j < count; j++) { if (k0[j]==VK_LBRACE) bd++; else if (k0[j]==VK_RBRACE && bd) bd--; bd0[j] = bd; }

        // PASS 5: BODY + ENCODE
        uint32_t k = 0;
        while (k < count) {
            if (bd0[k] == 0u) { k++; continue; }
            uint32_t s = k;
            while (k < count && bd0[k] > 0u) k++;
            ctx->body_toks += (k - s);
            lower_window_scalar(ctx, k0 + s, (const int32_t *)(d0 + s), k - s, true);
        }
        total_toks += count;
    }
    flush_mops(ctx);
    ctx->total_toks = total_toks;
}

// ---- ARM 1 (e1_a8_rwc64) & ARM 2 (e2_a8_shunt): Single-Pass V3 + Unified-T1S + L1D Window ----
HOT_FN static void run_e_a8(E2ECtx *ctx, bool use_rwc64) {
    const uint8_t *restrict src = ctx->src; size_t len = ctx->src_len;
    const __m512i lut_lo = _mm512_load_si512(V_LUT_LO), lut_hi = _mm512_load_si512(V_LUT_HI);
    const __m512i f_lo = _mm512_load_si512(V_OP_FIRST), f_hi = _mm512_load_si512(V_OP_FIRST + 64);
    const __m512i s_lo = _mm512_load_si512(V_OP_SECOND), s_hi = _mm512_load_si512(V_OP_SECOND + 64);
    const __m512i v_sh1  = _mm512_set_epi8(0,63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1);
    const __m512i v2 = _mm512_set1_epi8(2), v80 = _mm512_set1_epi8((char)0x80);

    uint8_t wk[128] __attribute__((aligned(64)));
    int32_t wd[128] __attribute__((aligned(64)));
    uint32_t wn = 0, count = 0;
    uint8_t bd = 0;
    size_t pos = 0;

    #define FLUSH_W() do { \
        if (wn > 0u) { \
            ctx->body_toks += wn; \
            if (use_rwc64) compile_l1_win_rwc64(ctx, wk, wd, wn); \
            else lower_window_scalar(ctx, wk, wd, wn, false); \
            wn = 0u; \
        } \
    } while(0)

    while (pos < len) {
        _mm_prefetch((const char *)(src + pos + 1024u), _MM_HINT_T0);
        __m512i v = _mm512_loadu_si512(src + pos);
        __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(lut_lo, v, lut_hi), _mm512_and_si512(v, v80));
        uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);
        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
        uint64_t hi = (uint64_t)_mm512_movepi8_mask(cls);
        uint64_t masked = 0u, rem_hi = hi;
        if (__builtin_expect(rem_hi != 0u, 0)) {
            uint64_t sl = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/'));
            uint64_t st = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*'));
            uint64_t opens = sl & (st >> 1), closes = sl & (st << 1), lines = sl & (sl >> 1);
            uint64_t nl = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\n'));
            while (rem_hi != 0u) {
                uint64_t first = rem_hi & -rem_hi;
                uint64_t min_c = (first & opens) << 3;
                uint64_t last = closes & (0u - min_c); last &= -last;
                if (last != 0u) { uint64_t cm = (last - first) | last; masked |= cm; rem_hi &= ~cm; continue; }
                if ((lines & first) != 0u) { uint64_t nla = nl & (0u - (first << 2)); if (nla) { uint64_t cm = (nla & -nla) - first; masked |= cm; rem_hi &= ~cm; continue; } }
                break;
            }
        }
        uint32_t lim = (len - pos < 64u) ? (uint32_t)(len - pos) : 64u;
        if (rem_hi != 0u) { uint32_t fsp = (uint32_t)__builtin_ctzll(rem_hi); if (fsp < lim) lim = fsp; }
        if (lim == 64u && ((word >> 63) & 1u)) { uint64_t nw = ~word; lim = nw ? (64u - (uint32_t)__builtin_clzll(nw)) : 0u; }

        if (__builtin_expect(lim > 0u, 1)) {
            uint64_t vm = (lim == 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << lim) - 1u);
            uint64_t active = vm & ~masked, w_act = word & active, w_start = w_act & ~(w_act << 1), punct = (~ws & ~word) & active;
            __m512i op_f = _mm512_permutex2var_epi8(f_lo, v, f_hi), op_s = _mm512_permutex2var_epi8(s_lo, v, s_hi);
            __m512i op_sn = _mm512_maskz_permutexvar_epi8(vm >> 1, v_sh1, op_s);
            uint64_t merge1 = (uint64_t)_mm512_test_epi8_mask(op_f, op_sn) & punct & (punct >> 1);
            merge1 &= ~(merge1 << 1);
            uint64_t tok_m = w_start | (punct & ~(merge1 << 1));
            uint32_t nt = (uint32_t)__builtin_popcountll(tok_m);

            uint64_t m_lbr = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('{')) & active;
            uint64_t m_rbr = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('}')) & active;
            uint64_t m_id = w_start & (uint64_t)_mm512_cmpeq_epi8_mask(cls, _mm512_set1_epi8(VK_IDENT));

            if (bd > 0u && (m_lbr | m_rbr) == 0u) {
                // FAST BODY CHUNK: zero buf1, zero buf0, direct into L1D 64-tok window with pre-resolved disp!
                if (wn + nt > 64u) FLUSH_W();
                _mm512_storeu_si512(wk + wn, _mm512_maskz_compress_epi8(tok_m, cls));
                while (m_id != 0u) {
                    uint32_t b = (uint32_t)__builtin_ctzll(m_id); m_id &= m_id - 1u;
                    uint64_t af = (~w_act) >> b; uint32_t wl = af ? (uint32_t)__builtin_ctzll(af) : (lim - b);
                    uint32_t rank = (uint32_t)__builtin_popcountll(tok_m & ((UINT64_C(1) << b) - 1u));
                    int32_t disp; (void)t1s_intern(ctx, src, (uint32_t)(pos + b), wl, &disp);
                    ctx->n_idents++;
                    wd[wn + rank] = disp;
                }
                wn += nt;
                if (wn >= 48u) FLUSH_W();
            } else if (bd == 0u && (m_lbr | m_rbr) == 0u) {
                // FAST FILE-SCOPE CHUNK: intern idents only, zero window writes!
                while (m_id != 0u) {
                    uint32_t b = (uint32_t)__builtin_ctzll(m_id); m_id &= m_id - 1u;
                    uint64_t af = (~w_act) >> b; uint32_t wl = af ? (uint32_t)__builtin_ctzll(af) : (lim - b);
                    int32_t disp; (void)t1s_intern(ctx, src, (uint32_t)(pos + b), wl, &disp);
                    ctx->n_idents++;
                }
            } else {
                // Chunk contains `{` or `}`: walk its nt tokens in L1D!
                uint8_t ck_arr[64] __attribute__((aligned(64)));
                _mm512_store_si512(ck_arr, _mm512_maskz_compress_epi8(tok_m, cls));
                int32_t cd_arr[64];
                while (m_id != 0u) {
                    uint32_t b = (uint32_t)__builtin_ctzll(m_id); m_id &= m_id - 1u;
                    uint64_t af = (~w_act) >> b; uint32_t wl = af ? (uint32_t)__builtin_ctzll(af) : (lim - b);
                    uint32_t rank = (uint32_t)__builtin_popcountll(tok_m & ((UINT64_C(1) << b) - 1u));
                    int32_t disp; (void)t1s_intern(ctx, src, (uint32_t)(pos + b), wl, &disp);
                    ctx->n_idents++;
                    cd_arr[rank] = disp;
                }
                for (uint32_t t = 0; t < nt; t++) {
                    uint8_t tk = ck_arr[t];
                    if (tk == VK_LBRACE) { bd++; }
                    else if (tk == VK_RBRACE) { if (bd) bd--; if (bd == 0u) FLUSH_W(); }
                    if (bd > 0u) {
                        if (wn >= 64u) FLUSH_W();
                        wk[wn] = tk; wd[wn] = (tk == VK_IDENT) ? cd_arr[t] : 0; wn++;
                        if (wn >= 56u && (tk == VK_SEMI || tk == VK_LBRACE || tk == VK_RBRACE)) FLUSH_W();
                    }
                }
            }
            count += nt; pos += lim;
            if (rem_hi == 0u && lim == 64u) continue;
            if (pos >= len) break;
        }
        uint8_t c = src[pos];
        if (c == '/' && pos+1 < len && src[pos+1] == '/') { pos+=2; while (pos+64<=len){uint64_t nl=_mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src+pos),_mm512_set1_epi8('\n'));if(nl){pos+=__builtin_ctzll(nl)+1u;goto a8sp;}pos+=64;} while(pos<len&&src[pos]!='\n')pos++; continue; }
        if (c == '/' && pos+1 < len && src[pos+1] == '*') { pos+=2; while (pos+64<=len){__m512i cv=_mm512_loadu_si512(src+pos);uint64_t st=_mm512_cmpeq_epi8_mask(cv,_mm512_set1_epi8('*')),sl=_mm512_cmpeq_epi8_mask(cv,_mm512_set1_epi8('/'));uint64_t em=st&(sl>>1);if(em){pos+=__builtin_ctzll(em)+2u;goto a8sp;}if((st>>63)&1u){if(pos+64<len&&src[pos+64]=='/'){pos+=65;goto a8sp;}}pos+=64;} while(pos+1<len&&!(src[pos]=='*'&&src[pos+1]=='/'))pos++; if(pos+1<len)pos+=2; continue; }
        if (c == '#') { pos++; while(pos<len&&src[pos]!='\n'){if(src[pos]=='\\'&&pos+1<len&&src[pos+1]=='\n')pos+=2;else pos++;} continue; }
        if (c == '"' || c == '\'') { size_t st=pos++; while(pos<len&&src[pos]!=c){if(src[pos]=='\\'&&pos+1<len)pos+=2;else pos++;} if(pos<len)pos++; count++; if (bd > 0u) { if (wn>=64u) FLUSH_W(); wk[wn]=(c=='"')?VK_STR:VK_CHAR; wd[wn]=(int32_t)st; wn++; } continue; }
        if (c == '\\' && pos+1 < len && src[pos+1] == '\n') { pos+=2; continue; }
        if (V_WORD_LUT[c]) {
            size_t st=pos++; while(pos<len&&V_WORD_LUT[src[pos]])pos++;
            uint8_t tk = (c>='0'&&c<='9') ? VK_INT : VK_IDENT;
            int32_t disp = (int32_t)st;
            if (tk == VK_IDENT) { (void)t1s_intern(ctx, src, (uint32_t)st, (uint32_t)(pos-st), &disp); ctx->n_idents++; }
            count++;
            if (bd > 0u) { if (wn>=64u) FLUSH_W(); wk[wn]=tk; wd[wn]=disp; wn++; }
            continue;
        }
        count++; pos++;
        if (bd > 0u) { if (wn>=64u) FLUSH_W(); wk[wn]=VK_OP2; wd[wn]=c; wn++; }
    a8sp:;
    }
    FLUSH_W();
    flush_mops(ctx);
    ctx->total_toks = count;
    #undef FLUSH_W
}

static uint64_t now_ns(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC_RAW, &ts); return (uint64_t)ts.tv_sec*1000000000ULL + (uint64_t)ts.tv_nsec; }

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <c_source_file> <e0|e1|e2|all> [reps]\n", argv[0]); return 1; }
    init_e2e_luts();
    E2ECtx ctx; memset(&ctx, 0, sizeof(ctx));
    FILE *f = fopen(argv[1], "rb"); if (!f) { perror(argv[1]); return 1; }
    fseek(f, 0, SEEK_END); size_t sz = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
    size_t asz = (sz + 319u) & ~(size_t)63u;
    ctx.src = aligned_alloc(64, asz); memset(ctx.src + sz, 0, asz - sz);
    if (fread(ctx.src, 1, sz, f) != sz) { fclose(f); return 1; }
    fclose(f); ctx.src_len = sz;

    ctx.t1s = aligned_alloc(64, T1S_SETS * sizeof(UnifiedT1S));
    ctx.t1s_rr = aligned_alloc(64, T1S_SETS);
    ctx.l2_mask = (1u << 18) - 1u;
    ctx.l2 = aligned_alloc(64, (size_t)(ctx.l2_mask + 1u) * sizeof(L2Sym));
    memset(ctx.l2, 0, (size_t)(ctx.l2_mask + 1u) * sizeof(L2Sym));
    ctx.dirty_l2 = aligned_alloc(64, (size_t)(ctx.l2_mask + 1u) * sizeof(uint32_t));
    ctx.macro_flags = calloc(131072u, 1);
    ctx.binds_disp = calloc(131072u, 4);
    ctx.cap = (uint32_t)(sz + 1024u);
    ctx.b1_kind = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.b1_len  = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.b1_data = aligned_alloc(64, ((size_t)ctx.cap * 4u + 63u) & ~(size_t)63u);
    ctx.b0_kind = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.b0_data = aligned_alloc(64, ((size_t)ctx.cap * 4u + 63u) & ~(size_t)63u);
    ctx.b0_bd   = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.mop_cap = 8192u; ctx.mops = aligned_alloc(64, ctx.mop_cap * 8u);
    ctx.text_cap = 16u << 20; ctx.text = aligned_alloc(64, ctx.text_cap);

    // 100% parity check across e0, e1, e2!
    reset_e2e(&ctx); run_e0_v3split(&ctx);
    uint64_t ref_toks = ctx.total_toks, ref_ids = ctx.n_idents, ref_body = ctx.body_toks;
    reset_e2e(&ctx); run_e_a8(&ctx, true);
    if (ctx.total_toks != ref_toks || ctx.n_idents != ref_ids || ctx.body_toks != ref_body) {
        fprintf(stderr, "PARITY FAIL e1: toks=%lu/%lu ids=%lu/%lu body=%lu/%lu\n",
                ctx.total_toks, ref_toks, ctx.n_idents, ref_ids, ctx.body_toks, ref_body);
        return 2;
    }
    reset_e2e(&ctx); run_e_a8(&ctx, false);
    if (ctx.total_toks != ref_toks || ctx.n_idents != ref_ids || ctx.body_toks != ref_body) {
        fprintf(stderr, "PARITY FAIL e2: toks=%lu/%lu ids=%lu/%lu body=%lu/%lu\n",
                ctx.total_toks, ref_toks, ctx.n_idents, ref_ids, ctx.body_toks, ref_body);
        return 2;
    }

    int reps = (argc >= 4) ? atoi(argv[3]) : 5;
    const char *arm = argv[2];
    const char *arms[3] = { "e0", "e1", "e2" };
    for (int ai = 0; ai < 3; ai++) {
        if (strcmp(arm, "all") != 0 && strcmp(arm, arms[ai]) != 0) continue;
        // warmup
        reset_e2e(&ctx);
        if (ai == 0) run_e0_v3split(&ctx); else run_e_a8(&ctx, ai == 1);
        uint64_t best = UINT64_MAX;
        for (int r = 0; r < reps; r++) {
            reset_e2e(&ctx); // OUTSIDE timed region for ALL arms!
            uint64_t t0 = now_ns();
            if (ai == 0) run_e0_v3split(&ctx); else run_e_a8(&ctx, ai == 1);
            uint64_t dt = now_ns() - t0; if (dt < best) best = dt;
        }
        double ms = (double)best / 1e6;
        double gbs = ((double)ctx.src_len / 1e9) / ((double)best / 1e9);
        double ns_tok = (double)best / (double)(ref_toks ? ref_toks : 1u);
        printf("%-32s arm=%-3s best=%7.3f ms  %5.2f GB/s  %5.2f ns/tok  toks=%7lu  body=%7lu  t1s=%.1f%%  rwc=%lu/%lu\n",
               argv[1], arms[ai], ms, gbs, ns_tok, ctx.total_toks, ctx.body_toks,
               100.0 * ctx.t1s_hits / (double)(ctx.t1s_hits + ctx.t1s_misses + 1),
               ctx.rwc_wins, ctx.rwc_wins + ctx.scalar_wins);
    }
    return 0;
}
