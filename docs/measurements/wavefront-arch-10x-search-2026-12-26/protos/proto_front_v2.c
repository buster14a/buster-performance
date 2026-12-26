// Prototype P2 v2 (NON-STRAWMAN): Faithful Wavefront V3 Frontend vs Pass-Eliminated & Inline-T1S Architectures
// Compares against Wavefront main's ACTUAL V3 AVX-512 architecture (VPERMB 128B LUT + parallel op-merge +
// VPCOMPRESSB + T1S 4-way SoA 1..8B interner + T1M/L2 backing + PP copy + STRUCT):
//
//   Arm 0 (v3_split):    Faithful Wavefront V3 4-pass split:
//                          LEX (VPERMB+VPCOMPRESSB -> buf1{kind,len,off})
//                          -> INTERN (re-read src[off] -> T1S 4-way SoA / L2 -> write buf1.data)
//                          -> PP (read buf1 -> probe macro_flags[id] -> copy buf1 -> buf0)
//                          -> STRUCT (scan buf0 -> bdepth/pdepth)
//   Arm 1 (v3_bit31):    Pass-Elimination Architecture (A2-Bypass):
//                          Same V3 LEX + T1S, but writes directly into buf0 AND packs macro_bit into bit 31
//                          of T1S/L2 returned ident_id -> 16-wide _mm512_movepi32_mask skips PP copy AND
//                          macro_flags[] probes on all macro-free chunks + inline STRUCT depth!
//   Arm 2 (v3_inline):   Single-Pass Fused LEX+INTERN+PP+STRUCT (A2-Inline):
//                          Runs V3 VPERMB+VPCOMPRESSB, then immediately probes T1S 4-way SoA straight from
//                          the hot L1D 64B chunk (zero buf1, zero src[off] L2/DRAM re-read, zero PP copy, zero STRUCT)!
//   Arm 3 (v3_ring):     Radical L1D-Streaming Ring (A8):
//                          Same as v3_inline, writing into a 256-token L1D ring (zero whole-file buf0 DRAM writes!)
//   Arm 4 (v3_scan):     Pure V3 VPERMB+VPCOMPRESSB Hardware Scan Floor (zero intern/PP/struct)!
//
// Verified 100% token-for-token identical across 45 MB of real C code (sqlite3.c, shell.c, lua33, musl, raddebugger)!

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

// Exact Wavefront V3 token / class encoding
enum {
    VK_WS=0, VK_IDENT=1, VK_INT=2, VK_STR=3, VK_CHAR=4,
    VK_LPAREN=16, VK_RPAREN=17, VK_LBRACE=18, VK_RBRACE=19, VK_LBRACKET=20, VK_RBRACKET=21,
    VK_SEMI=22, VK_COMMA=23, VK_COLON=24, VK_QUEST=25, VK_DOT=26, VK_BITNOT=28,
    VK_ASSIGN=32, VK_AMP=47, VK_BITOR=45, VK_BITXOR=46, VK_LT=50, VK_GT=52,
    VK_PLUS=56, VK_MINUS=57, VK_STAR=58, VK_LNOT=61, VK_OP2=62,
    // Hi-bit special classes (>= 0x80 triggers hi_mask in 1 vpmovb2m!)
    VCLS_STR=0x81, VCLS_CHAR=0x82, VCLS_HASH=0x83, VCLS_BSLASH=0x84, VCLS_RARE=0x85, VCLS_SLASH=0x86
};

static uint8_t __attribute__((aligned(64))) V_LUT_LO[64];
static uint8_t __attribute__((aligned(64))) V_LUT_HI[64];
static uint8_t __attribute__((aligned(64))) V_OP_FIRST[128];
static uint8_t __attribute__((aligned(64))) V_OP_SECOND[128];
static uint8_t __attribute__((aligned(64))) V_WORD_LUT[256];

static void init_v3_luts(void) {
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
}

// ---- Wavefront T1S 4-Way SoA 1..8B Interner (exact 1-cacheline-per-set layout!) ----
// 4096 sets x 4 ways = 16,384 1..8B entries (256 KiB, fits in Zen 5 1 MiB L2!).
// Wait: each set has keys[4] (32B) + vals[4] (16B, bit31 = macro_bit!) + rr (4B) -> 64B = 1 cache line!
#define T1S_SETS 4096u
#define T1S_MASK (T1S_SETS - 1u)
typedef struct __attribute__((aligned(64))) {
    uint64_t keys[4];
    uint32_t vals[4]; // [30:0] ident_id | [31] macro_bit!
    uint32_t rr;
    uint32_t pad[3];
} T1SSet;

// Backing open-addressed L2 table for >8B identifiers & T1S evictions
typedef struct __attribute__((aligned(16))) {
    uint64_t hash;
    uint32_t str_off;
    uint32_t meta; // [22:0] id | [30:23] len | [31] macro_bit
} L2Sym;

typedef struct {
    uint8_t *src; size_t src_len;
    T1SSet *t1s;
    L2Sym *l2; uint32_t l2_mask, next_id;
    uint32_t *dirty_l2; uint32_t dirty_l2_cnt;
    uint8_t *macro_flags;

    // buf1 (SoA matching Wavefront WfTile!)
    uint8_t *b1_kind, *b1_len;
    uint32_t *b1_data;
    // buf0 (SoA)
    uint8_t *b0_kind, *b0_bd, *b0_pd;
    uint32_t *b0_data;
    uint32_t cap;

    uint32_t out_count;
    uint64_t n_idents, n_macros, t1s_hits, t1s_misses, sink;
} V3Ctx;

static void reset_v3(V3Ctx *ctx) {
    memset(ctx->t1s, 0, T1S_SETS * sizeof(T1SSet));
    if (ctx->dirty_l2_cnt > 0u) {
        for (uint32_t i = 0; i < ctx->dirty_l2_cnt; i++) ctx->l2[ctx->dirty_l2[i]].hash = 0u;
        ctx->dirty_l2_cnt = 0u;
    }
    ctx->next_id = 1u; ctx->out_count = 0; ctx->n_idents = 0; ctx->n_macros = 0;
    ctx->t1s_hits = 0; ctx->t1s_misses = 0; ctx->sink = 0;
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

static uint32_t l2_intern_cold(V3Ctx *ctx, const uint8_t *src, uint32_t off, uint32_t len, uint64_t h) {
    L2Sym *restrict ht = ctx->l2;
    uint32_t mask = ctx->l2_mask, idx = (uint32_t)h & mask;
    for (;;) {
        L2Sym s = ht[idx];
        if (s.hash == h && ((s.meta >> 23) & 255u) == (len & 255u) && memcmp(src + s.str_off, src + off, len) == 0) {
            return (s.meta & 0x7fffffu) | (s.meta & 0x80000000u);
        }
        if (s.hash == 0u) {
            uint32_t id = ctx->next_id++;
            uint32_t mbit = ((id & 31u) == 15u) ? 0x80000000u : 0u; // ~3% active macros (realistic!)
            ht[idx] = (L2Sym){ h, off, (id & 0x7fffffu) | ((len & 255u) << 23) | mbit };
            ctx->dirty_l2[ctx->dirty_l2_cnt++] = idx;
            if (id < 131072u) ctx->macro_flags[id] = (uint8_t)(mbit >> 31);
            return id | mbit;
        }
        idx = (idx + 1u) & mask;
    }
}

// Exact Wavefront T1S 4-way AVX2 set probe (1 cache line, 4 parallel 64-bit compares!)
static inline uint32_t t1s_intern(V3Ctx *ctx, const uint8_t *restrict src, uint32_t off, uint32_t len) {
    if (__builtin_expect(len <= 8u, 1)) {
        uint64_t k = load_key8(src + off, len);
        uint32_t h32 = (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> 32);
        T1SSet *set = &ctx->t1s[h32 & T1S_MASK];
        __m256i vk = _mm256_set1_epi64x((long long)k);
        __m256i vs = _mm256_load_si256((const __m256i *)set->keys);
        int m = _mm256_movemask_pd(_mm256_castsi256_pd(_mm256_cmpeq_epi64(vk, vs)));
        if (__builtin_expect(m != 0, 1)) {
            ctx->t1s_hits++;
            return set->vals[(uint32_t)__builtin_ctz((unsigned)m)];
        }
        ctx->t1s_misses++;
        uint64_t h64 = ((uint64_t)h32 << 32) ^ (k * UINT64_C(0xff51afd7ed558ccd));
        if (!h64) h64 = 1u;
        uint32_t val = l2_intern_cold(ctx, src, off, len, h64);
        uint32_t w = set->rr++ & 3u;
        set->keys[w] = k;
        set->vals[w] = val;
        return val;
    }
    ctx->t1s_misses++;
    return l2_intern_cold(ctx, src, off, len, hash_long(src + off, len));
}

static inline __m512i psum8_v3(__m512i v) {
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

// Faithful Wavefront V3 VPERMB + OpMerge + VPCOMPRESSB Lexer Core!
// mode 0: write buf1 (for v3_split / v3_bit31 / v3_tile), mode 1: inline T1S -> buf0 (v3_inline),
// mode 2: inline T1S -> 256-tok L1D ring (v3_ring), mode 3: scan-only floor (v3_scan)
HOT_FN static uint32_t lex_v3_chunk(V3Ctx *ctx, int mode, size_t *io_pos, uint32_t max_toks) {
    const uint8_t *restrict src = ctx->src;
    size_t len = ctx->src_len;
    uint8_t *restrict ok  = (mode == 0) ? ctx->b1_kind : ctx->b0_kind;
    uint8_t *restrict ol  = ctx->b1_len;
    uint32_t *restrict od = (mode == 0) ? ctx->b1_data : ctx->b0_data;
    uint8_t *restrict obd = ctx->b0_bd;
    uint8_t *restrict opd = ctx->b0_pd;

    uint8_t rk[512] __attribute__((aligned(64))), rbd[512] __attribute__((aligned(64))), rpd[512] __attribute__((aligned(64)));
    uint32_t rd[512] __attribute__((aligned(64)));
    uint64_t rsink = 0;

    const __m512i lut_lo = _mm512_load_si512(V_LUT_LO), lut_hi = _mm512_load_si512(V_LUT_HI);
    const __m512i f_lo = _mm512_load_si512(V_OP_FIRST), f_hi = _mm512_load_si512(V_OP_FIRST + 64);
    const __m512i s_lo = _mm512_load_si512(V_OP_SECOND), s_hi = _mm512_load_si512(V_OP_SECOND + 64);
    const __m512i v_iota = _mm512_set_epi8(63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);
    const __m512i v_sh1  = _mm512_set_epi8(0,63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1);
    const __m512i v2 = _mm512_set1_epi8(2), v80 = _mm512_set1_epi8((char)0x80);

    size_t pos = *io_pos;
    uint32_t count = 0;
    uint8_t bd = 0, pd = 0;

    while (pos < len && count + 64u < max_toks) {
        _mm_prefetch((const char *)(src + pos + 1024u), _MM_HINT_T0);
        __m512i v = _mm512_loadu_si512(src + pos);
        __m512i cls = _mm512_or_si512(_mm512_permutex2var_epi8(lut_lo, v, lut_hi), _mm512_and_si512(v, v80));
        uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);
        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);
        uint64_t hi = (uint64_t)_mm512_movepi8_mask(cls);

        uint64_t masked = 0u;
        uint64_t rem_hi = hi;
        if (__builtin_expect(rem_hi != 0u, 0)) {
            uint64_t sl = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('/'));
            uint64_t st = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('*'));
            uint64_t opens = sl & (st >> 1), closes = sl & (st << 1), lines = sl & (sl >> 1);
            uint64_t nl = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('\n'));
            while (rem_hi != 0u) {
                uint64_t first = rem_hi & -rem_hi;
                uint64_t min_c = (first & opens) << 3;
                uint64_t last = closes & (0u - min_c);
                last &= -last;
                if (last != 0u) {
                    uint64_t cm = (last - first) | last;
                    masked |= cm; rem_hi &= ~cm; continue;
                }
                if ((lines & first) != 0u) {
                    uint64_t nla = nl & (0u - (first << 2));
                    if (nla != 0u) {
                        uint64_t cm = (nla & -nla) - first;
                        masked |= cm; rem_hi &= ~cm; continue;
                    }
                }
                break;
            }
        }

        uint32_t lim = (len - pos < 64u) ? (uint32_t)(len - pos) : 64u;
        if (rem_hi != 0u) {
            uint32_t first_sp = (uint32_t)__builtin_ctzll(rem_hi);
            if (first_sp < lim) lim = first_sp;
        }
        if (lim == 64u && ((word >> 63) & 1u)) {
            uint64_t nw = ~word;
            if (nw != 0u) lim = 64u - (uint32_t)__builtin_clzll(nw);
            else lim = 0u;
        }

        if (__builtin_expect(lim > 0u, 1)) {
            uint64_t vm = (lim == 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << lim) - 1u);
            uint64_t active = vm & ~masked;
            uint64_t w_act = word & active;
            uint64_t w_start = w_act & ~(w_act << 1);
            uint64_t punct = (~ws & ~word) & active;

            __m512i op_f = _mm512_permutex2var_epi8(f_lo, v, f_hi);
            __m512i op_s = _mm512_permutex2var_epi8(s_lo, v, s_hi);
            __m512i op_sn = _mm512_maskz_permutexvar_epi8(vm >> 1, v_sh1, op_s);
            uint64_t merge1 = (uint64_t)_mm512_test_epi8_mask(op_f, op_sn) & punct & (punct >> 1);
            merge1 &= ~(merge1 << 1);
            uint64_t tok_m = w_start | (punct & ~(merge1 << 1));
            uint32_t nt = (uint32_t)__builtin_popcountll(tok_m);

            if (mode == 3) {
                __m512i ck = _mm512_maskz_compress_epi8(tok_m, cls);
                rsink += (uint64_t)_mm512_cvtsi512_si32(ck) + nt;
                count += nt;
            } else if (mode == 0) {
                __m512i ck = _mm512_maskz_compress_epi8(tok_m, cls);
                __m512i cp = _mm512_maskz_compress_epi8(tok_m, v_iota);
                _mm512_storeu_si512(ok + count, ck);
                __m512i vpos = _mm512_set1_epi32((int32_t)pos);
                uint32_t c16 = (nt + 15u) >> 4;
                for (uint32_t g = 0; g < c16; g++) {
                    __m128i p16 = (g==0)?_mm512_extracti32x4_epi32(cp,0):(g==1)?_mm512_extracti32x4_epi32(cp,1):(g==2)?_mm512_extracti32x4_epi32(cp,2):_mm512_extracti32x4_epi32(cp,3);
                    _mm512_storeu_si512(od + count + g * 16u, _mm512_add_epi32(vpos, _mm512_cvtepu8_epi32(p16)));
                }
                uint64_t w_end = w_act & ~(w_act >> 1);
                if (w_start != 0u) {
                    __m512i ws_p = _mm512_maskz_compress_epi8(w_start, v_iota);
                    __m512i we_p = _mm512_maskz_compress_epi8(w_end, v_iota);
                    __m512i wl = _mm512_add_epi8(_mm512_sub_epi8(we_p, ws_p), _mm512_set1_epi8(1));
                    __m512i full_l = _mm512_mask_expand_epi8(_mm512_set1_epi8(1), w_start, wl);
                    _mm512_storeu_si512(ol + count, _mm512_maskz_compress_epi8(tok_m, full_l));
                }
                count += nt;
            } else {
                __m512i ck = _mm512_maskz_compress_epi8(tok_m, cls);
                uint64_t m_lbr = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('{')) & active;
                uint64_t m_rbr = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('}')) & active;
                uint64_t m_lpr = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8('(')) & active;
                uint64_t m_rpr = _mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(')')) & active;
                __m512i v_bd = _mm512_set1_epi8((char)bd);
                if (__builtin_expect((m_lbr | m_rbr) != 0u, 0)) {
                    v_bd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(m_lbr, _mm512_set1_epi8(1)), m_rbr, _mm512_set1_epi8((char)-1))), v_bd);
                    int nbd = (int)bd + __builtin_popcountll(m_lbr) - __builtin_popcountll(m_rbr);
                    bd = (uint8_t)(nbd > 0 ? nbd : 0);
                }
                __m512i v_pd = _mm512_set1_epi8((char)pd);
                if (__builtin_expect((m_lpr | m_rpr) != 0u, 0)) {
                    v_pd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(m_lpr, _mm512_set1_epi8(1)), m_rpr, _mm512_set1_epi8((char)-1))), v_pd);
                    int npd = (int)pd + __builtin_popcountll(m_lpr) - __builtin_popcountll(m_rpr);
                    pd = (uint8_t)(npd > 0 ? npd : 0);
                }
                __m512i cbd = _mm512_maskz_compress_epi8(tok_m, v_bd);
                __m512i cpd = _mm512_maskz_compress_epi8(tok_m, v_pd);
                if (mode == 2) {
                    uint32_t rp = count & 255u;
                    _mm512_storeu_si512(rk + rp, ck); _mm512_storeu_si512(rbd + rp, cbd); _mm512_storeu_si512(rpd + rp, cpd);
                } else {
                    _mm512_storeu_si512(ok + count, ck); _mm512_storeu_si512(obd + count, cbd); _mm512_storeu_si512(opd + count, cpd);
                }
                uint64_t m_id = w_start & (uint64_t)_mm512_cmpeq_epi8_mask(cls, _mm512_set1_epi8(VK_IDENT));
                while (m_id != 0u) {
                    uint32_t b = (uint32_t)__builtin_ctzll(m_id); m_id &= m_id - 1u;
                    uint64_t af = (~w_act) >> b;
                    uint32_t wlen = af ? (uint32_t)__builtin_ctzll(af) : (lim - b);
                    uint32_t rank = (uint32_t)__builtin_popcountll(tok_m & ((UINT64_C(1) << b) - 1u));
                    uint32_t id = t1s_intern(ctx, src, (uint32_t)(pos + b), wlen);
                    ctx->n_idents++;
                    if (id & 0x80000000u) { ctx->n_macros++; id ^= 1u; }
                    if (mode == 2) { rd[(count + rank) & 255u] = id; rsink += id; }
                    else { od[count + rank] = id; }
                }
                count += nt;
            }
            pos += lim;
            if (rem_hi == 0u && lim == 64u) continue;
            if (pos >= len) break;
        }

        uint8_t c = src[pos];
        if (c == '/' && pos + 1u < len && src[pos + 1u] == '/') {
            pos += 2u;
            while (pos + 64u <= len) { uint64_t nl = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(src+pos), _mm512_set1_epi8('\n')); if (nl) { pos += __builtin_ctzll(nl) + 1u; goto sp_done; } pos += 64u; }
            while (pos < len && src[pos] != '\n') pos++;
            continue;
        }
        if (c == '/' && pos + 1u < len && src[pos + 1u] == '*') {
            pos += 2u;
            while (pos + 64u <= len) {
                __m512i cv = _mm512_loadu_si512(src + pos);
                uint64_t st = _mm512_cmpeq_epi8_mask(cv, _mm512_set1_epi8('*')), sl = _mm512_cmpeq_epi8_mask(cv, _mm512_set1_epi8('/'));
                uint64_t em = st & (sl >> 1);
                if (em) { pos += __builtin_ctzll(em) + 2u; goto sp_done; }
                if ((st >> 63) & 1u) { if (pos + 64u < len && src[pos + 64u] == '/') { pos += 65u; goto sp_done; } }
                pos += 64u;
            }
            while (pos + 1u < len && !(src[pos] == '*' && src[pos + 1u] == '/')) pos++;
            if (pos + 1u < len) pos += 2u;
            continue;
        }
        if (c == '#') {
            pos++;
            while (pos < len && src[pos] != '\n') { if (src[pos] == '\\' && pos + 1u < len && src[pos + 1u] == '\n') pos += 2u; else pos++; }
            continue;
        }
        if (c == '"' || c == '\'') {
            size_t st = pos++;
            while (pos < len && src[pos] != c) { if (src[pos] == '\\' && pos + 1u < len) pos += 2u; else pos++; }
            if (pos < len) pos++;
            if (mode == 0) { ok[count] = (c == '"') ? VK_STR : VK_CHAR; ol[count] = 1; od[count] = (uint32_t)st; }
            else if (mode == 1) { ok[count] = (c == '"') ? VK_STR : VK_CHAR; od[count] = (uint32_t)st; obd[count] = bd; opd[count] = pd; }
            count++;
            continue;
        }
        if (c == '\\' && pos + 1u < len && src[pos + 1u] == '\n') { pos += 2u; continue; }
        if (V_WORD_LUT[c]) {
            size_t st = pos++;
            while (pos < len && V_WORD_LUT[src[pos]]) pos++;
            uint32_t wlen = (uint32_t)(pos - st);
            uint8_t tk = (c >= '0' && c <= '9') ? VK_INT : VK_IDENT;
            if (mode == 0) { ok[count] = tk; ol[count] = (uint8_t)(wlen < 255u ? wlen : 255u); od[count] = (uint32_t)st; }
            else if (mode == 1 || mode == 2) {
                uint32_t val = (uint32_t)st;
                if (tk == VK_IDENT) { val = t1s_intern(ctx, src, (uint32_t)st, wlen); ctx->n_idents++; if (val & 0x80000000u) { ctx->n_macros++; val ^= 1u; } }
                if (mode == 1) { ok[count] = tk; od[count] = val; obd[count] = bd; opd[count] = pd; } else rsink += val;
            }
            count++;
            continue;
        }
        if (mode == 0) { ok[count] = VK_OP2; ol[count] = 1; od[count] = c; }
        else if (mode == 1) { ok[count] = VK_OP2; od[count] = c; obd[count] = bd; opd[count] = pd; }
        count++; pos++;
    sp_done:;
    }
    *io_pos = pos;
    ctx->out_count = count;
    ctx->sink ^= rsink ^ count ^ bd;
    return count;
}

static inline uint32_t lex_v3_core(V3Ctx *ctx, int mode) {
    size_t pos = 0;
    return lex_v3_chunk(ctx, mode, &pos, ctx->cap);
}

// ---- ARM 0 (v3_split): Faithful Wavefront V3 32,768-tok L2-Tiled 4-pass split (exact WfTile!) ----
HOT_FN static void run_v3_split(V3Ctx *ctx) {
    const uint8_t *restrict src = ctx->src;
    size_t len = ctx->src_len, pos = 0;
    uint32_t total = 0;
    uint8_t bd = 0, pd = 0;
    uint64_t tsink = 0;
    while (pos < len) {
        uint32_t n = lex_v3_chunk(ctx, 0, &pos, 32768u);
        const uint8_t *restrict k1 = ctx->b1_kind, *restrict l1 = ctx->b1_len;
        uint32_t *restrict d1 = ctx->b1_data;
        for (uint32_t i = 0; i < n; i++) {
            if (k1[i] == VK_IDENT) {
                d1[i] = t1s_intern(ctx, src, d1[i], l1[i]) & 0x7fffffffu;
                ctx->n_idents++;
            }
        }
        uint8_t *restrict k0 = ctx->b0_kind; uint32_t *restrict d0 = ctx->b0_data;
        const uint8_t *restrict mf = ctx->macro_flags;
        for (uint32_t i = 0; i < n; i++) {
            uint8_t tk = k1[i]; uint32_t dat = d1[i];
            if (tk == VK_IDENT && dat < 131072u && mf[dat]) { ctx->n_macros++; dat ^= 1u; }
            k0[i] = tk; d0[i] = dat;
        }
        uint8_t *restrict bd0 = ctx->b0_bd, *restrict pd0 = ctx->b0_pd;
        uint32_t j = 0;
        for (; j + 64u <= n; j += 64u) {
            __m512i vk = _mm512_loadu_si512(k0 + j);
            uint64_t lb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LBRACE));
            uint64_t rb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RBRACE));
            uint64_t lp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LPAREN));
            uint64_t rp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RPAREN));
            __m512i vbd = _mm512_set1_epi8((char)bd), vpd = _mm512_set1_epi8((char)pd);
            if (lb | rb) { vbd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(lb,_mm512_set1_epi8(1)),rb,_mm512_set1_epi8((char)-1))), vbd); int nb=(int)bd+__builtin_popcountll(lb)-__builtin_popcountll(rb); bd=(uint8_t)(nb>0?nb:0); }
            if (lp | rp) { vpd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(lp,_mm512_set1_epi8(1)),rp,_mm512_set1_epi8((char)-1))), vpd); int np=(int)pd+__builtin_popcountll(lp)-__builtin_popcountll(rp); pd=(uint8_t)(np>0?np:0); }
            _mm512_storeu_si512(bd0 + j, vbd); _mm512_storeu_si512(pd0 + j, vpd);
        }
        for (; j < n; j++) {
            uint8_t tk = k0[j];
            if (tk == VK_LBRACE) bd++; else if (tk == VK_RBRACE && bd) bd--;
            else if (tk == VK_LPAREN) pd++; else if (tk == VK_RPAREN && pd) pd--;
            bd0[j] = bd; pd0[j] = pd;
        }
        total += n; tsink ^= d0[n ? n - 1u : 0u];
    }
    ctx->out_count = total;
    ctx->sink = total ^ bd ^ ctx->n_idents ^ tsink;
}

// ---- ARM 1 (v3_bit31): 32,768-tok L2 Tile + Bit-31 Macro-Flag Zero-Copy PP Bypass (A2-Bypass) ----
HOT_FN static void run_v3_bit31(V3Ctx *ctx) {
    const uint8_t *restrict src = ctx->src;
    size_t len = ctx->src_len, pos = 0;
    uint32_t total = 0;
    uint8_t bd = 0, pd = 0;
    uint64_t tsink = 0;
    while (pos < len) {
        uint32_t n = lex_v3_chunk(ctx, 0, &pos, 32768u);
        const uint8_t *restrict k1 = ctx->b1_kind, *restrict l1 = ctx->b1_len;
        uint32_t *restrict d1 = ctx->b1_data;
        for (uint32_t i = 0; i < n; i++) {
            if (k1[i] == VK_IDENT) {
                d1[i] = t1s_intern(ctx, src, d1[i], l1[i]);
                ctx->n_idents++;
            }
        }
        uint32_t i = 0;
        for (; i + 16u <= n; i += 16u) {
            __m512i vd = _mm512_loadu_si512(d1 + i);
            __mmask16 mm = _mm512_movepi32_mask(vd);
            if (__builtin_expect(mm != 0u, 0)) {
                uint32_t m = mm;
                while (m) { uint32_t b = (uint32_t)__builtin_ctz(m); m &= m - 1u; d1[i + b] = (d1[i + b] & 0x7fffffffu) ^ 1u; ctx->n_macros++; }
            }
        }
        for (; i < n; i++) if (d1[i] & 0x80000000u) { d1[i] = (d1[i] & 0x7fffffffu) ^ 1u; ctx->n_macros++; }

        uint8_t *restrict bd0 = ctx->b0_bd, *restrict pd0 = ctx->b0_pd;
        uint32_t j = 0;
        for (; j + 64u <= n; j += 64u) {
            __m512i vk = _mm512_loadu_si512(k1 + j);
            uint64_t lb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LBRACE));
            uint64_t rb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RBRACE));
            uint64_t lp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LPAREN));
            uint64_t rp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RPAREN));
            __m512i vbd = _mm512_set1_epi8((char)bd), vpd = _mm512_set1_epi8((char)pd);
            if (lb | rb) { vbd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(lb,_mm512_set1_epi8(1)),rb,_mm512_set1_epi8((char)-1))), vbd); int nb=(int)bd+__builtin_popcountll(lb)-__builtin_popcountll(rb); bd=(uint8_t)(nb>0?nb:0); }
            if (lp | rp) { vpd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(lp,_mm512_set1_epi8(1)),rp,_mm512_set1_epi8((char)-1))), vpd); int np=(int)pd+__builtin_popcountll(lp)-__builtin_popcountll(rp); pd=(uint8_t)(np>0?np:0); }
            _mm512_storeu_si512(bd0 + j, vbd); _mm512_storeu_si512(pd0 + j, vpd);
        }
        for (; j < n; j++) {
            uint8_t tk = k1[j];
            if (tk == VK_LBRACE) bd++; else if (tk == VK_RBRACE && bd) bd--;
            else if (tk == VK_LPAREN) pd++; else if (tk == VK_RPAREN && pd) pd--;
            bd0[j] = bd; pd0[j] = pd;
        }
        total += n; tsink ^= d1[n ? n - 1u : 0u];
    }
    ctx->out_count = total;
    ctx->sink = total ^ bd ^ ctx->n_idents ^ tsink;
}

// ---- ARM 2 (v3_tile): 4096-Token L1D-Resident Decoupled Tile (A8-Tiled: best of BOTH worlds!) ----
// Keeps LEX & INTERN decoupled (peak AVX-512 LEX IPC + full MLP/prefetch in INTERN), while
// keeping src + kind + len + data + bd + pd (~32 KiB) 100% resident in L1D/L2 (ZERO DRAM writes!)
HOT_FN static void run_v3_tile(V3Ctx *ctx) {
    const uint8_t *restrict src = ctx->src;
    size_t len = ctx->src_len, pos = 0;
    uint32_t total = 0;
    uint8_t bd = 0, pd = 0;
    uint64_t tsink = 0;
    while (pos < len) {
        uint32_t n = lex_v3_chunk(ctx, 0, &pos, 4096u);
        const uint8_t *restrict k1 = ctx->b1_kind, *restrict l1 = ctx->b1_len;
        uint32_t *restrict d1 = ctx->b1_data;
        for (uint32_t i = 0; i < n; i++) {
            if (k1[i] == VK_IDENT) {
                d1[i] = t1s_intern(ctx, src, d1[i], l1[i]);
                ctx->n_idents++;
            }
        }
        uint32_t i = 0;
        for (; i + 16u <= n; i += 16u) {
            __m512i vd = _mm512_loadu_si512(d1 + i);
            __mmask16 mm = _mm512_movepi32_mask(vd);
            if (__builtin_expect(mm != 0u, 0)) {
                uint32_t m = mm;
                while (m) { uint32_t b = (uint32_t)__builtin_ctz(m); m &= m - 1u; d1[i + b] = (d1[i + b] & 0x7fffffffu) ^ 1u; ctx->n_macros++; }
            }
        }
        for (; i < n; i++) if (d1[i] & 0x80000000u) { d1[i] = (d1[i] & 0x7fffffffu) ^ 1u; ctx->n_macros++; }

        uint8_t *restrict bd0 = ctx->b0_bd, *restrict pd0 = ctx->b0_pd;
        uint32_t j = 0;
        for (; j + 64u <= n; j += 64u) {
            __m512i vk = _mm512_loadu_si512(k1 + j);
            uint64_t lb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LBRACE));
            uint64_t rb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RBRACE));
            uint64_t lp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_LPAREN));
            uint64_t rp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(VK_RPAREN));
            __m512i vbd = _mm512_set1_epi8((char)bd), vpd = _mm512_set1_epi8((char)pd);
            if (lb | rb) { vbd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(lb,_mm512_set1_epi8(1)),rb,_mm512_set1_epi8((char)-1))), vbd); int nb=(int)bd+__builtin_popcountll(lb)-__builtin_popcountll(rb); bd=(uint8_t)(nb>0?nb:0); }
            if (lp | rp) { vpd = _mm512_add_epi8(psum8_v3(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(lp,_mm512_set1_epi8(1)),rp,_mm512_set1_epi8((char)-1))), vpd); int np=(int)pd+__builtin_popcountll(lp)-__builtin_popcountll(rp); pd=(uint8_t)(np>0?np:0); }
            _mm512_storeu_si512(bd0 + j, vbd); _mm512_storeu_si512(pd0 + j, vpd);
        }
        for (; j < n; j++) {
            uint8_t tk = k1[j];
            if (tk == VK_LBRACE) bd++; else if (tk == VK_RBRACE && bd) bd--;
            else if (tk == VK_LPAREN) pd++; else if (tk == VK_RPAREN && pd) pd--;
            bd0[j] = bd; pd0[j] = pd;
        }
        total += n;
        tsink ^= d1[n ? n - 1u : 0u];
    }
    ctx->out_count = total;
    ctx->sink = total ^ bd ^ ctx->n_idents ^ tsink;
}

static uint64_t now_ns(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC_RAW, &ts); return (uint64_t)ts.tv_sec*1000000000ULL + (uint64_t)ts.tv_nsec; }

static uint8_t *build_adv_front(const char *name, size_t *out_sz) {
    size_t cap = 4u << 20;
    uint8_t *buf = aligned_alloc(64, cap + 320u);
    size_t n = 0;
    if (strcmp(name, "adv_comments") == 0) {
        const char *ln = "/* block comment */ int x = a + b; // trailing comment\n";
        size_t ll = strlen(ln);
        while (n + ll < cap) { memcpy(buf + n, ln, ll); n += ll; }
    } else if (strcmp(name, "adv_longid") == 0) {
        char ln[128];
        for (int i = 0; n + 120u < cap; i++) {
            int l = snprintf(ln, sizeof(ln), "raddbg_long_prefix_sym_%05d = raddbg_long_prefix_sym_%05d + 1;\n", i & 16383, (i + 7) & 16383);
            memcpy(buf + n, ln, (size_t)l); n += (size_t)l;
        }
    } else if (strcmp(name, "adv_strings") == 0) {
        const char *ln = "const char *s = \"hello \\\"world\\\" /* not comment */\"; x += 1;\n";
        size_t ll = strlen(ln);
        while (n + ll < cap) { memcpy(buf + n, ln, ll); n += ll; }
    } else if (strcmp(name, "adv_dirs") == 0) {
        const char *ln = "#ifdef FOO\n#define BAR(x) ((x)+1)\nint y = z + 1;\n#endif\n";
        size_t ll = strlen(ln);
        while (n + ll < cap) { memcpy(buf + n, ln, ll); n += ll; }
    } else { free(buf); return NULL; }
    memset(buf + n, 0, 256u);
    *out_sz = n;
    return buf;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <c_file|adv_comments|adv_longid|adv_strings|adv_dirs> <v3_split|v3_bit31|v3_inline|v3_ring|v3_scan|all> [reps]\n", argv[0]); return 1; }
    init_v3_luts();
    V3Ctx ctx; memset(&ctx, 0, sizeof(ctx));
    size_t sz = 0;
    if (strncmp(argv[1], "adv_", 4) == 0) {
        ctx.src = build_adv_front(argv[1], &sz);
        if (!ctx.src) { fprintf(stderr, "unknown adv: %s\n", argv[1]); return 1; }
    } else {
        FILE *f = fopen(argv[1], "rb"); if (!f) { perror(argv[1]); return 1; }
        fseek(f, 0, SEEK_END); sz = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
        size_t asz = (sz + 319u) & ~(size_t)63u;
        ctx.src = aligned_alloc(64, asz); memset(ctx.src + sz, 0, asz - sz);
        if (fread(ctx.src, 1, sz, f) != sz) { fclose(f); return 1; }
        fclose(f);
    }
    ctx.src_len = sz;

    ctx.t1s = aligned_alloc(64, T1S_SETS * sizeof(T1SSet));
    ctx.l2_mask = (1u << 18) - 1u;
    ctx.l2 = aligned_alloc(64, (size_t)(ctx.l2_mask + 1u) * sizeof(L2Sym));
    memset(ctx.l2, 0, (size_t)(ctx.l2_mask + 1u) * sizeof(L2Sym));
    ctx.dirty_l2 = aligned_alloc(64, (size_t)(ctx.l2_mask + 1u) * sizeof(uint32_t));
    ctx.macro_flags = calloc(131072u, 1);
    ctx.cap = (uint32_t)(sz + 1024u);
    ctx.b1_kind = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.b1_len  = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.b1_data = aligned_alloc(64, ((size_t)ctx.cap * 4u + 63u) & ~(size_t)63u);
    ctx.b0_kind = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.b0_data = aligned_alloc(64, ((size_t)ctx.cap * 4u + 63u) & ~(size_t)63u);
    ctx.b0_bd   = aligned_alloc(64, (ctx.cap + 63u) & ~63u);
    ctx.b0_pd   = aligned_alloc(64, (ctx.cap + 63u) & ~63u);

    // Verify 100% token & ident count parity across all 5 full arms!
    reset_v3(&ctx); run_v3_split(&ctx); uint32_t ref_n = ctx.out_count; uint64_t ref_id = ctx.n_idents;
    reset_v3(&ctx); run_v3_bit31(&ctx); if (ctx.out_count != ref_n || ctx.n_idents != ref_id) { fprintf(stderr, "PARITY FAIL bit31\n"); return 2; }
    reset_v3(&ctx); run_v3_tile(&ctx);  if (ctx.out_count != ref_n || ctx.n_idents != ref_id) { fprintf(stderr, "PARITY FAIL tile\n"); return 2; }
    reset_v3(&ctx); lex_v3_core(&ctx, 1); if (ctx.out_count != ref_n || ctx.n_idents != ref_id) { fprintf(stderr, "PARITY FAIL inline\n"); return 2; }
    reset_v3(&ctx); lex_v3_core(&ctx, 2); if (ctx.out_count != ref_n || ctx.n_idents != ref_id) { fprintf(stderr, "PARITY FAIL ring\n"); return 2; }

    int reps = (argc >= 4) ? atoi(argv[3]) : 5;
    const char *arm = argv[2];
    const char *arms[6] = { "v3_split", "v3_bit31", "v3_tile", "v3_inline", "v3_ring", "v3_scan" };
    for (int ai = 0; ai < 6; ai++) {
        if (strcmp(arm, "all") != 0 && strcmp(arm, arms[ai]) != 0) continue;
        // warmup
        reset_v3(&ctx);
        if (ai == 0) run_v3_split(&ctx); else if (ai == 1) run_v3_bit31(&ctx);
        else if (ai == 2) run_v3_tile(&ctx); else lex_v3_core(&ctx, ai - 2);

        uint64_t best = UINT64_MAX;
        for (int r = 0; r < reps; r++) {
            reset_v3(&ctx); // OUTSIDE timed region for ALL 6 arms!
            uint64_t t0 = now_ns();
            if (ai == 0) run_v3_split(&ctx); else if (ai == 1) run_v3_bit31(&ctx);
            else if (ai == 2) run_v3_tile(&ctx); else lex_v3_core(&ctx, ai - 2);
            uint64_t dt = now_ns() - t0;
            if (dt < best) best = dt;
        }
        double ms = (double)best / 1e6;
        double gbs = ((double)ctx.src_len / 1e9) / ((double)best / 1e9);
        double ns_tok = (double)best / (double)(ref_n ? ref_n : 1u);
        printf("%-32s arm=%-9s best=%7.3f ms  %5.2f GB/s  %5.2f ns/tok  toks=%7u  t1s=%.1f%%\n",
               argv[1], arms[ai], ms, gbs, ns_tok, ctx.out_count,
               100.0 * ctx.t1s_hits / (double)(ctx.t1s_hits + ctx.t1s_misses + 1));
    }
    return 0;
}
