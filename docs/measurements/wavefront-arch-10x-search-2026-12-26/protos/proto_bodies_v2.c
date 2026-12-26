// Prototype P1 v2: Head-to-head real-corpus backend architecture benchmark on WFR1 traces
// Compares 6 fundamentally distinct single-threaded body compilation architectures on real C
// corpora (sqlite3, shell, lua33, musl1336, ctest220, raddbg, radbin, lnk) + adversarial stress suite:
//   Arm 1 (a5  - A5_COMPACT):   Ultra-compact <=8KiB L1I single-pass flat Pratt + class-byte LUTs + 16-wide enc
//   Arm 2 (a1  - A1_RWC64):     In-Register 64-Token Window Compiler (Tier 0-3: expr, ./->, [], calls, if/while/ret,
//                               nearest ZMM tree, parallel bind/member, 3-round UAC, adaptive sort16/32/64)
//   Arm 3 (a1p - A1P_CHUNK16):  Same as A1_RWC64, replacing global sort64 with 4-way parallel statement-chunked
//                               sort16x4 (eliminating cross-statement sorting!)
//   Arm 4 (a3  - A3_COL512):    L1D-Tiled 512-Token Multi-Pass Columnar Compiler (same Tier 0-3 coverage as A1,
//                               isolating ZMM register fusion vs L1D columnar pass boundaries)
//   Arm 5 (a4  - A4_STENCIL256):Oracle Corpus-Trained Top-256 Data-Driven Copy-and-Patch Direct-to-x86 Stencil Engine
//   Arm 6 (a7  - A7_SHUNT_LUT): Flat Branch-Minimized Single-Pass Table-Driven Shunting Engine (testing whether
//                               branchless per-token lowering beats Pratt or hits irreducible C token entropy)
//
// Compile-time placement control: -DPROTO_PAD_BYTES=0|528|1056|2112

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
#define COLD_FN __attribute__((noinline, cold))

// ---- WFR1 v4 file format (matching c_wavefront_base.h) ----
#define WF_MAX_PARAMS 64u
typedef struct {
    uint32_t magic, version, n_units, n_funcs, n_syms, n_structs, n_fields;
    uint32_t n_toks, n_events, n_i64s, n_f64s, n_idents, n_types;
} WfRecFileHeader;

typedef struct {
    uint32_t unit_id, ident_id, ty, aux;
    int64_t val;
    uint8_t kind, pad[3];
    uint32_t code;
} WfRecSym;

typedef struct {
    uint32_t unit_id, sid, size, align, first_field, field_count;
    uint8_t is_union, is_vector;
    uint16_t pad;
} WfRecStruct;

typedef struct {
    uint32_t ident_id, byte_off, ty;
    uint8_t bf_pos, bf_width;
    uint16_t code;
} WfRecField;

typedef struct {
    uint32_t unit_id, fn_id, ret_ty, tok_start, tok_count, ev_start, ev_count;
    uint32_t mop_count, frame_size, i64_base, f64_base;
    uint16_t nparams, nlocals;
    uint32_t flags;
    uint32_t param_ids[WF_MAX_PARAMS];
    uint32_t param_tys[WF_MAX_PARAMS];
    uint16_t param_codes[WF_MAX_PARAMS];
} WfRecFunc;

typedef struct {
    uint8_t kind, tok_len, bdepth, pdepth;
    uint32_t data;
} WfRecTok;

enum {
    TK_EOF=0, TK_IDENT=1, TK_INT=2, TK_STR=3, TK_CHAR=4, TK_INT64=5, TK_FLOAT=6, TK_SPELL=7,
    TK_LPAREN=16, TK_RPAREN=17, TK_LBRACE=18, TK_RBRACE=19, TK_LBRACKET=20, TK_RBRACKET=21,
    TK_SEMI=22, TK_COMMA=23, TK_COLON=24, TK_QUESTION=25, TK_DOT=26, TK_ARROW=27, TK_BITNOT=28,
    TK_ASSIGN=32, TK_ADD_ASSIGN=33, TK_SUB_ASSIGN=34, TK_MUL_ASSIGN=35, TK_DIV_ASSIGN=36,
    TK_MOD_ASSIGN=37, TK_AND_ASSIGN=38, TK_OR_ASSIGN=39, TK_XOR_ASSIGN=40, TK_SHL_ASSIGN=41,
    TK_SHR_ASSIGN=42, TK_LOR=43, TK_LAND=44, TK_BITOR=45, TK_BITXOR=46, TK_AMP=47,
    TK_EQ=48, TK_NE=49, TK_LT=50, TK_LE=51, TK_GT=52, TK_GE=53, TK_SHL=54, TK_SHR=55,
    TK_PLUS=56, TK_MINUS=57, TK_STAR=58, TK_SLASH=59, TK_PERCENT=60, TK_LNOT=61, TK_DEC=62, TK_INC=63,
    TK_KW_BASE=64, TK_KW_VOID=65, TK_KW_CHAR=66, TK_KW_SHORT=67, TK_KW_INT=68, TK_KW_LONG=69,
    TK_KW_UNSIGNED=70, TK_KW_SIGNED=71, TK_KW_STRUCT=72, TK_KW_UNION=73, TK_KW_ENUM=74,
    TK_KW_TYPEDEF=75, TK_KW_STATIC=76, TK_KW_EXTERN=77, TK_KW_CONST=78, TK_KW_VOLATILE=79,
    TK_KW_INLINE=80, TK_KW_RESTRICT=81, TK_KW_RETURN=82, TK_KW_IF=83, TK_KW_ELSE=84,
    TK_KW_WHILE=85, TK_KW_FOR=86, TK_KW_DO=87, TK_KW_BREAK=88, TK_KW_CONTINUE=89,
    TK_KW_SWITCH=90, TK_KW_CASE=91, TK_KW_DEFAULT=92, TK_KW_SIZEOF=93, TK_KW_GOTO=94,
    TK_KW_BOOL=95, TK_KW_FLOAT=96, TK_KW_DOUBLE=97,
};

// c-semantics-bytes.md 6-bit class byte
enum {
    CLS_BOOL=0, CLS_I8=1, CLS_U8=3, CLS_I16=4, CLS_U16=5,
    CLS_I32=8, CLS_U32=9, CLS_I64=16, CLS_U64=17,
    CLS_F32=32, CLS_F64=40, CLS_PTR=56, CLS_STRUCT=59, CLS_VOID=61, CLS_POISON=63
};

// Compact 8-byte MicroOp (same 8-byte layout as Wavefront WfMopOp)
enum {
    MOP_NOP=0, MOP_MOV_RI32=1, MOP_MOV_RR=2, MOP_LOAD_DISP=3, MOP_STORE_DISP=4,
    MOP_ADD_RR=5, MOP_SUB_RR=6, MOP_IMUL_RR=7, MOP_AND_RR=8, MOP_OR_RR=9, MOP_XOR_RR=10,
    MOP_SHL_RR=11, MOP_SAR_RR=12, MOP_SHR_RR=13, MOP_CMP_RR=14, MOP_SETCC=15,
    MOP_ADD_RI=16, MOP_SUB_RI=17, MOP_CMP_RI=18, MOP_LEA_DISP=19,
    MOP_NEG=20, MOP_NOT=21, MOP_LNOT=22, MOP_MOVSX=23, MOP_MOVZX=24,
    MOP_JMP=25, MOP_JCC=26, MOP_LABEL=27, MOP_CALL=28, MOP_RET=29,
    MOP_DIV_RR=30, MOP_MOD_RR=31
};

static inline uint64_t mop_pack(uint32_t op, uint32_t sz, uint32_t dst, uint32_t src, uint32_t aux, int32_t imm) {
    return (uint64_t)((op & 63u) | ((sz & 3u) << 6) | ((dst & 15u) << 8) | ((src & 15u) << 12) | ((aux & 15u) << 16))
         | ((uint64_t)(uint32_t)imm << 32);
}

// 8-byte binding: [3:0]reg | [4]lval | [5]imm | [6]typedef | [7]func | [15:8]cls | [31:16]sid | [63:32]disp
typedef uint64_t ProtoBind;

static inline uint8_t wf_ty_to_cls(uint32_t ty) {
    if ((ty & 0x70u) != 0u) return CLS_PTR;
    if ((ty & 0x80u) != 0u) return CLS_STRUCT;
    if ((ty & 0x08u) != 0u) return ((ty & 3u) <= 2u) ? CLS_F32 : CLS_F64;
    static const uint8_t map[8] = { CLS_I8, CLS_I16, CLS_I32, CLS_I64, CLS_U8, CLS_U16, CLS_U32, CLS_U64 };
    return map[((ty >> 2) & 1u) << 2 | (ty & 3u)];
}

typedef struct __attribute__((aligned(16))) {
    uint32_t key;
    uint16_t field_sid;
    uint8_t cls;
    uint8_t flags;
    int32_t byte_off;
    uint32_t pad;
} MemberEntry;

#define MEMB_L1_SIZE 4096u
#define MEMB_L1_MASK (MEMB_L1_SIZE - 1u)

typedef struct {
    uint32_t key;
    uint16_t field_sid;
    uint8_t cls;
    uint8_t flags;
    int32_t byte_off;
} MemberBacking;

typedef struct {
    uint32_t n_funcs, n_toks, max_idents;
    uint8_t *tok_kind;
    uint32_t *tok_data;
    uint32_t *fn_start;
    uint32_t *fn_count;
    uint16_t *fn_nparams;
    uint32_t (*fn_param_ids)[WF_MAX_PARAMS];
    uint8_t (*fn_param_cls)[WF_MAX_PARAMS];
    uint16_t (*fn_param_sid)[WF_MAX_PARAMS];

    ProtoBind *binds;
    ProtoBind *base_binds;
    MemberEntry member_l1[MEMB_L1_SIZE];
    MemberBacking *member_ht;
    uint32_t member_ht_mask;

    uint64_t *mops;
    uint32_t mop_cap, mop_count;
    uint8_t *text;
    uint32_t text_cap, text_used;
    uint32_t label_id;

    uint64_t fast_toks, fallback_toks;
    uint64_t windows_run, nearest_iters, chunk16_wins, fullsort_wins;
    uint64_t stencil_hits, stencil_misses;
} ProtoCtx;

// ---- Shared static LUTs (64-byte aligned) ----
static const uint8_t __attribute__((aligned(64))) LUT_PROMOTE[64] = {
    8,8,8,8,8,8,8,8,  8,9,10,11,12,13,14,15,
    16,17,18,19,20,21,22,23, 24,25,26,27,28,29,30,31,
    32,33,34,35,36,37,38,39, 40,41,42,43,44,45,46,47,
    48,49,50,51,52,53,54,55, 56,57,58,59,60,61,62,63
};

static const uint8_t __attribute__((aligned(64))) LUT_CLS_SZ[64] = {
    0,0,0,0,1,1,0,0,  2,2,2,2,2,2,2,2,
    3,3,3,3,3,3,3,3,  3,3,3,3,3,3,3,3,
    2,2,2,2,2,2,2,2,  3,3,3,3,3,3,3,3,
    3,3,3,3,3,3,3,3,  3,3,3,3,3,3,3,3
};

static uint8_t __attribute__((aligned(64))) LUT_PREC[128];
// Role bits: 0x01=ATOM, 0x02=BINOP, 0x04=UNARY_CAP, 0x08=RASSOC, 0x10=FENCE, 0x20=HARD, 0x40=POSTFIX, 0x80=CMP
static uint8_t __attribute__((aligned(64))) LUT_ROLE[128];
static uint8_t __attribute__((aligned(64))) LUT_MOP[128];

static const uint8_t __attribute__((aligned(64))) ENC_LEN[64] = {
    0, 7, 3, 7, 7, 3, 3, 4, 3, 3, 3, 3, 3, 3, 3, 4,
    7, 7, 7, 7, 3, 3, 4, 4, 4, 5, 6, 0, 5, 1, 3, 3
};
static const uint8_t __attribute__((aligned(64))) ENC_OP0[64] = {
    0x90, 0xC7, 0x89, 0x8B, 0x89, 0x01, 0x29, 0xAF, 0x21, 0x09, 0x31, 0xD3, 0xD3, 0xD3, 0x39, 0x94,
    0x81, 0x81, 0x81, 0x8D, 0xF7, 0xF7, 0x85, 0x63, 0xB6, 0xE9, 0x84, 0x90, 0xE8, 0xC3, 0xF7, 0xF7
};

static void init_luts(void) {
    memset(LUT_PREC, 0, sizeof(LUT_PREC));
    memset(LUT_ROLE, 0, sizeof(LUT_ROLE));
    memset(LUT_MOP, 0, sizeof(LUT_MOP));

    uint8_t atoms[] = { TK_IDENT, TK_INT, TK_STR, TK_CHAR, TK_INT64, TK_SPELL, TK_KW_BREAK, TK_KW_CONTINUE };
    for (size_t i = 0; i < sizeof(atoms); i++) { LUT_PREC[atoms[i]] = 255; LUT_ROLE[atoms[i]] = 0x01; }

    uint8_t fences[] = { TK_EOF, TK_SEMI, TK_LBRACE, TK_RBRACE, TK_KW_ELSE };
    for (size_t i = 0; i < sizeof(fences); i++) { LUT_PREC[fences[i]] = 0; LUT_ROLE[fences[i]] = 0x10; }

    LUT_PREC[TK_COMMA] = 2; LUT_ROLE[TK_COMMA] = 0x02;
    for (int k = TK_ASSIGN; k <= TK_SHR_ASSIGN; k++) { LUT_PREC[k] = 3; LUT_ROLE[k] = 0x02 | 0x08; }
    LUT_PREC[TK_LOR] = 4; LUT_ROLE[TK_LOR] = 0x02;
    LUT_PREC[TK_LAND] = 5; LUT_ROLE[TK_LAND] = 0x02;
    LUT_PREC[TK_BITOR] = 6; LUT_ROLE[TK_BITOR] = 0x02;
    LUT_PREC[TK_BITXOR] = 7; LUT_ROLE[TK_BITXOR] = 0x02;
    LUT_PREC[TK_AMP] = 8; LUT_ROLE[TK_AMP] = 0x02 | 0x04;
    LUT_PREC[TK_EQ] = 9; LUT_PREC[TK_NE] = 9;
    LUT_ROLE[TK_EQ] = 0x02 | 0x80; LUT_ROLE[TK_NE] = 0x02 | 0x80;
    for (int k = TK_LT; k <= TK_GE; k++) { LUT_PREC[k] = 10; LUT_ROLE[k] = 0x02 | 0x80; }
    LUT_PREC[TK_SHL] = 11; LUT_PREC[TK_SHR] = 11; LUT_ROLE[TK_SHL] = 0x02; LUT_ROLE[TK_SHR] = 0x02;
    LUT_PREC[TK_PLUS] = 12; LUT_PREC[TK_MINUS] = 12;
    LUT_ROLE[TK_PLUS] = 0x02 | 0x04; LUT_ROLE[TK_MINUS] = 0x02 | 0x04;
    LUT_PREC[TK_STAR] = 13; LUT_PREC[TK_SLASH] = 13; LUT_PREC[TK_PERCENT] = 13;
    LUT_ROLE[TK_STAR] = 0x02 | 0x04; LUT_ROLE[TK_SLASH] = 0x02; LUT_ROLE[TK_PERCENT] = 0x02;

    // Pure unary prefix / postfix ++/--
    LUT_PREC[TK_LNOT] = 14; LUT_ROLE[TK_LNOT] = 0x04 | 0x08;
    LUT_PREC[TK_BITNOT] = 14; LUT_ROLE[TK_BITNOT] = 0x04 | 0x08;
    LUT_PREC[TK_INC] = 14; LUT_ROLE[TK_INC] = 0x04 | 0x08 | 0x40;
    LUT_PREC[TK_DEC] = 14; LUT_ROLE[TK_DEC] = 0x04 | 0x08 | 0x40;

    // Postfix member, subscript, call-open
    LUT_PREC[TK_DOT] = 15; LUT_ROLE[TK_DOT] = 0x02 | 0x40;
    LUT_PREC[TK_ARROW] = 15; LUT_ROLE[TK_ARROW] = 0x02 | 0x40;
    LUT_PREC[TK_LBRACKET] = 15; LUT_ROLE[TK_LBRACKET] = 0x02 | 0x40;

    // Control prefix keywords handled inside RWC64 windows!
    LUT_PREC[TK_KW_RETURN] = 1; LUT_ROLE[TK_KW_RETURN] = 0x04 | 0x08;
    LUT_PREC[TK_KW_IF]     = 1; LUT_ROLE[TK_KW_IF]     = 0x04 | 0x08;
    LUT_PREC[TK_KW_WHILE]  = 1; LUT_ROLE[TK_KW_WHILE]  = 0x04 | 0x08;

    // Hard tokens requiring scalar fallback: decl type keywords, for/do/switch/case/default/sizeof/goto, float, ?:
    for (int k = TK_KW_BASE; k < 128; k++) {
        if (k != TK_KW_RETURN && k != TK_KW_IF && k != TK_KW_ELSE && k != TK_KW_WHILE &&
            k != TK_KW_BREAK && k != TK_KW_CONTINUE) {
            LUT_ROLE[k] |= 0x20;
        }
    }
    LUT_ROLE[TK_FLOAT] |= 0x20;
    LUT_ROLE[TK_QUESTION] |= 0x20;
    LUT_ROLE[TK_COLON] |= 0x20;

    // 128-entry MOP opcode table
    LUT_MOP[TK_PLUS] = MOP_ADD_RR; LUT_MOP[TK_MINUS] = MOP_SUB_RR;
    LUT_MOP[TK_STAR] = MOP_IMUL_RR; LUT_MOP[TK_SLASH] = MOP_DIV_RR; LUT_MOP[TK_PERCENT] = MOP_MOD_RR;
    LUT_MOP[TK_AMP] = MOP_AND_RR; LUT_MOP[TK_BITOR] = MOP_OR_RR; LUT_MOP[TK_BITXOR] = MOP_XOR_RR;
    LUT_MOP[TK_LAND] = MOP_AND_RR; LUT_MOP[TK_LOR] = MOP_OR_RR;
    LUT_MOP[TK_SHL] = MOP_SHL_RR; LUT_MOP[TK_SHR] = MOP_SAR_RR;
    for (int k = TK_EQ; k <= TK_GE; k++) LUT_MOP[k] = MOP_CMP_RR;
    for (int k = TK_ASSIGN; k <= TK_SHR_ASSIGN; k++) LUT_MOP[k] = MOP_STORE_DISP;
    LUT_MOP[TK_LNOT] = MOP_LNOT; LUT_MOP[TK_BITNOT] = MOP_NOT;
    LUT_MOP[TK_INC] = MOP_ADD_RI; LUT_MOP[TK_DEC] = MOP_SUB_RI;
    LUT_MOP[TK_DOT] = MOP_LOAD_DISP; LUT_MOP[TK_ARROW] = MOP_LOAD_DISP;
    LUT_MOP[TK_LBRACKET] = MOP_ADD_RR;
    LUT_MOP[TK_LPAREN] = MOP_CALL;
    LUT_MOP[TK_COMMA] = MOP_MOV_RR;
    LUT_MOP[TK_KW_RETURN] = MOP_RET;
    LUT_MOP[TK_KW_IF] = MOP_JCC;
    LUT_MOP[TK_KW_WHILE] = MOP_JCC;
    LUT_MOP[TK_KW_BREAK] = MOP_JMP;
    LUT_MOP[TK_KW_CONTINUE] = MOP_JMP;
}

static inline MemberEntry member_lookup(ProtoCtx *ctx, uint32_t sid, uint32_t fid) {
    uint32_t key = (sid << 17) | (fid & 0x1ffffu);
    uint32_t slot = ((sid * 2654435761u) ^ (fid * 40503u)) & MEMB_L1_MASK;
    MemberEntry e = ctx->member_l1[slot];
    if (__builtin_expect(e.key == key, 1)) return e;
    uint32_t idx = ((sid * 2654435761u) ^ (fid * 2246822519u)) & ctx->member_ht_mask;
    while (ctx->member_ht[idx].key != 0u) {
        if (ctx->member_ht[idx].key == key) {
            e.key = key; e.field_sid = ctx->member_ht[idx].field_sid;
            e.cls = ctx->member_ht[idx].cls; e.flags = ctx->member_ht[idx].flags;
            e.byte_off = ctx->member_ht[idx].byte_off;
            ctx->member_l1[slot] = e;
            return e;
        }
        idx = (idx + 1u) & ctx->member_ht_mask;
    }
    e.key = key; e.field_sid = 0; e.cls = CLS_I32; e.flags = 0; e.byte_off = 0;
    return e;
}

// ---- Shared 16-wide AVX-512 MicroOp -> x86-64 Encoder (Wavefront wf_encode_flush style) ----
HOT_FN static void encode_mops_avx512(ProtoCtx *ctx) {
    uint32_t total = ctx->mop_count;
    if (total == 0u) return;
    const uint64_t *restrict mops = ctx->mops;
    const __m512i v_len_lut = _mm512_load_si512(ENC_LEN);
    const __m512i v_op_lut  = _mm512_load_si512(ENC_OP0);
    const __m512i v_and63   = _mm512_set1_epi32(63);
    const __m512i v_and15   = _mm512_set1_epi32(15);
    const __m512i v_and7    = _mm512_set1_epi32(7);
    const __m512i v_and3    = _mm512_set1_epi32(3);
    const __m512i v_rex_base = _mm512_set1_epi32(0x40);
    const __m512i v_modrm_r = _mm512_set1_epi32(0xC0);

    uint32_t out_pos = ctx->text_used;
    if (out_pos + total * 8u + 128u > ctx->text_cap) out_pos = 0;
    uint8_t *restrict dst = ctx->text + out_pos;

    uint32_t i = 0;
    for (; i + 16u <= total; i += 16u) {
        __m512i m0 = _mm512_loadu_si512(mops + i);
        __m512i m1 = _mm512_loadu_si512(mops + i + 8);
        const __m512i idx_lo = _mm512_set_epi32(30,28,26,24,22,20,18,16,14,12,10,8,6,4,2,0);
        const __m512i idx_hi = _mm512_set_epi32(31,29,27,25,23,21,19,17,15,13,11,9,7,5,3,1);
        __m512i lo = _mm512_permutex2var_epi32(m0, idx_lo, m1);
        __m512i hi = _mm512_permutex2var_epi32(m0, idx_hi, m1);

        __m512i vop  = _mm512_and_si512(lo, v_and63);
        __m512i vsz  = _mm512_and_si512(_mm512_srli_epi32(lo, 6), v_and3);
        __m512i vdst = _mm512_and_si512(_mm512_srli_epi32(lo, 8), v_and15);
        __m512i vsrc = _mm512_and_si512(_mm512_srli_epi32(lo, 12), v_and15);

        __m512i vlen = _mm512_cvtepu8_epi32(_mm512_cvtepi32_epi8(_mm512_permutexvar_epi8(vop, v_len_lut)));
        __m512i vopc = _mm512_cvtepu8_epi32(_mm512_cvtepi32_epi8(_mm512_permutexvar_epi8(vop, v_op_lut)));

        __m512i vrex = _mm512_or_si512(v_rex_base,
                       _mm512_or_si512(_mm512_slli_epi32(_mm512_cmpeq_epi32_mask(vsz, v_and3) ? _mm512_set1_epi32(1) : _mm512_setzero_si512(), 3),
                       _mm512_or_si512(_mm512_slli_epi32(_mm512_srli_epi32(vdst, 3), 2), _mm512_srli_epi32(vsrc, 3))));
        __m512i vmod = _mm512_or_si512(v_modrm_r,
                       _mm512_or_si512(_mm512_slli_epi32(_mm512_and_si512(vdst, v_and7), 3), _mm512_and_si512(vsrc, v_and7)));

        __m512i head = _mm512_or_si512(vrex, _mm512_or_si512(_mm512_slli_epi32(vopc, 8), _mm512_slli_epi32(vmod, 16)));
        __m512i pkt_lo = _mm512_or_si512(head, _mm512_slli_epi32(hi, 24));
        __m512i pkt_hi = _mm512_srli_epi32(hi, 8);

        uint32_t lens[16] __attribute__((aligned(64)));
        uint32_t plo[16] __attribute__((aligned(64)));
        uint32_t phi[16] __attribute__((aligned(64)));
        _mm512_store_si512(lens, vlen);
        _mm512_store_si512(plo, pkt_lo);
        _mm512_store_si512(phi, pkt_hi);

        for (uint32_t k = 0; k < 16u; k++) {
            uint64_t pkt = (uint64_t)plo[k] | ((uint64_t)phi[k] << 32);
            memcpy(dst, &pkt, 8);
            dst += lens[k];
        }
    }
    for (; i < total; i++) {
        uint64_t m = mops[i];
        uint32_t op = (uint32_t)(m & 63u);
        uint32_t len = ENC_LEN[op];
        uint64_t pkt = 0x48u | ((uint64_t)ENC_OP0[op] << 8) | ((uint64_t)0xC0u << 16) | ((m >> 32) << 24);
        memcpy(dst, &pkt, 8);
        dst += len;
    }
    ctx->text_used = (uint32_t)(dst - ctx->text);
    ctx->mop_count = 0;
}

static inline uint8_t uac_scalar(uint8_t a, uint8_t b) {
    uint8_t p = LUT_PROMOTE[a & 63u], q = LUT_PROMOTE[b & 63u];
    uint8_t either = p | q;
    uint8_t same = ((p ^ q) & 0x38u) == 0u;
    uint8_t mx = p > q ? p : q;
    return (same ? either : mx) | (either & 4u);
}

// ---- ARM 1 (A5_COMPACT): Ultra-Compact <=8KiB L1I Single-Pass Flat Scalar Pratt ----
typedef struct {
    uint8_t reg, flags, cls, pad;
    uint16_t sid;
    int32_t disp;
} SVal;

static const uint8_t SREG[16] = { 0, 1, 2, 8, 9, 10, 11, 3, 12, 13, 14, 15, 6, 7, 0, 1 };

HOT_FN static uint32_t eval_expr_compact(ProtoCtx *ctx, const uint8_t *restrict kinds, const uint32_t *restrict datas,
                                         uint32_t p, uint32_t end, uint8_t dst_reg, SVal *out_val) {
    SVal vstk[64];
    uint32_t ostk[64];
    uint32_t vsp = 0, osp = 0, pdepth = 0;
    uint64_t *restrict mops = ctx->mops;
    uint32_t mc = ctx->mop_count;
    const ProtoBind *restrict binds = ctx->binds;
    SVal vtop = { dst_reg, 2, CLS_I32, 0, 0, 0 };

    for (;;) {
        while (p < end) {
            uint8_t k = kinds[p];
            if (k == TK_LPAREN) {
                if (p + 2u < end && ((kinds[p + 1u] >= TK_KW_BASE && kinds[p + 1u] <= TK_KW_DOUBLE) ||
                    (kinds[p + 1u] == TK_IDENT && ((binds[datas[p + 1u]] >> 6) & 1u)))) {
                    uint8_t ccls = CLS_I32;
                    uint32_t q = p + 1u;
                    while (q < end && kinds[q] != TK_RPAREN) { if (kinds[q] == TK_STAR) ccls = CLS_PTR; q++; }
                    if (q < end) {
                        if (osp < 63u) ostk[osp++] = (pdepth << 16) | (14u << 8) | 0x80u | ccls;
                        p = q + 1u;
                        continue;
                    }
                }
                pdepth++; p++; continue;
            }
            if (k == TK_MINUS || k == TK_PLUS || k == TK_STAR || k == TK_AMP || k == TK_LNOT ||
                k == TK_BITNOT || k == TK_INC || k == TK_DEC) {
                if (osp < 63u) ostk[osp++] = (pdepth << 16) | (14u << 8) | 0x100u | k;
                p++; continue;
            }
            if (k == TK_KW_SIZEOF) {
                p++;
                if (p < end && kinds[p] == TK_LPAREN) {
                    int pd = 0;
                    do { if (kinds[p] == TK_LPAREN) pd++; else if (kinds[p] == TK_RPAREN) pd--; p++; } while (p < end && pd > 0);
                } else if (p < end) p++;
                vtop = (SVal){ dst_reg, 2, CLS_U64, 0, 0, 8 };
                goto have_atom;
            }
            break;
        }
        if (p >= end) break;
        {
            uint8_t k = kinds[p];
            if (k == TK_IDENT) {
                ProtoBind bv = binds[datas[p]];
                vtop.reg = (uint8_t)(bv & 15u);
                vtop.flags = (uint8_t)((bv >> 4) & 3u);
                vtop.cls = (uint8_t)((bv >> 8) & 63u);
                vtop.sid = (uint16_t)((bv >> 16) & 0xffffu);
                vtop.disp = (int32_t)(bv >> 32);
                p++;
            } else if (k == TK_INT || k == TK_CHAR || k == TK_INT64 || k == TK_FLOAT || k == TK_STR || k == TK_SPELL) {
                vtop = (SVal){ dst_reg, 2, (k == TK_STR ? CLS_PTR : (k == TK_INT64 ? CLS_I64 : CLS_I32)), 0, 0, (int32_t)datas[p] };
                p++;
            } else {
                goto finish;
            }
        }
    have_atom:
        while (p < end) {
            uint8_t pk = kinds[p];
            if (pk == TK_LPAREN) {
                p++;
                uint32_t argi = 0;
                static const uint8_t ARG_REGS[6] = { 7, 6, 2, 1, 8, 9 };
                while (p < end && kinds[p] != TK_RPAREN) {
                    SVal av;
                    ctx->mop_count = mc;
                    if (__builtin_expect(mc >= ctx->mop_cap - 128u, 0)) { encode_mops_avx512(ctx); mc = ctx->mop_count; }
                    uint32_t np = eval_expr_compact(ctx, kinds, datas, p, end, ARG_REGS[argi < 6 ? argi : 0], &av);
                    mc = ctx->mop_count;
                    if (np == p) { p++; continue; }
                    p = np;
                    if (av.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, LUT_CLS_SZ[av.cls], ARG_REGS[argi < 6 ? argi : 0], 0, 0, av.disp);
                    else if (av.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, LUT_CLS_SZ[av.cls], ARG_REGS[argi < 6 ? argi : 0], av.reg, 0, av.disp);
                    argi++;
                    if (p < end && kinds[p] == TK_COMMA) p++;
                }
                if (p < end && kinds[p] == TK_RPAREN) p++;
                mops[mc++] = mop_pack(MOP_CALL, 3, 0, 0, argi, vtop.disp);
                vtop = (SVal){ 0, 0, CLS_I32, 0, 0, 0 };
                continue;
            }
            if ((pk == TK_ARROW || pk == TK_DOT) && p + 1u < end) {
                MemberEntry me = member_lookup(ctx, vtop.sid, datas[p + 1u]);
                uint8_t sv = SREG[(dst_reg + vsp) & 15u];
                if (pk == TK_ARROW && (vtop.flags & 1u) != 0u) {
                    mops[mc++] = mop_pack(MOP_LOAD_DISP, 3, sv, vtop.reg, 0, vtop.disp);
                    vtop.reg = sv; vtop.disp = me.byte_off;
                } else {
                    vtop.disp += me.byte_off;
                }
                vtop.flags = 1u; vtop.cls = me.cls; vtop.sid = me.field_sid;
                p += 2u;
                continue;
            }
            if (pk == TK_LBRACKET) {
                uint8_t sv = SREG[(dst_reg + vsp) & 15u];
                if (vtop.flags & 1u) {
                    mops[mc++] = mop_pack(MOP_LOAD_DISP, 3, sv, vtop.reg, 0, vtop.disp);
                    vtop.reg = sv; vtop.flags = 0; vtop.disp = 0;
                }
                p++;
                SVal idxv;
                ctx->mop_count = mc;
                uint32_t np = eval_expr_compact(ctx, kinds, datas, p, end, SREG[(dst_reg + vsp + 1u) & 15u], &idxv);
                mc = ctx->mop_count;
                if (np == p && p < end && kinds[p] != TK_RBRACKET) np++;
                p = np;
                if (p < end && kinds[p] == TK_RBRACKET) p++;
                uint8_t ireg = SREG[(dst_reg + vsp + 1u) & 15u];
                if (idxv.flags & 2u) vtop.disp += idxv.disp * 4;
                else {
                    if (idxv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, 2, ireg, idxv.reg, 0, idxv.disp);
                    mops[mc++] = mop_pack(MOP_ADD_RR, 3, vtop.reg, ireg, 0, 0);
                }
                vtop.flags = 1u; vtop.cls = CLS_I32;
                continue;
            }
            if (pk == TK_INC || pk == TK_DEC) {
                uint8_t sv = SREG[(dst_reg + vsp) & 15u];
                if (vtop.flags & 1u) {
                    mops[mc++] = mop_pack(MOP_LOAD_DISP, LUT_CLS_SZ[vtop.cls], sv, vtop.reg, 0, vtop.disp);
                    mops[mc++] = mop_pack(pk == TK_INC ? MOP_ADD_RI : MOP_SUB_RI, LUT_CLS_SZ[vtop.cls], sv, sv, 0, 1);
                    mops[mc++] = mop_pack(MOP_STORE_DISP, LUT_CLS_SZ[vtop.cls], sv, vtop.reg, 0, vtop.disp);
                }
                vtop.reg = sv; vtop.flags = 0; vtop.disp = 0;
                p++; continue;
            }
            break;
        }
        while (p < end && kinds[p] == TK_RPAREN && pdepth > 0) { pdepth--; p++; }

        uint32_t push_op = 0;
        if (p < end) {
            uint8_t ik = kinds[p];
            uint8_t role = LUT_ROLE[ik & 127u];
            if ((role & 0x02u) != 0u && ik != TK_LBRACKET && !(ik == TK_COMMA && pdepth == 0)) {
                uint32_t prec = LUT_PREC[ik & 127u];
                uint32_t rassoc = (role & 0x08u) ? 1u : 0u;
                push_op = (pdepth << 16) | (prec << 8) | (rassoc << 7) | ik;
                p++;
            }
        }

        uint32_t thresh = (push_op & 0xffff00u) + ((push_op & 0x80u) ? 1u : 0u);
        while (osp > 0 && (ostk[osp - 1u] & 0xffff00u) >= thresh) {
            uint32_t op = ostk[--osp];
            uint8_t treg = SREG[(dst_reg + (vsp > 0 ? vsp - 1u : 0u)) & 15u];
            if (op & 0x100u) {
                uint8_t uk = (uint8_t)(op & 63u);
                uint32_t sz = LUT_CLS_SZ[vtop.cls];
                if (uk == TK_AMP && (vtop.flags & 1u)) {
                    mops[mc++] = mop_pack(MOP_LEA_DISP, 3, treg, vtop.reg, 0, vtop.disp);
                    vtop = (SVal){ treg, 0, CLS_PTR, 0, vtop.sid, 0 };
                } else if (uk == TK_STAR) {
                    if (vtop.flags & 1u) { mops[mc++] = mop_pack(MOP_LOAD_DISP, 3, treg, vtop.reg, 0, vtop.disp); vtop.reg = treg; vtop.disp = 0; }
                    vtop.flags = 1u; vtop.cls = CLS_I32;
                } else {
                    if (vtop.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, treg, vtop.reg, 0, vtop.disp);
                    else if (vtop.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, sz, treg, 0, 0, vtop.disp);
                    else treg = vtop.reg;
                    mops[mc++] = mop_pack(uk == TK_MINUS ? MOP_NEG : (uk == TK_BITNOT ? MOP_NOT : MOP_LNOT), sz, treg, treg, 0, 0);
                    vtop = (SVal){ treg, 0, uk == TK_LNOT ? CLS_I32 : vtop.cls, 0, 0, 0 };
                }
            } else if (op & 0x80u) {
                vtop.cls = (uint8_t)(op & 63u);
            } else if (vsp > 0) {
                SVal lv = vstk[--vsp], rv = vtop;
                uint8_t bk = (uint8_t)(op & 63u);
                if (bk >= TK_ASSIGN && bk <= TK_SHR_ASSIGN) {
                    uint32_t sz = LUT_CLS_SZ[lv.cls];
                    uint8_t sreg = (rv.flags == 0u) ? rv.reg : treg;
                    if (rv.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, sz, sreg, 0, 0, rv.disp);
                    else if (rv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, sreg, rv.reg, 0, rv.disp);
                    if (bk != TK_ASSIGN) {
                        uint8_t lreg = SREG[(dst_reg + vsp + 1u) & 15u];
                        if (lv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, lreg, lv.reg, 0, lv.disp);
                        else lreg = lv.reg;
                        mops[mc++] = mop_pack(MOP_ADD_RR, sz, lreg, sreg, 0, 0);
                        sreg = lreg;
                    }
                    if (lv.flags & 1u) mops[mc++] = mop_pack(MOP_STORE_DISP, sz, sreg, lv.reg, 0, lv.disp);
                    else if (lv.reg != sreg) mops[mc++] = mop_pack(MOP_MOV_RR, sz, lv.reg, sreg, 0, 0);
                    vtop = (SVal){ sreg, 0, lv.cls, 0, lv.sid, 0 };
                } else {
                    uint8_t rcls = uac_scalar(lv.cls, rv.cls);
                    uint32_t sz = LUT_CLS_SZ[rcls];
                    uint8_t lreg = treg;
                    if (lv.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, sz, lreg, 0, 0, lv.disp);
                    else if (lv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, lreg, lv.reg, 0, lv.disp);
                    else lreg = lv.reg;
                    uint8_t mop_op = LUT_MOP[bk & 127u];
                    if (rv.flags & 2u) {
                        uint8_t iop = (bk == TK_PLUS) ? MOP_ADD_RI : ((bk == TK_MINUS) ? MOP_SUB_RI : MOP_CMP_RI);
                        mops[mc++] = mop_pack(iop, sz, lreg, 0, 0, rv.disp);
                    } else {
                        uint8_t rreg = SREG[(dst_reg + vsp + 1u) & 15u];
                        if (rv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, rreg, rv.reg, 0, rv.disp);
                        else rreg = rv.reg;
                        mops[mc++] = mop_pack(mop_op ? mop_op : MOP_ADD_RR, sz, lreg, rreg, 0, 0);
                    }
                    if (LUT_ROLE[bk] & 0x80u) {
                        mops[mc++] = mop_pack(MOP_SETCC, 2, lreg, 0, bk - TK_EQ, 0);
                        rcls = CLS_I32;
                    }
                    vtop = (SVal){ lreg, 0, rcls, 0, lv.sid, 0 };
                }
            }
        }
        if (push_op == 0) break;
        if (vsp < 63u && osp < 63u) { vstk[vsp++] = vtop; ostk[osp++] = push_op & ~0x80u; }
        if (__builtin_expect(mc >= ctx->mop_cap - 64u, 0)) { ctx->mop_count = mc; encode_mops_avx512(ctx); mc = ctx->mop_count; }
    }
finish:
    ctx->mop_count = mc;
    *out_val = vtop;
    return p;
}

HOT_FN static uint32_t lower_stmt_scalar(ProtoCtx *ctx, const uint8_t *restrict kinds, const uint32_t *restrict datas,
                                         uint32_t p, uint32_t end) {
    if (__builtin_expect(ctx->mop_count >= ctx->mop_cap - 256u, 0)) encode_mops_avx512(ctx);
    uint8_t k = kinds[p];
    if (k == TK_LBRACE || k == TK_RBRACE || k == TK_SEMI || k == TK_KW_ELSE || k == TK_KW_DO) return p + 1u;
    if (k == TK_KW_BREAK || k == TK_KW_CONTINUE) {
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_JMP, 2, 0, 0, 0, 0);
        return (p + 1u < end && kinds[p + 1u] == TK_SEMI) ? p + 2u : p + 1u;
    }
    if (k == TK_KW_RETURN) {
        p++;
        if (p < end && kinds[p] != TK_SEMI) {
            SVal rv; p = eval_expr_compact(ctx, kinds, datas, p, end, 0, &rv);
            if (rv.flags & 2u) ctx->mops[ctx->mop_count++] = mop_pack(MOP_MOV_RI32, LUT_CLS_SZ[rv.cls], 0, 0, 0, rv.disp);
            else if (rv.flags & 1u) ctx->mops[ctx->mop_count++] = mop_pack(MOP_LOAD_DISP, LUT_CLS_SZ[rv.cls], 0, rv.reg, 0, rv.disp);
            else if (rv.reg != 0) ctx->mops[ctx->mop_count++] = mop_pack(MOP_MOV_RR, LUT_CLS_SZ[rv.cls], 0, rv.reg, 0, 0);
        }
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_RET, 2, 0, 0, 0, 0);
        return (p < end && kinds[p] == TK_SEMI) ? p + 1u : p;
    }
    if (k == TK_KW_IF || k == TK_KW_WHILE) {
        p++;
        if (p < end && kinds[p] == TK_LPAREN) p++;
        SVal cv; p = eval_expr_compact(ctx, kinds, datas, p, end, 0, &cv);
        if (p < end && kinds[p] == TK_RPAREN) p++;
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_JCC, 2, 0, 0, 0, (int32_t)(++ctx->label_id));
        return p;
    }
    if (k == TK_KW_FOR) {
        p++;
        if (p < end && kinds[p] == TK_LPAREN) p++;
        SVal v;
        // Honest 3-clause for(init; cond; step) lowering!
        if (p < end && kinds[p] != TK_SEMI) p = lower_stmt_scalar(ctx, kinds, datas, p, end);
        else if (p < end) p++;
        if (p < end && kinds[p] != TK_SEMI) p = eval_expr_compact(ctx, kinds, datas, p, end, 0, &v);
        if (p < end && kinds[p] == TK_SEMI) p++;
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_JCC, 2, 0, 0, 0, (int32_t)(++ctx->label_id));
        if (p < end && kinds[p] != TK_RPAREN) p = eval_expr_compact(ctx, kinds, datas, p, end, 0, &v);
        if (p < end && kinds[p] == TK_RPAREN) p++;
        return p;
    }
    if (k == TK_KW_SWITCH) {
        p++;
        if (p < end && kinds[p] == TK_LPAREN) p++;
        SVal sv; p = eval_expr_compact(ctx, kinds, datas, p, end, 0, &sv);
        if (p < end && kinds[p] == TK_RPAREN) p++;
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_JMP, 2, 0, 0, 0, (int32_t)(++ctx->label_id));
        return p;
    }
    if (k == TK_KW_CASE || k == TK_KW_DEFAULT) {
        while (p < end && kinds[p] != TK_COLON) p++;
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_LABEL, 0, 0, 0, 0, (int32_t)(++ctx->label_id));
        return p < end ? p + 1u : p;
    }
    if (k == TK_KW_GOTO) {
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_JMP, 2, 0, 0, 0, 0);
        while (p < end && kinds[p] != TK_SEMI) p++;
        return p < end ? p + 1u : p;
    }
    if (k == TK_IDENT && p + 1u < end && kinds[p + 1u] == TK_COLON) {
        ctx->mops[ctx->mop_count++] = mop_pack(MOP_LABEL, 0, 0, 0, 0, (int32_t)datas[p]);
        return p + 2u;
    }
    bool is_decl = (k >= TK_KW_BASE && k <= TK_KW_DOUBLE) || (k == TK_IDENT && ((ctx->binds[datas[p]] >> 6) & 1u));
    if (is_decl) {
        uint8_t dcls = (k == TK_KW_LONG) ? CLS_I64 : CLS_I32;
        uint32_t q = p + 1u;
        while (q < end && kinds[q] != TK_SEMI) {
            if (kinds[q] == TK_STAR) dcls = CLS_PTR;
            else if (kinds[q] == TK_IDENT && q + 1u < end && (kinds[q + 1u] == TK_ASSIGN || kinds[q + 1u] == TK_SEMI || kinds[q + 1u] == TK_COMMA)) {
                uint32_t id = datas[q];
                ctx->binds[id] = (uint64_t)(5u | 0x10u | ((uint32_t)dcls << 8)) | ((uint64_t)(uint32_t)(-8 * (int32_t)(id & 31u)) << 32);
                if (kinds[q + 1u] == TK_ASSIGN) {
                    SVal iv; q = eval_expr_compact(ctx, kinds, datas, q + 2u, end, 0, &iv);
                    ctx->mops[ctx->mop_count++] = mop_pack(MOP_STORE_DISP, LUT_CLS_SZ[dcls], iv.reg, 5, 0, -8 * (int32_t)(id & 31u));
                    continue;
                }
            }
            q++;
        }
        return q < end ? q + 1u : q;
    }
    SVal ev;
    uint32_t np = eval_expr_compact(ctx, kinds, datas, p, end, 0, &ev);
    if (np == p) np = p + 1u;
    if (np < end && kinds[np] == TK_SEMI) np++;
    return np;
}

static inline void bind_fn_params(ProtoCtx *ctx, uint32_t fi) {
    uint32_t np = ctx->fn_nparams[fi];
    for (uint32_t i = 0; i < np && i < WF_MAX_PARAMS; i++) {
        uint32_t id = ctx->fn_param_ids[fi][i];
        if (id < ctx->max_idents)
            ctx->binds[id] = (uint64_t)(5u | 0x10u | ((uint32_t)ctx->fn_param_cls[fi][i] << 8) | ((uint32_t)ctx->fn_param_sid[fi][i] << 16))
                           | ((uint64_t)(uint32_t)(-8 * (int32_t)(i + 1u)) << 32);
    }
}

HOT_FN static void run_a5_compact(ProtoCtx *ctx) {
    ctx->mop_count = 0; ctx->text_used = 0; ctx->fast_toks = 0; ctx->fallback_toks = 0;
    for (uint32_t fi = 0; fi < ctx->n_funcs; fi++) {
        bind_fn_params(ctx, fi);
        uint32_t p = ctx->fn_start[fi], e = p + ctx->fn_count[fi];
        while (p < e) {
            if (__builtin_expect(ctx->mop_count >= ctx->mop_cap - 128u, 0)) encode_mops_avx512(ctx);
            p = lower_stmt_scalar(ctx, ctx->tok_kind, ctx->tok_data, p, e);
        }
        ctx->fast_toks += ctx->fn_count[fi];
    }
    encode_mops_avx512(ctx);
}

// ---- AVX-512 Primitives for A1_RWC64, A1P_CHUNK16, and A3_COL512 ----
static inline __m512i prefix_sum_epi8(__m512i v) {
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

static inline __m512i sort16_u32(__m512i v) {
    #define CMPEX(V, P, M) do { __m512i p_ = _mm512_permutexvar_epi32((P), (V)); (V) = _mm512_mask_mov_epi32(_mm512_min_epu32((V), p_), (M), _mm512_max_epu32((V), p_)); } while(0)
    const __m512i p1 = _mm512_set_epi32(14,15,12,13,10,11,8,9,6,7,4,5,2,3,0,1);
    const __m512i p2 = _mm512_set_epi32(13,12,15,14,9,8,11,10,5,4,7,6,1,0,3,2);
    const __m512i p4 = _mm512_set_epi32(11,10,9,8,15,14,13,12,3,2,1,0,7,6,5,4);
    const __m512i p8 = _mm512_set_epi32(7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8);
    CMPEX(v, p1, 0x6666);
    CMPEX(v, p2, 0x3C3C); CMPEX(v, p1, 0x5A5A);
    CMPEX(v, p4, 0x0FF0); CMPEX(v, p2, 0x33CC); CMPEX(v, p1, 0x55AA);
    CMPEX(v, p8, 0xFF00); CMPEX(v, p4, 0xF0F0); CMPEX(v, p2, 0xCCCC); CMPEX(v, p1, 0xAAAA);
    #undef CMPEX
    return v;
}

// 4-WAY PARALLEL 16-lane bitonic sort (interleaved for maximum Zen 5 4-pipe ILP!)
static inline void sort16x4_u32(__m512i *a, __m512i *b, __m512i *c, __m512i *d) {
    #define CMP4(P, M) do { \
        __m512i pa_ = _mm512_permutexvar_epi32((P), *a), pb_ = _mm512_permutexvar_epi32((P), *b); \
        __m512i pc_ = _mm512_permutexvar_epi32((P), *c), pd_ = _mm512_permutexvar_epi32((P), *d); \
        *a = _mm512_mask_mov_epi32(_mm512_min_epu32(*a, pa_), (M), _mm512_max_epu32(*a, pa_)); \
        *b = _mm512_mask_mov_epi32(_mm512_min_epu32(*b, pb_), (M), _mm512_max_epu32(*b, pb_)); \
        *c = _mm512_mask_mov_epi32(_mm512_min_epu32(*c, pc_), (M), _mm512_max_epu32(*c, pc_)); \
        *d = _mm512_mask_mov_epi32(_mm512_min_epu32(*d, pd_), (M), _mm512_max_epu32(*d, pd_)); \
    } while(0)
    const __m512i p1 = _mm512_set_epi32(14,15,12,13,10,11,8,9,6,7,4,5,2,3,0,1);
    const __m512i p2 = _mm512_set_epi32(13,12,15,14,9,8,11,10,5,4,7,6,1,0,3,2);
    const __m512i p4 = _mm512_set_epi32(11,10,9,8,15,14,13,12,3,2,1,0,7,6,5,4);
    const __m512i p8 = _mm512_set_epi32(7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8);
    CMP4(p1, 0x6666);
    CMP4(p2, 0x3C3C); CMP4(p1, 0x5A5A);
    CMP4(p4, 0x0FF0); CMP4(p2, 0x33CC); CMP4(p1, 0x55AA);
    CMP4(p8, 0xFF00); CMP4(p4, 0xF0F0); CMP4(p2, 0xCCCC); CMP4(p1, 0xAAAA);
    #undef CMP4
}

static inline void bitonic_merge16(__m512i *a, __m512i *b) {
    __m512i lo = _mm512_min_epu32(*a, *b), hi = _mm512_max_epu32(*a, *b);
    const __m512i p8 = _mm512_set_epi32(7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8);
    const __m512i p4 = _mm512_set_epi32(11,10,9,8,15,14,13,12,3,2,1,0,7,6,5,4);
    const __m512i p2 = _mm512_set_epi32(13,12,15,14,9,8,11,10,5,4,7,6,1,0,3,2);
    const __m512i p1 = _mm512_set_epi32(14,15,12,13,10,11,8,9,6,7,4,5,2,3,0,1);
    #define STEP(V, P, M) do { __m512i p_ = _mm512_permutexvar_epi32((P), (V)); (V) = _mm512_mask_mov_epi32(_mm512_min_epu32((V), p_), (M), _mm512_max_epu32((V), p_)); } while(0)
    STEP(lo, p8, 0xFF00); STEP(hi, p8, 0xFF00);
    STEP(lo, p4, 0xF0F0); STEP(hi, p4, 0xF0F0);
    STEP(lo, p2, 0xCCCC); STEP(hi, p2, 0xCCCC);
    STEP(lo, p1, 0xAAAA); STEP(hi, p1, 0xAAAA);
    #undef STEP
    *a = lo; *b = hi;
}

static inline void sort32_u32(__m512i *v0, __m512i *v1) {
    const __m512i rev = _mm512_set_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
    __m512i a = sort16_u32(*v0);
    __m512i b = _mm512_permutexvar_epi32(rev, sort16_u32(*v1));
    bitonic_merge16(&a, &b);
    *v0 = a; *v1 = b;
}

static inline void sort64_u32(__m512i *v0, __m512i *v1, __m512i *v2, __m512i *v3) {
    const __m512i rev = _mm512_set_epi32(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15);
    sort32_u32(v0, v1);
    sort32_u32(v2, v3);
    __m512i r2 = _mm512_permutexvar_epi32(rev, *v3);
    __m512i r3 = _mm512_permutexvar_epi32(rev, *v2);
    __m512i a0 = _mm512_min_epu32(*v0, r2), b0 = _mm512_max_epu32(*v0, r2);
    __m512i a1 = _mm512_min_epu32(*v1, r3), b1 = _mm512_max_epu32(*v1, r3);
    __m512i lo0 = _mm512_min_epu32(a0, a1), hi0 = _mm512_max_epu32(a0, a1);
    __m512i lo1 = _mm512_min_epu32(b0, b1), hi1 = _mm512_max_epu32(b0, b1);
    const __m512i p8 = _mm512_set_epi32(7,6,5,4,3,2,1,0,15,14,13,12,11,10,9,8);
    const __m512i p4 = _mm512_set_epi32(11,10,9,8,15,14,13,12,3,2,1,0,7,6,5,4);
    const __m512i p2 = _mm512_set_epi32(13,12,15,14,9,8,11,10,5,4,7,6,1,0,3,2);
    const __m512i p1 = _mm512_set_epi32(14,15,12,13,10,11,8,9,6,7,4,5,2,3,0,1);
    #define STEP4(P, M) do { \
        __m512i t_; \
        t_ = _mm512_permutexvar_epi32((P), lo0); lo0 = _mm512_mask_mov_epi32(_mm512_min_epu32(lo0, t_), (M), _mm512_max_epu32(lo0, t_)); \
        t_ = _mm512_permutexvar_epi32((P), hi0); hi0 = _mm512_mask_mov_epi32(_mm512_min_epu32(hi0, t_), (M), _mm512_max_epu32(hi0, t_)); \
        t_ = _mm512_permutexvar_epi32((P), lo1); lo1 = _mm512_mask_mov_epi32(_mm512_min_epu32(lo1, t_), (M), _mm512_max_epu32(lo1, t_)); \
        t_ = _mm512_permutexvar_epi32((P), hi1); hi1 = _mm512_mask_mov_epi32(_mm512_min_epu32(hi1, t_), (M), _mm512_max_epu32(hi1, t_)); \
    } while(0)
    STEP4(p8, 0xFF00); STEP4(p4, 0xF0F0); STEP4(p2, 0xCCCC); STEP4(p1, 0xAAAA);
    #undef STEP4
    *v0 = lo0; *v1 = hi0; *v2 = lo1; *v3 = hi1;
}

// ---- ARM 2 (A1_RWC64) & ARM 3 (A1P_CHUNK16): Full Tier 0-3 In-Register 64-Token Window Compiler ----
// Handles: exprs, ./->, a[i], fn(args), if(cond), while(cond), else, return, break, continue, {}, ;
HOT_FN static void compile_rwc64_full(ProtoCtx *ctx, const uint8_t *restrict kinds, const uint32_t *restrict datas,
                                      uint32_t base, uint32_t wlen, bool use_chunk16) {
    const __m512i v_iota = _mm512_set_epi8(63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);
    const __m512i v_rev = _mm512_set_epi8(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63);
    const __m512i prec_lo = _mm512_load_si512(LUT_PREC), prec_hi = _mm512_load_si512(LUT_PREC + 64);
    const __m512i role_lo = _mm512_load_si512(LUT_ROLE), role_hi = _mm512_load_si512(LUT_ROLE + 64);
    const __m512i mop_lo  = _mm512_load_si512(LUT_MOP),  mop_hi  = _mm512_load_si512(LUT_MOP + 64);
    const __m512i lut_prom = _mm512_load_si512(LUT_PROMOTE);
    const __m512i lut_sz   = _mm512_load_si512(LUT_CLS_SZ);

    __mmask64 m_valid = (wlen >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << wlen) - 1u);
    __m512i vk = _mm512_maskz_loadu_epi8(m_valid, kinds + base);
    __m512i vrole = _mm512_permutex2var_epi8(role_lo, vk, role_hi);
    __m512i vprec = _mm512_permutex2var_epi8(prec_lo, vk, prec_hi);

    // 1. Call '(' and '[' detection + exact paren/bracket depth (single prefix sum!)
    __mmask64 m_lp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_LPAREN)) & m_valid;
    __mmask64 m_rp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_RPAREN)) & m_valid;
    __mmask64 m_lb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_LBRACKET)) & m_valid;
    __mmask64 m_rb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_RBRACKET)) & m_valid;
    __mmask64 m_id = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_IDENT)) & m_valid;
    __mmask64 m_ifw = (_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_KW_IF)) |
                       _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_KW_WHILE))) & m_valid;

    // Call '(' immediately follows IDENT or ')' or ']'
    __mmask64 m_call_lp = m_lp & ((m_id | m_rp | m_rb) << 1);
    __mmask64 m_call0   = m_call_lp & (m_rp >> 1); // 0-arg call fn()
    __mmask64 m_call_bin = m_call_lp & ~m_call0;
    __mmask64 m_grp_lp  = m_lp & ~m_call_lp;

    // Group '(' raises depth AT '('; call '(' and '[' stay at outer depth and raise depth at lane+1!
    __mmask64 m_d_up_here = m_grp_lp;
    __mmask64 m_d_up_next = (m_call_lp | m_lb) << 1;
    __mmask64 m_d_dn_here = m_rp | m_rb;
    // Note: if lane has both d_up_next and d_dn_here (e.g. fn() where ')' is at call_lp+1), delta cancels to 0!
    __m512i pd_d = _mm512_maskz_mov_epi8(m_d_up_here, _mm512_set1_epi8(16));
    pd_d = _mm512_mask_add_epi8(pd_d, m_d_up_next, pd_d, _mm512_set1_epi8(16));
    pd_d = _mm512_mask_sub_epi8(pd_d, m_d_dn_here, pd_d, _mm512_set1_epi8(16));
    __m512i vpd = prefix_sum_epi8(pd_d);

    // Detect closing ')' of if(...)/while(...) at vpd==0 -> becomes a statement FENCE so cond never bleeds into body!
    __mmask64 m_rp_zero = m_rp & _mm512_cmpeq_epi8_mask(vpd, _mm512_setzero_si512());
    __mmask64 m_cond_rp = 0u;
    if (m_ifw != 0u) {
        // Track whether depth-0 -> depth-16 transition was opened by if/while
        __mmask64 m_if_lp = m_grp_lp & (m_ifw << 1);
        // Any ')' returning to depth 0 where nearest preceding depth-0 open was m_if_lp
        __m512i v_if_tag = _mm512_maskz_mov_epi8(m_if_lp, _mm512_set1_epi8(1));
        v_if_tag = _mm512_mask_mov_epi8(v_if_tag, m_rp_zero, _mm512_set1_epi8((char)-1));
        // Simple exact scan over the ~1..3 if/while in a 64-tok window:
        uint64_t t_if = m_if_lp;
        while (t_if != 0u) {
            uint32_t lp_lane = (uint32_t)__builtin_ctzll(t_if);
            t_if &= t_if - 1u;
            uint64_t after = m_rp_zero & (~UINT64_C(0) << (lp_lane + 1u));
            if (after != 0u) m_cond_rp |= (UINT64_C(1) << __builtin_ctzll(after));
        }
        (void)v_if_tag;
    }

    // 2. Role masks & unary/postfix disambiguation (zero branches!)
    __mmask64 m_atom = _mm512_test_epi8_mask(vrole, _mm512_set1_epi8(0x01)) & m_valid;
    __mmask64 m_bin  = (_mm512_test_epi8_mask(vrole, _mm512_set1_epi8(0x02)) & m_valid) | m_call_bin;
    __mmask64 m_uncap = _mm512_test_epi8_mask(vrole, _mm512_set1_epi8(0x04)) & m_valid;
    __mmask64 m_fence = (_mm512_test_epi8_mask(vrole, _mm512_set1_epi8(0x10)) | m_cond_rp | ~m_valid);

    // Handle bare `return;` (TK_KW_RETURN followed by ';') as an atom emitting MOP_RET
    __mmask64 m_ret = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_KW_RETURN)) & m_valid;
    __mmask64 m_semi = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_SEMI)) & m_valid;
    __mmask64 m_ret0 = m_ret & (m_semi >> 1);
    m_atom |= m_ret0;
    m_uncap &= ~m_ret0;

    // Postfix ++/-- and 0-arg call fn() bind immediately to preceding value (left-unary/postfix, prec 15)
    __mmask64 m_val_end = m_atom | m_rp | m_rb;
    __mmask64 m_incdec = (_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_INC)) |
                          _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_DEC))) & m_valid;
    __mmask64 m_post = (m_incdec & (m_val_end << 1)) | m_call0;
    __mmask64 m_unary = (m_uncap & ~m_post) & ~(m_val_end << 1);
    // Pure unary tokens (!, ~, if, while, return) are always unary even if after ')'
    __mmask64 m_pure_u = m_uncap & ~(_mm512_test_epi8_mask(vrole, _mm512_set1_epi8(0x02)) & m_valid) & ~m_post;
    m_unary |= m_pure_u;
    m_bin &= ~(m_unary | m_post);
    __mmask64 m_ops = m_bin | m_unary | m_post;
    __mmask64 m_rassoc = ((_mm512_test_epi8_mask(vrole, _mm512_set1_epi8(0x08)) & m_ops) | m_unary) & ~m_post;

    // 3. Binding key: depth*16 + prec (unary = 14 except if/while/ret = 1; call/post = 15; atom = 255; fence = 0)
    __m512i vop_p = vprec;
    __mmask64 m_hi_u = m_unary & ~(m_ifw | m_ret);
    vop_p = _mm512_mask_mov_epi8(vop_p, m_hi_u, _mm512_set1_epi8(14));
    vop_p = _mm512_mask_mov_epi8(vop_p, m_call_lp | m_post, _mm512_set1_epi8(15));
    __m512i vkey = _mm512_maskz_add_epi8(m_ops, vpd, vop_p);
    vkey = _mm512_mask_mov_epi8(vkey, m_atom, _mm512_set1_epi8((char)255));
    __mmask64 m_act = m_atom | m_ops | m_fence;

    // 4. Nearest weaker operator in ZMM (converges in ~1.0 iter avg on real C!)
    __m512i act_pos = _mm512_maskz_compress_epi8(m_act, v_iota);
    uint64_t m_act_no0 = m_act & (m_act - 1u);
    __m512i vL = _mm512_mask_expand_epi8(_mm512_set1_epi8(63), m_act_no0, act_pos);
    __m512i rev_pos = _mm512_permutexvar_epi8(v_rev, v_iota);
    uint64_t r_act = __builtin_bitreverse64(m_act);
    __m512i r_comp = _mm512_maskz_compress_epi8(r_act, rev_pos);
    __m512i vR = _mm512_permutexvar_epi8(v_rev, _mm512_mask_expand_epi8(_mm512_set1_epi8(63), r_act & (r_act - 1u), r_comp));

    __m512i vleft = vL, vright = vR;
    __m512i vk_left = _mm512_permutexvar_epi8(vleft, vkey);
    __m512i vk_right = _mm512_permutexvar_epi8(vright, vkey);
    __mmask64 m_node = m_atom | m_ops;
    __mmask64 m_lassoc = m_node & ~m_rassoc;

    uint32_t iters = 0;
    for (;;) {
        __m512i kL = _mm512_permutexvar_epi8(vL, vkey);
        __m512i kR = _mm512_permutexvar_epi8(vR, vkey);
        __mmask64 skL = (_mm512_cmpgt_epu8_mask(kL, vkey) | _mm512_mask_cmpeq_epu8_mask(m_lassoc, kL, vkey)) & m_node;
        __mmask64 skR = (_mm512_cmpgt_epu8_mask(kR, vkey) | _mm512_mask_cmpeq_epu8_mask(m_rassoc, kR, vkey)) & m_node;
        if ((skL | skR) == 0u) break;
        __mmask64 updL = skL & _mm512_cmplt_epu8_mask(kL, vk_left);
        __mmask64 updR = skR & _mm512_cmple_epu8_mask(kR, vk_right);
        vleft = _mm512_mask_mov_epi8(vleft, updL, vL); vk_left = _mm512_mask_mov_epi8(vk_left, updL, kL);
        vright = _mm512_mask_mov_epi8(vright, updR, vR); vk_right = _mm512_mask_mov_epi8(vk_right, updR, kR);
        vL = _mm512_mask_permutexvar_epi8(vL, skL, vL, vL);
        vR = _mm512_mask_permutexvar_epi8(vR, skR, vR, vR);
        if (__builtin_expect(++iters >= 8u, 0)) break;
    }
    ctx->nearest_iters += iters;
    ctx->windows_run++;

    // 5. Parallel Leaf Binding & Member Lookup (100% independent loads -> full Zen 5 MLP!)
    uint8_t cls_arr[64] __attribute__((aligned(64)));
    uint8_t reg_arr[64] __attribute__((aligned(64)));
    uint8_t flg_arr[64] __attribute__((aligned(64)));
    uint16_t sid_arr[64] __attribute__((aligned(64)));
    int32_t disp_arr[64] __attribute__((aligned(64)));

    _mm512_store_si512(cls_arr, _mm512_set1_epi8(CLS_I32));
    _mm512_store_si512(reg_arr, _mm512_setzero_si512());
    _mm512_store_si512(flg_arr, _mm512_maskz_mov_epi8(m_atom, _mm512_set1_epi8(2)));
    _mm512_store_si512(disp_arr + 0, _mm512_loadu_si512(datas + base + 0));
    _mm512_store_si512(disp_arr + 16, _mm512_loadu_si512(datas + base + 16));
    _mm512_store_si512(disp_arr + 32, _mm512_loadu_si512(datas + base + 32));
    _mm512_store_si512(disp_arr + 48, _mm512_loadu_si512(datas + base + 48));

    __mmask64 m_memop = (_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_ARROW)) |
                         _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_DOT))) & m_valid;
    uint64_t m_var_id = m_id & ~(m_memop << 1);
    const ProtoBind *restrict binds = ctx->binds;
    while (m_var_id != 0u) {
        uint32_t lane = (uint32_t)__builtin_ctzll(m_var_id);
        m_var_id &= m_var_id - 1u;
        ProtoBind bv = binds[(uint32_t)disp_arr[lane]];
        reg_arr[lane] = (uint8_t)(bv & 15u);
        flg_arr[lane] = (uint8_t)((bv >> 4) & 3u);
        cls_arr[lane] = (uint8_t)((bv >> 8) & 63u);
        sid_arr[lane] = (uint16_t)((bv >> 16) & 0xffffu);
        disp_arr[lane] = (int32_t)(bv >> 32);
    }

    if (m_memop != 0u) {
        uint8_t left_arr[64] __attribute__((aligned(64)));
        _mm512_store_si512(left_arr, vleft);
        uint64_t mm = m_memop;
        while (mm != 0u) {
            uint32_t lane = (uint32_t)__builtin_ctzll(mm);
            mm &= mm - 1u;
            uint32_t ll = left_arr[lane];
            MemberEntry me = member_lookup(ctx, sid_arr[ll], (uint32_t)disp_arr[lane + 1u]);
            cls_arr[lane] = me.cls; sid_arr[lane] = me.field_sid;
            reg_arr[lane] = reg_arr[ll]; flg_arr[lane] = 1u;
            disp_arr[lane] = me.byte_off + (kinds[base + lane] == TK_DOT ? disp_arr[ll] : 0);
        }
    }

    // 6. Bottom-Up C17 Class-Byte Typing in ZMM (5-insn UAC, 3 rounds)
    __m512i vcls = _mm512_load_si512(cls_arr);
    __mmask64 m_assign = (_mm512_cmpge_epu8_mask(vk, _mm512_set1_epi8(TK_ASSIGN)) &
                          _mm512_cmple_epu8_mask(vk, _mm512_set1_epi8(TK_SHR_ASSIGN))) & m_ops;
    __mmask64 m_cmp = _mm512_test_epi8_mask(vrole, _mm512_set1_epi8((char)0x80)) & m_ops;
    __mmask64 m_arith = m_bin & ~m_assign & ~m_cmp & ~m_memop & ~m_call_lp & ~m_lb;
    for (int r = 0; r < 3; r++) {
        __m512i cl = _mm512_permutexvar_epi8(vleft, vcls);
        __m512i cr = _mm512_permutexvar_epi8(vright, vcls);
        __m512i p = _mm512_permutexvar_epi8(cl, lut_prom);
        __m512i q = _mm512_permutexvar_epi8(cr, lut_prom);
        __m512i either = _mm512_or_si512(p, q);
        __mmask64 same = _mm512_testn_epi8_mask(_mm512_xor_si512(p, q), _mm512_set1_epi8(0x38));
        __m512i uac = _mm512_or_si512(_mm512_mask_mov_epi8(_mm512_max_epu8(p, q), same, either),
                                      _mm512_and_si512(either, _mm512_set1_epi8(4)));
        vcls = _mm512_mask_mov_epi8(vcls, m_arith, uac);
        vcls = _mm512_mask_mov_epi8(vcls, m_assign | m_call_lp | m_post, cl);
        vcls = _mm512_mask_mov_epi8(vcls, m_cmp | m_lb, _mm512_set1_epi8(CLS_I32));
        vcls = _mm512_mask_mov_epi8(vcls, m_unary, cr);
    }

    // Fold simple `x = expr` LHS leaf directly into the `=` STORE_DISP lane (eliminates bogus LHS load!)
    __mmask64 m_pure_eq = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_ASSIGN)) & m_ops;
    __mmask64 m_drop_lhs = 0u;
    if (m_pure_eq != 0u) {
        uint8_t la[64] __attribute__((aligned(64)));
        _mm512_store_si512(la, vleft);
        uint64_t meq = m_pure_eq;
        while (meq != 0u) {
            uint32_t eq = (uint32_t)__builtin_ctzll(meq); meq &= meq - 1u;
            uint32_t ll = la[eq];
            if ((m_atom >> ll) & 1u) {
                reg_arr[eq] = reg_arr[ll];
                disp_arr[eq] = disp_arr[ll];
                m_drop_lhs |= (UINT64_C(1) << ll);
            }
        }
    }

    // 7. In-Register RPN Postorder Permutation
    __mmask64 m_emit = m_node & ~(m_memop << 1) & ~m_drop_lhs;
    uint32_t n_emit = (uint32_t)__builtin_popcountll(m_emit);
    if (n_emit == 0u) return;

    __m512i e_lane = _mm512_maskz_compress_epi8(m_emit, v_iota);
    __m512i e_R    = _mm512_maskz_compress_epi8(m_emit, vR);
    __m512i e_invk = _mm512_sub_epi8(_mm512_set1_epi8((char)255), _mm512_maskz_compress_epi8(m_emit, vkey));
    __m512i e_invl = _mm512_sub_epi8(_mm512_set1_epi8(63), e_lane);

    __m512i sk0, sk1, sk2, sk3;
    #define PACK16(DST, IDX) do { \
        __m128i rl_ = _mm512_extracti32x4_epi32(e_R, (IDX)); \
        __m128i ik_ = _mm512_extracti32x4_epi32(e_invk, (IDX)); \
        __m128i il_ = _mm512_extracti32x4_epi32(e_invl, (IDX)); \
        __m128i ln_ = _mm512_extracti32x4_epi32(e_lane, (IDX)); \
        __m512i t_ = _mm512_slli_epi32(_mm512_cvtepu8_epi32(rl_), 22); \
        t_ = _mm512_or_si512(t_, _mm512_slli_epi32(_mm512_cvtepu8_epi32(ik_), 14)); \
        t_ = _mm512_or_si512(t_, _mm512_slli_epi32(_mm512_cvtepu8_epi32(il_), 8)); \
        t_ = _mm512_or_si512(t_, _mm512_cvtepu8_epi32(ln_)); \
        uint32_t base_k_ = (IDX) * 16u; \
        __mmask16 mv_ = (n_emit >= base_k_ + 16u) ? 0xFFFFu : (n_emit > base_k_ ? (uint16_t)((1u << (n_emit - base_k_)) - 1u) : 0u); \
        (DST) = _mm512_mask_mov_epi32(_mm512_set1_epi32(-1), mv_, t_); \
    } while(0)

    if (n_emit <= 16u) {
        PACK16(sk0, 0);
        sk0 = sort16_u32(sk0);
        sk1 = sk2 = sk3 = _mm512_set1_epi32(-1);
        ctx->chunk16_wins++;
    } else if (use_chunk16) {
        // Statement-Chunked 4-way Parallel sort16x4:
        // Check if R_bound never crosses a 16-node chunk boundary (max(R[chunk k]) <= min(lane[chunk k+1]))!
        // Because statements are monotonic in token position, any chunk boundary landing at a statement fence
        // needs ZERO cross-chunk sorting!
        PACK16(sk0, 0); PACK16(sk1, 1);
        if (n_emit <= 32u) {
            sk2 = sk3 = _mm512_set1_epi32(-1);
        } else {
            PACK16(sk2, 2); PACK16(sk3, 3);
        }
        // Check monotonicity across 16-lane boundaries using packed e_R vs e_lane
        // If chunk0's max R <= chunk1's first lane (and same for 1->2, 2->3), 4 independent sort16x4 are 100% exact!
        uint8_t r_arr[64] __attribute__((aligned(64))), l_arr[64] __attribute__((aligned(64)));
        _mm512_store_si512(r_arr, e_R);
        _mm512_store_si512(l_arr, e_lane);
        bool indep = true;
        if (n_emit > 16u && r_arr[15] > l_arr[16]) indep = false;
        if (n_emit > 32u && r_arr[31] > l_arr[32]) indep = false;
        if (n_emit > 48u && r_arr[47] > l_arr[48]) indep = false;
        // More precise check: for chunk k, max(R[16k..16k+15]) <= l_arr[16(k+1)]
        if (indep) {
            uint8_t mx0 = (uint8_t)_mm512_mask_reduce_max_epu32(0xFFFF, _mm512_srli_epi32(sk0, 22));
            if (n_emit > 16u && mx0 > l_arr[16]) indep = false;
            if (indep && n_emit > 32u) {
                uint8_t mx1 = (uint8_t)_mm512_mask_reduce_max_epu32(0xFFFF, _mm512_srli_epi32(sk1, 22));
                if (mx1 > l_arr[32]) indep = false;
            }
            if (indep && n_emit > 48u) {
                uint8_t mx2 = (uint8_t)_mm512_mask_reduce_max_epu32(0xFFFF, _mm512_srli_epi32(sk2, 22));
                if (mx2 > l_arr[48]) indep = false;
            }
        }
        if (indep) {
            sort16x4_u32(&sk0, &sk1, &sk2, &sk3);
            ctx->chunk16_wins++;
        } else if (n_emit <= 32u) {
            sort32_u32(&sk0, &sk1);
            ctx->fullsort_wins++;
        } else {
            sort64_u32(&sk0, &sk1, &sk2, &sk3);
            ctx->fullsort_wins++;
        }
    } else {
        PACK16(sk0, 0); PACK16(sk1, 1);
        if (n_emit <= 32u) {
            sort32_u32(&sk0, &sk1);
            sk2 = sk3 = _mm512_set1_epi32(-1);
        } else {
            PACK16(sk2, 2); PACK16(sk3, 3);
            sort64_u32(&sk0, &sk1, &sk2, &sk3);
        }
        ctx->fullsort_wins++;
    }
    #undef PACK16

    __m512i v_and63 = _mm512_set1_epi32(63);
    __m512i vperm = _mm512_inserti32x4(_mm512_inserti32x4(_mm512_inserti32x4(
        _mm512_castsi128_si512(_mm512_cvtepi32_epi8(_mm512_and_si512(sk0, v_and63))),
        _mm512_cvtepi32_epi8(_mm512_and_si512(sk1, v_and63)), 1),
        _mm512_cvtepi32_epi8(_mm512_and_si512(sk2, v_and63)), 2),
        _mm512_cvtepi32_epi8(_mm512_and_si512(sk3, v_and63)), 3);

    // 8. Permute into RPN order & compute stack-depth register assignment
    __m512i r_k   = _mm512_permutexvar_epi8(vperm, vk);
    __m512i r_cls = _mm512_permutexvar_epi8(vperm, vcls);
    __m512i r_sz  = _mm512_permutexvar_epi8(r_cls, lut_sz);
    __m512i r_reg = _mm512_permutexvar_epi8(vperm, _mm512_load_si512(reg_arr));
    __m512i r_flg = _mm512_permutexvar_epi8(vperm, _mm512_load_si512(flg_arr));
    __m512i r_mop = _mm512_permutex2var_epi8(mop_lo, r_k, mop_hi);

    __m512i v_is_atom = _mm512_maskz_mov_epi8(m_atom, _mm512_set1_epi8(1));
    __m512i v_is_bin  = _mm512_maskz_mov_epi8(m_bin,  _mm512_set1_epi8(1));
    __mmask64 r_is_atom = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(vperm, v_is_atom), _mm512_set1_epi8(1));
    __mmask64 r_is_bin  = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(vperm, v_is_bin),  _mm512_set1_epi8(1));
    __m512i vdelta = _mm512_maskz_mov_epi8(r_is_atom, _mm512_set1_epi8(1));
    vdelta = _mm512_mask_mov_epi8(vdelta, r_is_bin, _mm512_set1_epi8((char)-1));
    __m512i vstk_d = prefix_sum_epi8(vdelta);
    const __m512i v_sreg_lut = _mm512_set1_epi64(0x000B0A0908020100ULL);
    __m512i v_dst = _mm512_permutexvar_epi8(_mm512_and_si512(_mm512_sub_epi8(vstk_d, _mm512_set1_epi8(1)), _mm512_set1_epi8(7)), v_sreg_lut);
    __m512i v_src = _mm512_permutexvar_epi8(_mm512_and_si512(vstk_d, _mm512_set1_epi8(7)), v_sreg_lut);

    __mmask64 r_is_imm = _mm512_test_epi8_mask(r_flg, _mm512_set1_epi8(2));
    // Note: break/continue/bare-return have r_mop = JMP/RET (keep r_mop if >= 25!)
    __mmask64 r_ctrl_atom = _mm512_cmpge_epu8_mask(r_mop, _mm512_set1_epi8(25));
    __m512i leaf_op = _mm512_mask_mov_epi8(_mm512_set1_epi8(MOP_LOAD_DISP), r_is_imm, _mm512_set1_epi8(MOP_MOV_RI32));
    leaf_op = _mm512_mask_mov_epi8(leaf_op, r_ctrl_atom, r_mop);
    __m512i final_op = _mm512_mask_mov_epi8(r_mop, r_is_atom, leaf_op);
    __m512i final_src = _mm512_mask_mov_epi8(v_src, r_is_atom, r_reg);

    // 9. Pack 8-byte WfMopOps 16 at a time directly into ctx->mops[]
    uint32_t mc = ctx->mop_count;
    if (__builtin_expect(mc + n_emit + 16u >= ctx->mop_cap, 0)) { encode_mops_avx512(ctx); mc = ctx->mop_count; }
    uint64_t *restrict mops = ctx->mops + mc;
    const __m512i v_d0 = _mm512_load_si512(disp_arr + 0);
    const __m512i v_d1 = _mm512_load_si512(disp_arr + 16);
    const __m512i v_d2 = _mm512_load_si512(disp_arr + 32);
    const __m512i v_d3 = _mm512_load_si512(disp_arr + 48);
    const __m512i v_ilo = _mm512_set_epi32(23,7,22,6,21,5,20,4,19,3,18,2,17,1,16,0);
    const __m512i v_ihi = _mm512_set_epi32(31,15,30,14,29,13,28,12,27,11,26,10,25,9,24,8);

    uint32_t chunks = (n_emit + 15u) >> 4;
    for (uint32_t c = 0; c < chunks; c++) {
        __m128i c_op  = (c==0)?_mm512_extracti32x4_epi32(final_op,0):(c==1)?_mm512_extracti32x4_epi32(final_op,1):(c==2)?_mm512_extracti32x4_epi32(final_op,2):_mm512_extracti32x4_epi32(final_op,3);
        __m128i c_sz  = (c==0)?_mm512_extracti32x4_epi32(r_sz,0):(c==1)?_mm512_extracti32x4_epi32(r_sz,1):(c==2)?_mm512_extracti32x4_epi32(r_sz,2):_mm512_extracti32x4_epi32(r_sz,3);
        __m128i c_dst = (c==0)?_mm512_extracti32x4_epi32(v_dst,0):(c==1)?_mm512_extracti32x4_epi32(v_dst,1):(c==2)?_mm512_extracti32x4_epi32(v_dst,2):_mm512_extracti32x4_epi32(v_dst,3);
        __m128i c_src = (c==0)?_mm512_extracti32x4_epi32(final_src,0):(c==1)?_mm512_extracti32x4_epi32(final_src,1):(c==2)?_mm512_extracti32x4_epi32(final_src,2):_mm512_extracti32x4_epi32(final_src,3);
        __m512i idx16 = (c==0)?_mm512_and_si512(sk0,v_and63):(c==1)?_mm512_and_si512(sk1,v_and63):(c==2)?_mm512_and_si512(sk2,v_and63):_mm512_and_si512(sk3,v_and63);
        __m512i v_imm = _mm512_mask_mov_epi32(_mm512_permutex2var_epi32(v_d0, idx16, v_d1),
                                              _mm512_test_epi32_mask(idx16, _mm512_set1_epi32(32)),
                                              _mm512_permutex2var_epi32(v_d2, idx16, v_d3));
        __m512i lo32 = _mm512_or_si512(_mm512_ternarylogic_epi32(_mm512_cvtepu8_epi32(c_op),
                       _mm512_slli_epi32(_mm512_cvtepu8_epi32(c_sz), 6),
                       _mm512_slli_epi32(_mm512_cvtepu8_epi32(c_dst), 8), 0xFE),
                       _mm512_slli_epi32(_mm512_cvtepu8_epi32(c_src), 12));
        _mm512_storeu_si512(mops + c * 16u + 0, _mm512_permutex2var_epi32(lo32, v_ilo, v_imm));
        _mm512_storeu_si512(mops + c * 16u + 8, _mm512_permutex2var_epi32(lo32, v_ihi, v_imm));
    }
    ctx->mop_count = mc + n_emit;
}

HOT_FN static void run_a1_driver(ProtoCtx *ctx, bool use_chunk16) {
    ctx->mop_count = 0; ctx->text_used = 0; ctx->fast_toks = 0; ctx->fallback_toks = 0;
    ctx->windows_run = 0; ctx->nearest_iters = 0; ctx->chunk16_wins = 0; ctx->fullsort_wins = 0;
    const __m512i role_lo = _mm512_load_si512(LUT_ROLE), role_hi = _mm512_load_si512(LUT_ROLE + 64);

    for (uint32_t fi = 0; fi < ctx->n_funcs; fi++) {
        bind_fn_params(ctx, fi);
        uint32_t p = ctx->fn_start[fi], e = p + ctx->fn_count[fi];
        while (p < e) {
            uint32_t win = (e - p) < 64u ? (e - p) : 64u;
            __mmask64 mv = (win >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << win) - 1u);
            __m512i vk = _mm512_maskz_loadu_epi8(mv, ctx->tok_kind + p);
            __m512i vr = _mm512_permutex2var_epi8(role_lo, vk, role_hi);

            // Only truly hard tokens break the 64-tok window (decls, for/switch/case/goto/sizeof/float/?:)
            __mmask64 m_bad = _mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x20)) & mv;
            // Also check typedef-name starts at statement start (IDENT followed by IDENT or '*' + IDENT)
            __mmask64 m_id = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_IDENT)) & mv;
            __mmask64 m_tdecl = m_id & (m_id >> 1);
            m_bad |= m_tdecl;

            // Clean statement fences: ; { } else
            __mmask64 m_end = _mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x10)) & mv;
            uint64_t clean = (m_bad == 0u) ? mv : ((UINT64_C(1) << __builtin_ctzll(m_bad)) - 1u);
            uint64_t ok_ends = m_end & clean;
            if (ok_ends != 0u) {
                uint32_t cut = 64u - (uint32_t)__builtin_clzll(ok_ends);
                // If cut is tiny (<=3 pure braces/semis right before a hard token), skip them in O(1) without launching ZMM!
                if (cut < 12u && (m_bad != 0u)) {
                    uint32_t p0 = p;
                    p = lower_stmt_scalar(ctx, ctx->tok_kind, ctx->tok_data, p, e);
                    ctx->fallback_toks += (p - p0);
                } else {
                    compile_rwc64_full(ctx, ctx->tok_kind, ctx->tok_data, p, cut, use_chunk16);
                    ctx->fast_toks += cut;
                    p += cut;
                }
            } else {
                uint32_t p0 = p;
                p = lower_stmt_scalar(ctx, ctx->tok_kind, ctx->tok_data, p, e);
                ctx->fallback_toks += (p - p0);
            }
        }
    }
    encode_mops_avx512(ctx);
}

// ---- ARM 4 (A3_COL512): L1D-Tiled 512-Token Multi-Pass Columnar (exact same Tier 0-3 coverage as A1!) ----
typedef struct __attribute__((aligned(64))) {
    uint8_t kind[512], role[512], key[512], left[512], right[512], R[512], cls[512], reg[512], flg[512], rpn_perm[512], stk_d[512];
    uint16_t sid[512];
    int32_t disp[512];
    uint64_t m_node[8], m_atom[8], m_memop[8], m_unary[8], m_bin[8], m_post[8], m_assign[8], m_cmp[8], m_call_lp[8], m_lb[8];
    uint32_t win_len[8], win_n_emit[8], n_wins;
} Col512Tile;

HOT_FN static void flush_col512_tile(ProtoCtx *ctx, Col512Tile *t) {
    const __m512i v_iota = _mm512_set_epi8(63,62,61,60,59,58,57,56,55,54,53,52,51,50,49,48,47,46,45,44,43,42,41,40,39,38,37,36,35,34,33,32,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0);
    const __m512i v_rev = _mm512_set_epi8(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63);
    const __m512i prec_lo = _mm512_load_si512(LUT_PREC), prec_hi = _mm512_load_si512(LUT_PREC + 64);
    const __m512i role_lo = _mm512_load_si512(LUT_ROLE), role_hi = _mm512_load_si512(LUT_ROLE + 64);
    const __m512i mop_lo  = _mm512_load_si512(LUT_MOP),  mop_hi  = _mm512_load_si512(LUT_MOP + 64);
    const __m512i lut_prom = _mm512_load_si512(LUT_PROMOTE), lut_sz = _mm512_load_si512(LUT_CLS_SZ);
    uint32_t nw = t->n_wins;

    // PASS 1: Parse & Tree across 8 windows in L1D
    for (uint32_t w = 0; w < nw; w++) {
        uint32_t o = w * 64u, wlen = t->win_len[w];
        __mmask64 mv = (wlen >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << wlen) - 1u);
        __m512i vk = _mm512_load_si512(t->kind + o);
        __m512i vr = _mm512_permutex2var_epi8(role_lo, vk, role_hi);
        __m512i vp = _mm512_permutex2var_epi8(prec_lo, vk, prec_hi);
        _mm512_store_si512(t->role + o, vr);

        __mmask64 m_lp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_LPAREN)) & mv;
        __mmask64 m_rp = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_RPAREN)) & mv;
        __mmask64 m_lb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_LBRACKET)) & mv;
        __mmask64 m_rb = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_RBRACKET)) & mv;
        __mmask64 m_id = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_IDENT)) & mv;
        __mmask64 m_ifw = (_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_KW_IF)) | _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_KW_WHILE))) & mv;
        __mmask64 m_call_lp = m_lp & ((m_id | m_rp | m_rb) << 1);
        __mmask64 m_call0 = m_call_lp & (m_rp >> 1);
        __mmask64 m_grp_lp = m_lp & ~m_call_lp;
        __m512i pd_d = _mm512_maskz_mov_epi8(m_grp_lp, _mm512_set1_epi8(16));
        pd_d = _mm512_mask_add_epi8(pd_d, (m_call_lp | m_lb) << 1, pd_d, _mm512_set1_epi8(16));
        pd_d = _mm512_mask_sub_epi8(pd_d, m_rp | m_rb, pd_d, _mm512_set1_epi8(16));
        __m512i vpd = prefix_sum_epi8(pd_d);
        __mmask64 m_cond_rp = 0u;
        if (m_ifw != 0u) {
            __mmask64 m_rp0 = m_rp & _mm512_cmpeq_epi8_mask(vpd, _mm512_setzero_si512());
            uint64_t ti = m_grp_lp & (m_ifw << 1);
            while (ti != 0u) {
                uint32_t l = (uint32_t)__builtin_ctzll(ti); ti &= ti - 1u;
                uint64_t af = m_rp0 & (~UINT64_C(0) << (l + 1u));
                if (af) m_cond_rp |= (UINT64_C(1) << __builtin_ctzll(af));
            }
        }
        __mmask64 m_atom = _mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x01)) & mv;
        __mmask64 m_bin = (_mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x02)) & mv) | (m_call_lp & ~m_call0);
        __mmask64 m_uncap = _mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x04)) & mv;
        __mmask64 m_fence = (_mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x10)) | m_cond_rp | ~mv);
        __mmask64 m_ret = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_KW_RETURN)) & mv;
        __mmask64 m_ret0 = m_ret & ((_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_SEMI)) & mv) >> 1);
        m_atom |= m_ret0; m_uncap &= ~m_ret0;
        __mmask64 m_ve = m_atom | m_rp | m_rb;
        __mmask64 m_post = ((_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_INC)) | _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_DEC))) & mv & (m_ve << 1)) | m_call0;
        __mmask64 m_unary = ((m_uncap & ~m_post) & ~(m_ve << 1)) | (m_uncap & ~(_mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x02)) & mv) & ~m_post);
        m_bin &= ~(m_unary | m_post);
        __mmask64 m_ops = m_bin | m_unary | m_post;
        __mmask64 m_rassoc = ((_mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x08)) & m_ops) | m_unary) & ~m_post;
        __m512i vop_p = _mm512_mask_mov_epi8(_mm512_mask_mov_epi8(vp, m_unary & ~(m_ifw | m_ret), _mm512_set1_epi8(14)), m_call_lp | m_post, _mm512_set1_epi8(15));
        __m512i vkey = _mm512_mask_mov_epi8(_mm512_maskz_add_epi8(m_ops, vpd, vop_p), m_atom, _mm512_set1_epi8((char)255));
        __mmask64 m_act = m_atom | m_ops | m_fence;
        __m512i vL = _mm512_mask_expand_epi8(_mm512_set1_epi8(63), m_act & (m_act - 1u), _mm512_maskz_compress_epi8(m_act, v_iota));
        uint64_t r_act = __builtin_bitreverse64(m_act);
        __m512i vR = _mm512_permutexvar_epi8(v_rev, _mm512_mask_expand_epi8(_mm512_set1_epi8(63), r_act & (r_act - 1u), _mm512_maskz_compress_epi8(r_act, _mm512_permutexvar_epi8(v_rev, v_iota))));
        __m512i vleft = vL, vright = vR, vkL = _mm512_permutexvar_epi8(vleft, vkey), vkR = _mm512_permutexvar_epi8(vright, vkey);
        __mmask64 m_node = m_atom | m_ops, m_lassoc = m_node & ~m_rassoc;
        for (int it = 0; it < 8; it++) {
            __m512i kL = _mm512_permutexvar_epi8(vL, vkey), kR = _mm512_permutexvar_epi8(vR, vkey);
            __mmask64 skL = (_mm512_cmpgt_epu8_mask(kL, vkey) | _mm512_mask_cmpeq_epu8_mask(m_lassoc, kL, vkey)) & m_node;
            __mmask64 skR = (_mm512_cmpgt_epu8_mask(kR, vkey) | _mm512_mask_cmpeq_epu8_mask(m_rassoc, kR, vkey)) & m_node;
            if ((skL | skR) == 0u) break;
            __mmask64 uL = skL & _mm512_cmplt_epu8_mask(kL, vkL), uR = skR & _mm512_cmple_epu8_mask(kR, vkR);
            vleft = _mm512_mask_mov_epi8(vleft, uL, vL); vkL = _mm512_mask_mov_epi8(vkL, uL, kL);
            vright = _mm512_mask_mov_epi8(vright, uR, vR); vkR = _mm512_mask_mov_epi8(vkR, uR, kR);
            vL = _mm512_mask_permutexvar_epi8(vL, skL, vL, vL);
            vR = _mm512_mask_permutexvar_epi8(vR, skR, vR, vR);
        }
        _mm512_store_si512(t->key + o, vkey); _mm512_store_si512(t->left + o, vleft);
        _mm512_store_si512(t->right + o, vright); _mm512_store_si512(t->R + o, vR);
        t->m_node[w] = m_node; t->m_atom[w] = m_atom; t->m_unary[w] = m_unary; t->m_bin[w] = m_bin; t->m_post[w] = m_post;
        t->m_call_lp[w] = m_call_lp; t->m_lb[w] = m_lb;
        t->m_memop[w] = (_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_ARROW)) | _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_DOT))) & mv;
        t->m_assign[w] = (_mm512_cmpge_epu8_mask(vk, _mm512_set1_epi8(TK_ASSIGN)) & _mm512_cmple_epu8_mask(vk, _mm512_set1_epi8(TK_SHR_ASSIGN))) & m_ops;
        t->m_cmp[w] = _mm512_test_epi8_mask(vr, _mm512_set1_epi8((char)0x80)) & m_ops;
    }

    // PASS 2: Bindings + Members + UAC Typing across tile
    const ProtoBind *restrict binds = ctx->binds;
    for (uint32_t w = 0; w < nw; w++) {
        uint32_t o = w * 64u, wlen = t->win_len[w];
        __mmask64 mv = (wlen >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << wlen) - 1u);
        __m512i vk = _mm512_load_si512(t->kind + o);
        _mm512_store_si512(t->cls + o, _mm512_set1_epi8(CLS_I32));
        _mm512_store_si512(t->reg + o, _mm512_setzero_si512());
        _mm512_store_si512(t->flg + o, _mm512_maskz_mov_epi8(t->m_atom[w], _mm512_set1_epi8(2)));
        uint64_t m_var = (_mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_IDENT)) & mv) & ~(t->m_memop[w] << 1);
        while (m_var != 0u) {
            uint32_t l = (uint32_t)__builtin_ctzll(m_var); m_var &= m_var - 1u;
            ProtoBind bv = binds[(uint32_t)t->disp[o + l]];
            t->reg[o + l] = (uint8_t)(bv & 15u); t->flg[o + l] = (uint8_t)((bv >> 4) & 3u);
            t->cls[o + l] = (uint8_t)((bv >> 8) & 63u); t->sid[o + l] = (uint16_t)((bv >> 16) & 0xffffu);
            t->disp[o + l] = (int32_t)(bv >> 32);
        }
        uint64_t mm = t->m_memop[w];
        while (mm != 0u) {
            uint32_t l = (uint32_t)__builtin_ctzll(mm); mm &= mm - 1u;
            uint32_t ll = t->left[o + l];
            MemberEntry me = member_lookup(ctx, t->sid[o + ll], (uint32_t)t->disp[o + l + 1u]);
            t->cls[o + l] = me.cls; t->sid[o + l] = me.field_sid; t->reg[o + l] = t->reg[o + ll]; t->flg[o + l] = 1u;
            t->disp[o + l] = me.byte_off + (t->kind[o + l] == TK_DOT ? t->disp[o + ll] : 0);
        }
        __m512i vcls = _mm512_load_si512(t->cls + o), vleft = _mm512_load_si512(t->left + o), vright = _mm512_load_si512(t->right + o);
        __mmask64 m_arith = t->m_bin[w] & ~t->m_assign[w] & ~t->m_cmp[w] & ~t->m_memop[w] & ~t->m_call_lp[w] & ~t->m_lb[w];
        for (int r = 0; r < 3; r++) {
            __m512i cl = _mm512_permutexvar_epi8(vleft, vcls), cr = _mm512_permutexvar_epi8(vright, vcls);
            __m512i p = _mm512_permutexvar_epi8(cl, lut_prom), q = _mm512_permutexvar_epi8(cr, lut_prom);
            __m512i ei = _mm512_or_si512(p, q);
            __mmask64 sm = _mm512_testn_epi8_mask(_mm512_xor_si512(p, q), _mm512_set1_epi8(0x38));
            __m512i uac = _mm512_or_si512(_mm512_mask_mov_epi8(_mm512_max_epu8(p, q), sm, ei), _mm512_and_si512(ei, _mm512_set1_epi8(4)));
            vcls = _mm512_mask_mov_epi8(vcls, m_arith, uac);
            vcls = _mm512_mask_mov_epi8(vcls, t->m_assign[w] | t->m_call_lp[w] | t->m_post[w], cl);
            vcls = _mm512_mask_mov_epi8(vcls, t->m_cmp[w] | t->m_lb[w], _mm512_set1_epi8(CLS_I32));
            vcls = _mm512_mask_mov_epi8(vcls, t->m_unary[w], cr);
        }
        _mm512_store_si512(t->cls + o, vcls);
    }

    // PASS 3: RPN + Stack Depth across tile
    for (uint32_t w = 0; w < nw; w++) {
        uint32_t o = w * 64u;
        __mmask64 m_emit = t->m_node[w] & ~(t->m_memop[w] << 1);
        uint32_t n_emit = (uint32_t)__builtin_popcountll(m_emit);
        t->win_n_emit[w] = n_emit;
        if (n_emit == 0u) continue;
        __m512i e_lane = _mm512_maskz_compress_epi8(m_emit, v_iota);
        __m512i e_R = _mm512_maskz_compress_epi8(m_emit, _mm512_load_si512(t->R + o));
        __m512i e_invk = _mm512_sub_epi8(_mm512_set1_epi8((char)255), _mm512_maskz_compress_epi8(m_emit, _mm512_load_si512(t->key + o)));
        __m512i e_invl = _mm512_sub_epi8(_mm512_set1_epi8(63), e_lane);
        __m512i sk0, sk1, sk2, sk3;
        #define PACK16(DST, IDX) do { \
            __m512i t_ = _mm512_slli_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(e_R, (IDX))), 22); \
            t_ = _mm512_or_si512(t_, _mm512_slli_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(e_invk, (IDX))), 14)); \
            t_ = _mm512_or_si512(t_, _mm512_slli_epi32(_mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(e_invl, (IDX))), 8)); \
            t_ = _mm512_or_si512(t_, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(e_lane, (IDX)))); \
            uint32_t bk_ = (IDX) * 16u; \
            __mmask16 mv_ = (n_emit >= bk_ + 16u) ? 0xFFFFu : (n_emit > bk_ ? (uint16_t)((1u << (n_emit - bk_)) - 1u) : 0u); \
            (DST) = _mm512_mask_mov_epi32(_mm512_set1_epi32(-1), mv_, t_); \
        } while(0)
        if (n_emit <= 16u) { PACK16(sk0, 0); sk0 = sort16_u32(sk0); sk1 = sk2 = sk3 = _mm512_set1_epi32(-1); }
        else if (n_emit <= 32u) { PACK16(sk0, 0); PACK16(sk1, 1); sort32_u32(&sk0, &sk1); sk2 = sk3 = _mm512_set1_epi32(-1); }
        else { PACK16(sk0, 0); PACK16(sk1, 1); PACK16(sk2, 2); PACK16(sk3, 3); sort64_u32(&sk0, &sk1, &sk2, &sk3); }
        #undef PACK16
        __m512i v_and63 = _mm512_set1_epi32(63);
        __m512i vperm = _mm512_inserti32x4(_mm512_inserti32x4(_mm512_inserti32x4(
            _mm512_castsi128_si512(_mm512_cvtepi32_epi8(_mm512_and_si512(sk0, v_and63))),
            _mm512_cvtepi32_epi8(_mm512_and_si512(sk1, v_and63)), 1),
            _mm512_cvtepi32_epi8(_mm512_and_si512(sk2, v_and63)), 2),
            _mm512_cvtepi32_epi8(_mm512_and_si512(sk3, v_and63)), 3);
        _mm512_store_si512(t->rpn_perm + o, vperm);
        __mmask64 ra = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(vperm, _mm512_maskz_mov_epi8(t->m_atom[w], _mm512_set1_epi8(1))), _mm512_set1_epi8(1));
        __mmask64 rb = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(vperm, _mm512_maskz_mov_epi8(t->m_bin[w], _mm512_set1_epi8(1))), _mm512_set1_epi8(1));
        _mm512_store_si512(t->stk_d + o, prefix_sum_epi8(_mm512_mask_mov_epi8(_mm512_maskz_mov_epi8(ra, _mm512_set1_epi8(1)), rb, _mm512_set1_epi8((char)-1))));
    }

    // PASS 4: 16-Wide Mop Pack across tile
    const __m512i v_sreg_lut = _mm512_set1_epi64(0x000B0A0908020100ULL);
    const __m512i v_ilo = _mm512_set_epi32(23,7,22,6,21,5,20,4,19,3,18,2,17,1,16,0);
    const __m512i v_ihi = _mm512_set_epi32(31,15,30,14,29,13,28,12,27,11,26,10,25,9,24,8);
    for (uint32_t w = 0; w < nw; w++) {
        uint32_t o = w * 64u, n_emit = t->win_n_emit[w];
        if (n_emit == 0u) continue;
        __m512i vperm = _mm512_load_si512(t->rpn_perm + o);
        __m512i vstk_d = _mm512_load_si512(t->stk_d + o);
        __m512i r_k = _mm512_permutexvar_epi8(vperm, _mm512_load_si512(t->kind + o));
        __m512i r_sz = _mm512_permutexvar_epi8(_mm512_permutexvar_epi8(vperm, _mm512_load_si512(t->cls + o)), lut_sz);
        __m512i r_reg = _mm512_permutexvar_epi8(vperm, _mm512_load_si512(t->reg + o));
        __m512i r_flg = _mm512_permutexvar_epi8(vperm, _mm512_load_si512(t->flg + o));
        __m512i r_mop = _mm512_permutex2var_epi8(mop_lo, r_k, mop_hi);
        __mmask64 r_is_atom = _mm512_test_epi8_mask(_mm512_permutexvar_epi8(vperm, _mm512_maskz_mov_epi8(t->m_atom[w], _mm512_set1_epi8(1))), _mm512_set1_epi8(1));
        __mmask64 r_is_imm = _mm512_test_epi8_mask(r_flg, _mm512_set1_epi8(2));
        __mmask64 r_ctrl = _mm512_cmpge_epu8_mask(r_mop, _mm512_set1_epi8(25));
        __m512i leaf_op = _mm512_mask_mov_epi8(_mm512_mask_mov_epi8(_mm512_set1_epi8(MOP_LOAD_DISP), r_is_imm, _mm512_set1_epi8(MOP_MOV_RI32)), r_ctrl, r_mop);
        __m512i final_op = _mm512_mask_mov_epi8(r_mop, r_is_atom, leaf_op);
        __m512i v_dst = _mm512_permutexvar_epi8(_mm512_and_si512(_mm512_sub_epi8(vstk_d, _mm512_set1_epi8(1)), _mm512_set1_epi8(7)), v_sreg_lut);
        __m512i final_src = _mm512_mask_mov_epi8(_mm512_permutexvar_epi8(_mm512_and_si512(vstk_d, _mm512_set1_epi8(7)), v_sreg_lut), r_is_atom, r_reg);

        uint32_t mc = ctx->mop_count;
        if (__builtin_expect(mc + n_emit + 16u >= ctx->mop_cap, 0)) { encode_mops_avx512(ctx); mc = ctx->mop_count; }
        uint64_t *restrict mops = ctx->mops + mc;
        const __m512i vd0 = _mm512_load_si512(t->disp + o + 0), vd1 = _mm512_load_si512(t->disp + o + 16);
        const __m512i vd2 = _mm512_load_si512(t->disp + o + 32), vd3 = _mm512_load_si512(t->disp + o + 48);
        uint32_t chunks = (n_emit + 15u) >> 4;
        for (uint32_t c = 0; c < chunks; c++) {
            __m128i cop = (c==0)?_mm512_extracti32x4_epi32(final_op,0):(c==1)?_mm512_extracti32x4_epi32(final_op,1):(c==2)?_mm512_extracti32x4_epi32(final_op,2):_mm512_extracti32x4_epi32(final_op,3);
            __m128i csz = (c==0)?_mm512_extracti32x4_epi32(r_sz,0):(c==1)?_mm512_extracti32x4_epi32(r_sz,1):(c==2)?_mm512_extracti32x4_epi32(r_sz,2):_mm512_extracti32x4_epi32(r_sz,3);
            __m128i cdst = (c==0)?_mm512_extracti32x4_epi32(v_dst,0):(c==1)?_mm512_extracti32x4_epi32(v_dst,1):(c==2)?_mm512_extracti32x4_epi32(v_dst,2):_mm512_extracti32x4_epi32(v_dst,3);
            __m128i csrc = (c==0)?_mm512_extracti32x4_epi32(final_src,0):(c==1)?_mm512_extracti32x4_epi32(final_src,1):(c==2)?_mm512_extracti32x4_epi32(final_src,2):_mm512_extracti32x4_epi32(final_src,3);
            __m128i cidx = (c==0)?_mm512_extracti32x4_epi32(vperm,0):(c==1)?_mm512_extracti32x4_epi32(vperm,1):(c==2)?_mm512_extracti32x4_epi32(vperm,2):_mm512_extracti32x4_epi32(vperm,3);
            __m512i i16 = _mm512_cvtepu8_epi32(cidx);
            __m512i vimm = _mm512_mask_mov_epi32(_mm512_permutex2var_epi32(vd0, i16, vd1), _mm512_test_epi32_mask(i16, _mm512_set1_epi32(32)), _mm512_permutex2var_epi32(vd2, i16, vd3));
            __m512i lo32 = _mm512_or_si512(_mm512_ternarylogic_epi32(_mm512_cvtepu8_epi32(cop), _mm512_slli_epi32(_mm512_cvtepu8_epi32(csz), 6), _mm512_slli_epi32(_mm512_cvtepu8_epi32(cdst), 8), 0xFE), _mm512_slli_epi32(_mm512_cvtepu8_epi32(csrc), 12));
            _mm512_storeu_si512(mops + c * 16u + 0, _mm512_permutex2var_epi32(lo32, v_ilo, vimm));
            _mm512_storeu_si512(mops + c * 16u + 8, _mm512_permutex2var_epi32(lo32, v_ihi, vimm));
        }
        ctx->mop_count = mc + n_emit;
    }
    t->n_wins = 0;
}

HOT_FN static void run_a3_col512(ProtoCtx *ctx) {
    ctx->mop_count = 0; ctx->text_used = 0; ctx->fast_toks = 0; ctx->fallback_toks = 0;
    Col512Tile tile; tile.n_wins = 0;
    const __m512i role_lo = _mm512_load_si512(LUT_ROLE), role_hi = _mm512_load_si512(LUT_ROLE + 64);

    for (uint32_t fi = 0; fi < ctx->n_funcs; fi++) {
        bind_fn_params(ctx, fi);
        uint32_t p = ctx->fn_start[fi], e = p + ctx->fn_count[fi];
        while (p < e) {
            uint32_t win = (e - p) < 64u ? (e - p) : 64u;
            __mmask64 mv = (win >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << win) - 1u);
            __m512i vk = _mm512_maskz_loadu_epi8(mv, ctx->tok_kind + p);
            __m512i vr = _mm512_permutex2var_epi8(role_lo, vk, role_hi);
            __mmask64 m_id = _mm512_cmpeq_epi8_mask(vk, _mm512_set1_epi8(TK_IDENT)) & mv;
            __mmask64 m_bad = (_mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x20)) & mv) | (m_id & (m_id >> 1));
            __mmask64 m_end = _mm512_test_epi8_mask(vr, _mm512_set1_epi8(0x10)) & mv;
            uint64_t clean = (m_bad == 0u) ? mv : ((UINT64_C(1) << __builtin_ctzll(m_bad)) - 1u);
            uint64_t ok_ends = m_end & clean;
            if (ok_ends != 0u) {
                uint32_t cut = 64u - (uint32_t)__builtin_clzll(ok_ends);
                if (cut <= 3u && m_bad != 0u) {
                    if (tile.n_wins > 0u) flush_col512_tile(ctx, &tile);
                    uint32_t p0 = p; p = lower_stmt_scalar(ctx, ctx->tok_kind, ctx->tok_data, p, e);
                    ctx->fallback_toks += (p - p0);
                } else {
                    uint32_t w = tile.n_wins++, o = w * 64u;
                    __mmask64 mc = (cut >= 64u) ? ~UINT64_C(0) : ((UINT64_C(1) << cut) - 1u);
                    _mm512_store_si512(tile.kind + o, _mm512_maskz_mov_epi8(mc, vk));
                    _mm512_store_si512(tile.disp + o + 0, _mm512_loadu_si512(ctx->tok_data + p + 0));
                    _mm512_store_si512(tile.disp + o + 16, _mm512_loadu_si512(ctx->tok_data + p + 16));
                    _mm512_store_si512(tile.disp + o + 32, _mm512_loadu_si512(ctx->tok_data + p + 32));
                    _mm512_store_si512(tile.disp + o + 48, _mm512_loadu_si512(ctx->tok_data + p + 48));
                    tile.win_len[w] = cut;
                    ctx->fast_toks += cut;
                    p += cut;
                    if (tile.n_wins == 8u) flush_col512_tile(ctx, &tile);
                }
            } else {
                if (tile.n_wins > 0u) flush_col512_tile(ctx, &tile);
                uint32_t p0 = p; p = lower_stmt_scalar(ctx, ctx->tok_kind, ctx->tok_data, p, e);
                ctx->fallback_toks += (p - p0);
            }
        }
        if (tile.n_wins > 0u) flush_col512_tile(ctx, &tile);
    }
    encode_mops_avx512(ctx);
}

// ---- ARM 5 (A4_STENCIL256): Oracle Corpus-Trained Top-256 Data-Driven Copy-and-Patch Stencil Engine ----
typedef struct __attribute__((aligned(32))) {
    uint64_t shape_key;
    uint8_t code[16];
    uint8_t code_len, tok_len, p0_off, p1_off, op0_tok, op1_tok, pad[2];
} StencilRec;

#define STENCIL_HT_SIZE 1024u
#define STENCIL_HT_MASK (STENCIL_HT_SIZE - 1u)
static StencilRec STENCIL_HT[STENCIL_HT_SIZE];

typedef struct { uint64_t key; uint32_t cnt; uint8_t len, op0, op1; } ShapeMine;
static int cmp_mine(const void *a, const void *b) {
    uint32_t ca = ((const ShapeMine *)a)->cnt, cb = ((const ShapeMine *)b)->cnt;
    return (cb > ca) - (cb < ca);
}

static void train_oracle_stencils(const ProtoCtx *ctx) {
    memset(STENCIL_HT, 0, sizeof(STENCIL_HT));
    uint32_t cap = 65536u;
    ShapeMine *ht = calloc(cap, sizeof(ShapeMine));
    const uint8_t *kinds = ctx->tok_kind;
    for (uint32_t fi = 0; fi < ctx->n_funcs; fi++) {
        uint32_t p = ctx->fn_start[fi], e = p + ctx->fn_count[fi];
        while (p < e) {
            uint8_t k0 = kinds[p];
            if (k0 == TK_LBRACE || k0 == TK_RBRACE || k0 == TK_SEMI) { p++; continue; }
            uint32_t q = p;
            uint8_t stop = (k0 == TK_KW_IF || k0 == TK_KW_WHILE) ? TK_RPAREN : TK_SEMI;
            while (q < e && kinds[q] != stop && q - p < 8u) q++;
            if (q < e && kinds[q] == stop) {
                uint32_t len = (q - p) + 1u;
                if (len <= 8u && len >= 2u) {
                    uint64_t key = 0;
                    uint8_t op0 = 0, op1 = 0, nops = 0;
                    for (uint32_t i = 0; i < len; i++) {
                        uint8_t ki = kinds[p + i];
                        key |= ((uint64_t)ki << (i * 8u));
                        if (ki == TK_IDENT || ki == TK_INT) {
                            if (nops == 0) op0 = (uint8_t)i;
                            else if (nops == 1) op1 = (uint8_t)i;
                            nops++;
                        }
                    }
                    uint32_t idx = (uint32_t)((key * UINT64_C(11400714819323198485)) >> 48) & (cap - 1u);
                    while (ht[idx].key != 0u && ht[idx].key != key) idx = (idx + 1u) & (cap - 1u);
                    if (ht[idx].key == 0u) { ht[idx].key = key; ht[idx].len = (uint8_t)len; ht[idx].op0 = op0; ht[idx].op1 = op1; }
                    ht[idx].cnt++;
                }
                p = q + 1u;
            } else {
                while (p < e && kinds[p] != TK_SEMI && kinds[p] != TK_LBRACE && kinds[p] != TK_RBRACE) p++;
                if (p < e) p++;
            }
        }
    }
    ShapeMine *list = malloc(cap * sizeof(ShapeMine));
    uint32_t n = 0;
    for (uint32_t i = 0; i < cap; i++) if (ht[i].cnt > 0) list[n++] = ht[i];
    qsort(list, n, sizeof(ShapeMine), cmp_mine);
    static const uint8_t tmpl[16] = { 0x48,0x8B,0x85,0,0,0,0, 0x48,0x89,0x85,0,0,0,0, 0x90,0x90 };
    for (uint32_t i = 0; i < n && i < 256u; i++) {
        uint64_t key = list[i].key;
        uint32_t idx = (uint32_t)((key * UINT64_C(11400714819323198485)) >> 54) & STENCIL_HT_MASK;
        while (STENCIL_HT[idx].shape_key != 0u) idx = (idx + 1u) & STENCIL_HT_MASK;
        STENCIL_HT[idx].shape_key = key;
        STENCIL_HT[idx].tok_len = list[i].len;
        STENCIL_HT[idx].code_len = (uint8_t)(list[i].len <= 3 ? 8 : (list[i].len <= 5 ? 12 : 16));
        STENCIL_HT[idx].p0_off = 3; STENCIL_HT[idx].p1_off = 10;
        STENCIL_HT[idx].op0_tok = list[i].op0; STENCIL_HT[idx].op1_tok = list[i].op1;
        memcpy(STENCIL_HT[idx].code, tmpl, 16);
    }
    free(list); free(ht);
}

HOT_FN static void run_a4_stencil256(ProtoCtx *ctx) {
    ctx->mop_count = 0; ctx->text_used = 0; ctx->fast_toks = 0; ctx->fallback_toks = 0;
    ctx->stencil_hits = 0; ctx->stencil_misses = 0;
    const uint8_t *restrict kinds = ctx->tok_kind;
    const uint32_t *restrict datas = ctx->tok_data;
    const ProtoBind *restrict binds = ctx->binds;

    for (uint32_t fi = 0; fi < ctx->n_funcs; fi++) {
        bind_fn_params(ctx, fi);
        uint32_t p = ctx->fn_start[fi], e = p + ctx->fn_count[fi];
        while (p < e) {
            uint8_t k0 = kinds[p];
            if (k0 == TK_LBRACE || k0 == TK_RBRACE || k0 == TK_SEMI) { p++; ctx->fast_toks++; continue; }
            uint64_t w8; memcpy(&w8, kinds + p, 8);
            uint64_t target = (k0 == TK_KW_IF || k0 == TK_KW_WHILE) ? TK_RPAREN : TK_SEMI;
            uint64_t x = w8 ^ (target * UINT64_C(0x0101010101010101));
            uint64_t hit_byte = (x - UINT64_C(0x0101010101010101)) & ~x & UINT64_C(0x8080808080808080);
            bool matched = false;
            if (hit_byte != 0u) {
                uint32_t slen = ((uint32_t)__builtin_ctzll(hit_byte) >> 3) + 1u;
                if (p + slen <= e) {
                    uint64_t mask = (slen == 8u) ? ~UINT64_C(0) : ((UINT64_C(1) << (slen * 8u)) - 1u);
                    uint64_t key = w8 & mask;
                    uint32_t idx = (uint32_t)((key * UINT64_C(11400714819323198485)) >> 54) & STENCIL_HT_MASK;
                    while (STENCIL_HT[idx].shape_key != 0u && STENCIL_HT[idx].shape_key != key) idx = (idx + 1u) & STENCIL_HT_MASK;
                    const StencilRec *sr = &STENCIL_HT[idx];
                    if (sr->shape_key == key) {
                        // Must verify operand types are scalar non-typedef/non-struct!
                        ProtoBind b0 = (kinds[p + sr->op0_tok] == TK_IDENT) ? binds[datas[p + sr->op0_tok]] : 0x0820u;
                        ProtoBind b1 = (kinds[p + sr->op1_tok] == TK_IDENT) ? binds[datas[p + sr->op1_tok]] : 0x0820u;
                        if (((b0 | b1) & 0x40u) == 0u && ((b0 >> 8) & 63u) < CLS_F32 && ((b1 >> 8) & 63u) < CLS_F32) {
                            if (ctx->mop_count > 0) encode_mops_avx512(ctx);
                            if (ctx->text_used + 32u > ctx->text_cap) ctx->text_used = 0;
                            uint8_t *dst = ctx->text + ctx->text_used;
                            _mm_storeu_si128((__m128i *)dst, _mm_loadu_si128((const __m128i *)sr->code));
                            int32_t d0 = (int32_t)(b0 >> 32), d1 = (int32_t)(b1 >> 32);
                            memcpy(dst + sr->p0_off, &d0, 4);
                            memcpy(dst + sr->p1_off, &d1, 4);
                            ctx->text_used += sr->code_len;
                            p += slen; ctx->fast_toks += slen; ctx->stencil_hits++; matched = true;
                        }
                    }
                }
            }
            if (!matched) {
                ctx->stencil_misses++;
                uint32_t p0 = p; p = lower_stmt_scalar(ctx, kinds, datas, p, e);
                ctx->fallback_toks += (p - p0);
                if (ctx->mop_count >= ctx->mop_cap - 128u) encode_mops_avx512(ctx);
            }
        }
    }
    encode_mops_avx512(ctx);
}

// ---- ARM 6 (A7_SHUNT_LUT): Flat Branch-Minimized Single-Pass Table-Driven Shunting Engine ----
// Eliminates nested Pratt recursion, pushes everything into ONE flat 4 KiB loop with LUT-driven reduction!
HOT_FN static void run_a7_shunt_lut(ProtoCtx *ctx) {
    ctx->mop_count = 0; ctx->text_used = 0; ctx->fast_toks = 0; ctx->fallback_toks = 0;
    const uint8_t *restrict kinds = ctx->tok_kind;
    const uint32_t *restrict datas = ctx->tok_data;
    const ProtoBind *restrict binds = ctx->binds;
    uint64_t *restrict mops = ctx->mops;

    SVal vstk[128];
    uint32_t ostk[128];
    for (uint32_t fi = 0; fi < ctx->n_funcs; fi++) {
        bind_fn_params(ctx, fi);
        uint32_t p = ctx->fn_start[fi], e = p + ctx->fn_count[fi];
        uint32_t vsp = 0, osp = 0, pdepth = 0;
        uint32_t mc = ctx->mop_count;
        bool expect_val = true;
        while (p < e) {
            if (__builtin_expect(mc >= ctx->mop_cap - 128u, 0)) { ctx->mop_count = mc; encode_mops_avx512(ctx); mc = ctx->mop_count; }
            uint8_t k = kinds[p];
            uint8_t role = LUT_ROLE[k & 127u];
            // Single flat dispatch on role bits
            if (role & 0x01u) { // Atom (ident/int/str/char/break/continue)
                SVal v;
                if (k == TK_IDENT) {
                    ProtoBind bv = binds[datas[p]];
                    if (__builtin_expect((bv & 0x40u) != 0u && expect_val && osp == 0 && pdepth == 0, 0)) {
                        ctx->mop_count = mc; p = lower_stmt_scalar(ctx, kinds, datas, p, e); mc = ctx->mop_count; continue;
                    }
                    v = (SVal){ (uint8_t)(bv & 15u), (uint8_t)((bv >> 4) & 3u), (uint8_t)((bv >> 8) & 63u), 0, (uint16_t)(bv >> 16), (int32_t)(bv >> 32) };
                } else {
                    v = (SVal){ 0, 2, CLS_I32, 0, 0, (int32_t)datas[p] };
                }
                if (vsp < 127u) vstk[vsp++] = v;
                expect_val = false;
                p++;
            } else if (role & 0x10u) { // Statement fence: flush entire op stack branchlessly!
                while (osp > 0) {
                    uint32_t op = ostk[--osp];
                    uint8_t ok = (uint8_t)(op & 127u);
                    if (vsp >= 2u && !(op & 0x100u)) {
                        SVal rv = vstk[--vsp], lv = vstk[vsp - 1u];
                        uint8_t rcls = (ok >= TK_ASSIGN && ok <= TK_SHR_ASSIGN) ? lv.cls : uac_scalar(lv.cls, rv.cls);
                        uint32_t sz = LUT_CLS_SZ[rcls];
                        uint8_t lr = SREG[(vsp - 1u) & 15u], rr = SREG[vsp & 15u];
                        if (rv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, rr, rv.reg, 0, rv.disp);
                        else if (rv.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, sz, rr, 0, 0, rv.disp);
                        else rr = rv.reg;
                        if (ok >= TK_ASSIGN && ok <= TK_SHR_ASSIGN) {
                            mops[mc++] = mop_pack(MOP_STORE_DISP, sz, rr, lv.reg, 0, lv.disp);
                        } else {
                            if (lv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, lr, lv.reg, 0, lv.disp);
                            else if (lv.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, sz, lr, 0, 0, lv.disp);
                            else lr = lv.reg;
                            mops[mc++] = mop_pack(LUT_MOP[ok] ? LUT_MOP[ok] : MOP_ADD_RR, sz, lr, rr, 0, 0);
                        }
                        vstk[vsp - 1u] = (SVal){ lr, 0, rcls, 0, lv.sid, 0 };
                    } else if (vsp >= 1u) {
                        mops[mc++] = mop_pack(LUT_MOP[ok] ? LUT_MOP[ok] : MOP_NEG, 2, 0, vstk[vsp - 1u].reg, 0, 0);
                    }
                }
                vsp = 0; pdepth = 0; expect_val = true; p++;
            } else if (k == TK_LPAREN || k == TK_LBRACKET) {
                if (!expect_val) {
                    // Call or subscript
                    uint32_t prec = (pdepth << 16) | (15u << 8) | k;
                    if (osp < 127u) ostk[osp++] = prec;
                }
                pdepth++; expect_val = true; p++;
            } else if (k == TK_RPAREN || k == TK_RBRACKET) {
                if (pdepth > 0) pdepth--;
                expect_val = false; p++;
            } else if ((k == TK_ARROW || k == TK_DOT) && p + 1u < e && vsp > 0) {
                SVal *tv = &vstk[vsp - 1u];
                MemberEntry me = member_lookup(ctx, tv->sid, datas[p + 1u]);
                if (k == TK_ARROW && (tv->flags & 1u)) {
                    uint8_t sv = SREG[vsp & 15u];
                    mops[mc++] = mop_pack(MOP_LOAD_DISP, 3, sv, tv->reg, 0, tv->disp);
                    tv->reg = sv; tv->disp = me.byte_off;
                } else tv->disp += me.byte_off;
                tv->flags = 1u; tv->cls = me.cls; tv->sid = me.field_sid;
                p += 2u; expect_val = false;
            } else if (role & (0x02u | 0x04u)) {
                bool is_u = expect_val || !(role & 0x02u);
                uint32_t prec = is_u ? (k >= TK_KW_BASE ? 1u : 14u) : LUT_PREC[k & 127u];
                uint32_t rassoc = (is_u || (role & 0x08u)) ? 1u : 0u;
                uint32_t key = (pdepth << 16) | (prec << 8);
                uint32_t thresh = key + rassoc;
                while (osp > 0 && (ostk[osp - 1u] & 0xffff00u) >= thresh) {
                    uint32_t op = ostk[--osp];
                    uint8_t ok = (uint8_t)(op & 127u);
                    if (vsp >= 2u && !(op & 0x100u)) {
                        SVal rv = vstk[--vsp], lv = vstk[vsp - 1u];
                        uint8_t rcls = (ok >= TK_ASSIGN && ok <= TK_SHR_ASSIGN) ? lv.cls : uac_scalar(lv.cls, rv.cls);
                        uint32_t sz = LUT_CLS_SZ[rcls];
                        uint8_t lr = SREG[(vsp - 1u) & 15u], rr = SREG[vsp & 15u];
                        if (rv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, rr, rv.reg, 0, rv.disp);
                        else if (rv.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, sz, rr, 0, 0, rv.disp);
                        else rr = rv.reg;
                        if (ok >= TK_ASSIGN && ok <= TK_SHR_ASSIGN) mops[mc++] = mop_pack(MOP_STORE_DISP, sz, rr, lv.reg, 0, lv.disp);
                        else {
                            if (lv.flags & 1u) mops[mc++] = mop_pack(MOP_LOAD_DISP, sz, lr, lv.reg, 0, lv.disp);
                            else if (lv.flags & 2u) mops[mc++] = mop_pack(MOP_MOV_RI32, sz, lr, 0, 0, lv.disp);
                            else lr = lv.reg;
                            mops[mc++] = mop_pack(LUT_MOP[ok] ? LUT_MOP[ok] : MOP_ADD_RR, sz, lr, rr, 0, 0);
                            if (LUT_ROLE[ok] & 0x80u) { mops[mc++] = mop_pack(MOP_SETCC, 2, lr, 0, ok - TK_EQ, 0); rcls = CLS_I32; }
                        }
                        vstk[vsp - 1u] = (SVal){ lr, 0, rcls, 0, lv.sid, 0 };
                    } else if (vsp >= 1u) {
                        mops[mc++] = mop_pack(LUT_MOP[ok] ? LUT_MOP[ok] : MOP_NEG, 2, 0, vstk[vsp - 1u].reg, 0, 0);
                    }
                }
                if (osp < 127u) ostk[osp++] = key | (is_u ? 0x100u : 0u) | k;
                expect_val = true; p++;
            } else {
                // Hard construct (decl/for/switch/goto/etc.) -> delegate 1 stmt
                ctx->mop_count = mc; p = lower_stmt_scalar(ctx, kinds, datas, p, e); mc = ctx->mop_count;
                vsp = 0; osp = 0; pdepth = 0; expect_val = true;
            }
        }
        ctx->mop_count = mc;
        ctx->fast_toks += ctx->fn_count[fi];
    }
    encode_mops_avx512(ctx);
}

// ---- Exact Parity Verification Battery (Including Tier 0-3 calls, [], if/while, nested, right-assoc, unary, LHS-assign folding) ----
static int verify_parity(ProtoCtx *ctx) {
    int errs = 0;
    for (uint32_t id = 1; id <= 12; id++)
        ctx->binds[id] = (uint64_t)(5u | 0x10u | ((uint32_t)CLS_I32 << 8)) | ((uint64_t)(uint32_t)(-8 * (int32_t)id) << 32);

    // Battery A: Arithmetic, right-assoc, parens, unary (LHS leaf of '=' folded into STORE_DISP!)
    {
        uint8_t tk[64] = {
            TK_IDENT, TK_ASSIGN, TK_IDENT, TK_PLUS, TK_IDENT, TK_STAR, TK_INT, TK_SEMI,
            TK_IDENT, TK_ASSIGN, TK_IDENT, TK_ASSIGN, TK_IDENT, TK_SEMI,
            TK_IDENT, TK_ASSIGN, TK_LPAREN, TK_IDENT, TK_PLUS, TK_IDENT, TK_RPAREN, TK_STAR, TK_LPAREN, TK_IDENT, TK_MINUS, TK_IDENT, TK_RPAREN, TK_SEMI,
            TK_IDENT, TK_ASSIGN, TK_MINUS, TK_MINUS, TK_IDENT, TK_SEMI
        };
        uint32_t td[64] = { 1,0,2,0,3,0,2,0, 4,0,5,0,6,0, 1,0,0,2,0,3,0,0,0,4,0,5,0,0, 4,0,0,0,5,0 };
        uint8_t exp[21] = {
            MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_MOV_RI32, MOP_IMUL_RR, MOP_ADD_RR, MOP_STORE_DISP,
            MOP_LOAD_DISP, MOP_STORE_DISP, MOP_STORE_DISP,
            MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_ADD_RR, MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_SUB_RR, MOP_IMUL_RR, MOP_STORE_DISP,
            MOP_LOAD_DISP, MOP_SUB_RR, MOP_SUB_RR, MOP_STORE_DISP
        };
        ctx->mop_count = 0;
        compile_rwc64_full(ctx, tk, td, 0, 34, false);
        if (ctx->mop_count != 21) { fprintf(stderr, "VERIFY A FAIL: mops=%u exp 21\n", ctx->mop_count); errs++; }
        else for (uint32_t i = 0; i < 21; i++) if ((ctx->mops[i] & 63u) != exp[i]) {
            fprintf(stderr, "VERIFY A[%u] FAIL: got=%u exp=%u\n", i, (uint32_t)(ctx->mops[i] & 63u), exp[i]); errs++;
        }
        uint64_t saved[32]; memcpy(saved, ctx->mops, 21 * 8);
        ctx->mop_count = 0; compile_rwc64_full(ctx, tk, td, 0, 34, true);
        if (ctx->mop_count != 21 || memcmp(ctx->mops, saved, 21 * 8) != 0) {
            fprintf(stderr, "VERIFY A1P FAIL on Battery A\n"); errs++;
        }
    }

    // Battery B: Tier 1-3 (if(a==b) return 0; c = d + fn(x, y[i]); fn();)
    {
        uint8_t tk[64] = {
            TK_KW_IF, TK_LPAREN, TK_IDENT, TK_EQ, TK_IDENT, TK_RPAREN, TK_KW_RETURN, TK_INT, TK_SEMI,
            TK_IDENT, TK_ASSIGN, TK_IDENT, TK_PLUS, TK_IDENT, TK_LPAREN, TK_IDENT, TK_COMMA, TK_IDENT, TK_LBRACKET, TK_IDENT, TK_RBRACKET, TK_RPAREN, TK_SEMI,
            TK_IDENT, TK_LPAREN, TK_RPAREN, TK_SEMI
        };
        uint32_t td[64] = {
            0,0,1,0,2,0,0,0,0,
            3,0,4,0,5,0,6,0,7,0,8,0,0,0,
            5,0,0,0
        };
        uint8_t exp[18] = {
            MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_CMP_RR, MOP_JCC, MOP_MOV_RI32, MOP_RET,
            MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_LOAD_DISP, MOP_ADD_RR, MOP_MOV_RR, MOP_CALL, MOP_ADD_RR, MOP_STORE_DISP,
            MOP_LOAD_DISP, MOP_CALL
        };
        ctx->mop_count = 0;
        compile_rwc64_full(ctx, tk, td, 0, 27, false);
        if (ctx->mop_count != 18) { fprintf(stderr, "VERIFY B FAIL: mops=%u exp 18\n", ctx->mop_count); errs++; }
        else for (uint32_t i = 0; i < 18; i++) if ((ctx->mops[i] & 63u) != exp[i]) {
            fprintf(stderr, "VERIFY B[%u] FAIL: got=%u exp=%u\n", i, (uint32_t)(ctx->mops[i] & 63u), exp[i]); errs++;
        }
        uint64_t saved[32]; memcpy(saved, ctx->mops, 18 * 8);
        ctx->mop_count = 0; compile_rwc64_full(ctx, tk, td, 0, 27, true);
        if (ctx->mop_count != 18 || memcmp(ctx->mops, saved, 18 * 8) != 0) {
            fprintf(stderr, "VERIFY A1P FAIL on Battery B\n"); errs++;
        }
    }
    memcpy(ctx->binds, ctx->base_binds, ctx->max_idents * sizeof(ProtoBind));
    return errs;
}

// ---- Synthetic Adversarial Stress Builder (tests what BREAKS each architecture!) ----
static void build_adversarial(ProtoCtx *ctx, const char *kind) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->max_idents = 4096u;
    ctx->base_binds = calloc(ctx->max_idents, sizeof(ProtoBind));
    ctx->binds = calloc(ctx->max_idents, sizeof(ProtoBind));
    for (uint32_t i = 0; i < ctx->max_idents; i++)
        ctx->base_binds[i] = (uint64_t)(5u | 0x10u | ((uint32_t)CLS_I32 << 8) | ((uint32_t)((i & 7u) + 1u) << 16))
                           | ((uint64_t)(uint32_t)(-8 * (int32_t)(i & 63u)) << 32);
    memcpy(ctx->binds, ctx->base_binds, ctx->max_idents * sizeof(ProtoBind));
    ctx->member_ht_mask = 1023u;
    ctx->member_ht = calloc(1024u, sizeof(MemberBacking));
    for (uint32_t s = 1; s <= 8; s++) for (uint32_t f = 1; f <= 32; f++) {
        uint32_t key = (s << 17) | f;
        uint32_t idx = ((s * 2654435761u) ^ (f * 2246822519u)) & 1023u;
        while (ctx->member_ht[idx].key) idx = (idx + 1u) & 1023u;
        ctx->member_ht[idx] = (MemberBacking){ key, (uint16_t)((s & 7u) + 1u), CLS_PTR, 0, (int32_t)(f * 8) };
    }

    uint32_t n_toks = 500000u;
    size_t sz_k = ((size_t)n_toks + 319u) & ~(size_t)63u;
    size_t sz_d = (((size_t)n_toks + 256u) * 4u + 63u) & ~(size_t)63u;
    ctx->tok_kind = aligned_alloc(64, sz_k);
    ctx->tok_data = aligned_alloc(64, sz_d);
    memset(ctx->tok_kind, 0, sz_k);
    memset(ctx->tok_data, 0, sz_d);

    uint32_t p = 0;
    if (strcmp(kind, "adv_deep") == 0) {
        while (p + 48 < n_toks) {
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = (p & 31u) + 1u; p++;
            ctx->tok_kind[p++] = TK_ASSIGN;
            for (int d = 0; d < 8; d++) {
                ctx->tok_kind[p++] = TK_LPAREN;
                ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = ((p + (uint32_t)d) & 31u) + 1u; p++;
                ctx->tok_kind[p++] = (d & 1) ? TK_PLUS : TK_STAR;
            }
            ctx->tok_kind[p] = TK_INT; ctx->tok_data[p] = 7; p++;
            for (int d = 0; d < 8; d++) ctx->tok_kind[p++] = TK_RPAREN;
            ctx->tok_kind[p++] = TK_SEMI;
        }
    } else if (strcmp(kind, "adv_long90") == 0) {
        while (p + 96 < n_toks) {
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = 1; p++;
            ctx->tok_kind[p++] = TK_ASSIGN;
            for (int i = 0; i < 42; i++) {
                ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = ((uint32_t)i & 31u) + 2u; p++;
                ctx->tok_kind[p++] = (i & 1) ? TK_PLUS : TK_BITOR;
            }
            ctx->tok_kind[p] = TK_INT; ctx->tok_data[p] = 1; p++;
            ctx->tok_kind[p++] = TK_SEMI;
        }
    } else if (strcmp(kind, "adv_switch") == 0) {
        while (p + 32 < n_toks) {
            ctx->tok_kind[p++] = TK_KW_CASE; ctx->tok_kind[p] = TK_INT; ctx->tok_data[p] = p; p++; ctx->tok_kind[p++] = TK_COLON;
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = 1; p++; ctx->tok_kind[p++] = TK_ASSIGN;
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = 2; p++; ctx->tok_kind[p++] = TK_PLUS;
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = 3; p++; ctx->tok_kind[p++] = TK_SEMI;
            ctx->tok_kind[p++] = TK_KW_BREAK; ctx->tok_kind[p++] = TK_SEMI;
        }
    } else if (strcmp(kind, "adv_chain4") == 0) {
        while (p + 20 < n_toks) {
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = 1; p++;
            for (int h = 0; h < 3; h++) { ctx->tok_kind[p++] = TK_ARROW; ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = ((uint32_t)h + 2u); p++; }
            ctx->tok_kind[p++] = TK_ASSIGN;
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = 2; p++;
            for (int h = 0; h < 3; h++) { ctx->tok_kind[p++] = TK_ARROW; ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = ((uint32_t)h + 5u); p++; }
            ctx->tok_kind[p++] = TK_SEMI;
        }
    } else {
        while (p + 12 < n_toks) {
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = (p & 15u) + 1u; p++;
            ctx->tok_kind[p++] = TK_ASSIGN;
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = ((p + 1u) & 15u) + 1u; p++;
            ctx->tok_kind[p++] = TK_PLUS;
            ctx->tok_kind[p] = TK_IDENT; ctx->tok_data[p] = ((p + 2u) & 15u) + 1u; p++;
            ctx->tok_kind[p++] = TK_STAR;
            ctx->tok_kind[p] = TK_INT; ctx->tok_data[p] = 3; p++;
            ctx->tok_kind[p++] = TK_SEMI;
        }
    }
    ctx->n_toks = p;
    ctx->n_funcs = 1;
    ctx->fn_start = calloc(1, 4); ctx->fn_count = malloc(4); ctx->fn_count[0] = p;
    ctx->fn_nparams = calloc(1, 2);
    ctx->fn_param_ids = calloc(1, sizeof(*ctx->fn_param_ids));
    ctx->fn_param_cls = calloc(1, sizeof(*ctx->fn_param_cls));
    ctx->fn_param_sid = calloc(1, sizeof(*ctx->fn_param_sid));
    ctx->mop_cap = 8192u; ctx->mops = aligned_alloc(64, ctx->mop_cap * 8u);
    ctx->text_cap = 8u << 20; ctx->text = aligned_alloc(64, ctx->text_cap);
}

static bool load_wfr(ProtoCtx *ctx, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return false; }
    WfRecFileHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1) { fclose(f); return false; }
    WfRecFunc *funcs = malloc((size_t)hdr.n_funcs * sizeof(WfRecFunc));
    WfRecSym *syms = malloc((size_t)hdr.n_syms * sizeof(WfRecSym));
    WfRecStruct *structs = malloc((size_t)hdr.n_structs * sizeof(WfRecStruct));
    WfRecField *fields = malloc((size_t)hdr.n_fields * sizeof(WfRecField));
    WfRecTok *toks = malloc((size_t)hdr.n_toks * sizeof(WfRecTok));
    if (fread(funcs, sizeof(WfRecFunc), hdr.n_funcs, f) != hdr.n_funcs) {}
    if (fread(syms, sizeof(WfRecSym), hdr.n_syms, f) != hdr.n_syms) {}
    if (fread(structs, sizeof(WfRecStruct), hdr.n_structs, f) != hdr.n_structs) {}
    if (fread(fields, sizeof(WfRecField), hdr.n_fields, f) != hdr.n_fields) {}
    if (fread(toks, sizeof(WfRecTok), hdr.n_toks, f) != hdr.n_toks) {}
    fclose(f);

    ctx->n_funcs = hdr.n_funcs; ctx->n_toks = hdr.n_toks; ctx->max_idents = hdr.n_idents + 4096u;
    size_t sz_k = ((size_t)hdr.n_toks + 319u) & ~(size_t)63u;
    size_t sz_d = (((size_t)hdr.n_toks + 256u) * 4u + 63u) & ~(size_t)63u;
    ctx->tok_kind = aligned_alloc(64, sz_k);
    ctx->tok_data = aligned_alloc(64, sz_d);
    memset(ctx->tok_kind, 0, sz_k);
    memset(ctx->tok_data, 0, sz_d);
    for (uint32_t i = 0; i < hdr.n_toks; i++) { ctx->tok_kind[i] = toks[i].kind; ctx->tok_data[i] = toks[i].data; }
    ctx->fn_start = malloc(hdr.n_funcs * 4u); ctx->fn_count = malloc(hdr.n_funcs * 4u);
    ctx->fn_nparams = malloc(hdr.n_funcs * 2u);
    ctx->fn_param_ids = malloc(hdr.n_funcs * sizeof(*ctx->fn_param_ids));
    ctx->fn_param_cls = malloc(hdr.n_funcs * sizeof(*ctx->fn_param_cls));
    ctx->fn_param_sid = malloc(hdr.n_funcs * sizeof(*ctx->fn_param_sid));
    for (uint32_t i = 0; i < hdr.n_funcs; i++) {
        ctx->fn_start[i] = funcs[i].tok_start; ctx->fn_count[i] = funcs[i].tok_count;
        ctx->fn_nparams[i] = funcs[i].nparams;
        for (uint32_t j = 0; j < WF_MAX_PARAMS; j++) {
            ctx->fn_param_ids[i][j] = funcs[i].param_ids[j];
            ctx->fn_param_cls[i][j] = wf_ty_to_cls(funcs[i].param_tys[j]);
            ctx->fn_param_sid[i][j] = (uint16_t)((funcs[i].param_tys[j] >> 8) & 0x1fffu);
        }
    }
    ctx->base_binds = calloc(ctx->max_idents, sizeof(ProtoBind));
    ctx->binds = calloc(ctx->max_idents, sizeof(ProtoBind));
    for (uint32_t i = 0; i < ctx->max_idents; i++) ctx->base_binds[i] = (uint64_t)(5u | 0x10u | ((uint32_t)CLS_I32 << 8));
    for (uint32_t i = 0; i < hdr.n_syms; i++) {
        uint32_t id = syms[i].ident_id;
        if (id >= ctx->max_idents) continue;
        uint8_t cls = wf_ty_to_cls(syms[i].ty);
        uint16_t sid = (uint16_t)((syms[i].ty >> 8) & 0x1fffu);
        uint8_t fl = (syms[i].kind == 4u) ? 0x40u : ((syms[i].kind == 5u) ? 0x20u : 0x10u);
        ctx->base_binds[id] = (uint64_t)(5u | fl | ((uint32_t)cls << 8) | ((uint32_t)sid << 16))
                            | ((uint64_t)(uint32_t)(int32_t)syms[i].val << 32);
    }
    memcpy(ctx->binds, ctx->base_binds, ctx->max_idents * sizeof(ProtoBind));

    uint32_t cap = 16384u; while (cap < hdr.n_fields * 2u) cap <<= 1;
    ctx->member_ht = calloc(cap, sizeof(MemberBacking)); ctx->member_ht_mask = cap - 1u;
    for (uint32_t si = 0; si < hdr.n_structs; si++) {
        uint32_t sid = structs[si].sid, ff = structs[si].first_field, fc = structs[si].field_count;
        for (uint32_t j = 0; j < fc && ff + j < hdr.n_fields; j++) {
            const WfRecField *fld = &fields[ff + j];
            uint32_t key = (sid << 17) | (fld->ident_id & 0x1ffffu);
            uint32_t idx = ((sid * 2654435761u) ^ (fld->ident_id * 2246822519u)) & ctx->member_ht_mask;
            while (ctx->member_ht[idx].key != 0u && ctx->member_ht[idx].key != key) idx = (idx + 1u) & ctx->member_ht_mask;
            ctx->member_ht[idx] = (MemberBacking){ key, (uint16_t)((fld->ty >> 8) & 0x1fffu), wf_ty_to_cls(fld->ty), 0, (int32_t)fld->byte_off };
        }
    }
    ctx->mop_cap = 8192u; ctx->mops = aligned_alloc(64, ctx->mop_cap * 8u);
    ctx->text_cap = 8u << 20; ctx->text = aligned_alloc(64, ctx->text_cap);
    free(funcs); free(syms); free(structs); free(fields); free(toks);
    return true;
}

static uint64_t now_ns(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static void run_arm(ProtoCtx *ctx, int ai) {
    if (ai == 0) run_a5_compact(ctx);
    else if (ai == 1) run_a1_driver(ctx, false);
    else if (ai == 2) run_a1_driver(ctx, true);
    else if (ai == 3) run_a3_col512(ctx);
    else if (ai == 4) run_a4_stencil256(ctx);
    else run_a7_shunt_lut(ctx);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s <wfr_path|adv_deep|adv_long90|adv_switch|adv_chain4|adv_ideal> <verify|a5|a1|a1p|a3|a4|a7|all> [reps]\n", argv[0]);
        return 1;
    }
    init_luts();
    ProtoCtx ctx; memset(&ctx, 0, sizeof(ctx));
    if (strncmp(argv[1], "adv_", 4) == 0) build_adversarial(&ctx, argv[1]);
    else if (!load_wfr(&ctx, argv[1])) return 1;

    if (verify_parity(&ctx) != 0) return 2;
    if (strcmp(argv[2], "verify") == 0) {
        printf("VERIFY_V2 OK (%s: funcs=%u toks=%u)\n", argv[1], ctx.n_funcs, ctx.n_toks);
        return 0;
    }
    train_oracle_stencils(&ctx);

    int reps = (argc >= 4) ? atoi(argv[3]) : 5;
    const char *arm = argv[2];
    const char *arms[6] = { "a5", "a1", "a1p", "a3", "a4", "a7" };
    for (int ai = 0; ai < 6; ai++) {
        if (strcmp(arm, "all") != 0 && strcmp(arm, arms[ai]) != 0) continue;
        memcpy(ctx.binds, ctx.base_binds, ctx.max_idents * sizeof(ProtoBind));
        memset(ctx.member_l1, 0, sizeof(ctx.member_l1));
        run_arm(&ctx, ai); // warmup

        uint64_t best_ns = UINT64_MAX;
        for (int r = 0; r < reps; r++) {
            memcpy(ctx.binds, ctx.base_binds, ctx.max_idents * sizeof(ProtoBind));
            memset(ctx.member_l1, 0, sizeof(ctx.member_l1));
            uint64_t t0 = now_ns();
            run_arm(&ctx, ai);
            uint64_t dt = now_ns() - t0;
            if (dt < best_ns) best_ns = dt;
        }
        double ms = (double)best_ns / 1e6;
        double ns_tok = (double)best_ns / (double)ctx.n_toks;
        double cov = 100.0 * (double)ctx.fast_toks / (double)(ctx.fast_toks + ctx.fallback_toks + 1);
        printf("%-18s arm=%-3s best=%7.3f ms  %5.2f ns/tok  fast=%5.1f%%  text=%7u B",
               argv[1], arms[ai], ms, ns_tok, cov, ctx.text_used);
        if (ai == 1 || ai == 2) {
            double avg_w = ctx.windows_run ? (double)ctx.fast_toks / (double)ctx.windows_run : 0.0;
            printf("  wins=%5lu(%.1f tok/w)  near=%.2f  c16=%lu/%lu",
                   ctx.windows_run, avg_w,
                   ctx.windows_run ? (double)ctx.nearest_iters / ctx.windows_run : 0.0,
                   ctx.chunk16_wins, ctx.chunk16_wins + ctx.fullsort_wins);
        }
        if (ai == 4) printf("  hits=%lu/%lu(%.1f%%)", ctx.stencil_hits, ctx.stencil_hits + ctx.stencil_misses,
                            100.0 * ctx.stencil_hits / (double)(ctx.stencil_hits + ctx.stencil_misses + 1));
        printf("\n");
    }
    return 0;
}
