// Data-parallel parse of C function bodies, version 2: tokens -> postfix node records and a (height, class) schedule.
// Research prototype for #4961.
//
//   L1  kinds -> 24 bit-planes per 64 tokens: byte tables, then one GF(2) 8x8 transpose per 8 planes (no mask compares)
//   L2  grammar on 64-bit words: casts, control parens, declarations, prefix/infix/postfix; two context planes out
//   L3  planes -> context bytes (transpose back); classes and binding keys from tables indexed by (kind group, context);
//       depth by a byte prefix sum
//   X   extents: nearest token to the right whose left key <= an operator's right key (range minima, binary descent)
//   B   calls and arguments from the extents of their openers and commas
//   R   postfix ranks: histogram of reductions, prefix sum, reverse placement
//   H   heights by in-register relaxation over 64 nodes at a time
//   S   counting sort of operator nodes by (height, class)
#include <immintrin.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define WFB_MAX_TOK 65536u
#define WFB_PAD 192u
#define WFB_MAX_CALL 16384u
#define WFB_CALL_ARGS 8u
#define WFB_KEYS 256u

enum
{
    // Leaves (own nodes, height 0).
    C_NONE = 0,
    C_ID,
    C_INT,
    C_STR,
    C_I64,
    C_FLT,
    C_DNAME, // declared name with an initializer
    C_SIZET, // sizeof(type), at its closing paren
    C_RARE,
    // Own nodes with operands.
    C_ARG,    // argument separator of a call
    C_MEMB,   // .name or ->name, at the name
    C_INDEX,  // at the closing bracket
    C_CALL,   // at the closing paren
    C_POST,   // postfix ++ and --
    C_SCPUSH, // && and || after their left operand
    C_QPUSH,  // ? after the condition
    C_CPUSH,  // : after the true operand
    C_COND,   // closing paren of if/while/for/switch
    // Reducers with two operands.
    C_ASG,
    C_CASG,
    C_ALU, // + - * & | ^
    C_CMP,
    C_SHIFT,
    C_DIV, // / %
    C_SCRED,
    C_TRED,
    C_INIT, // `=` of a declarator
    // Reducers with one operand.
    C_NEG, // - ~
    C_LNOT,
    C_UPLUS,
    C_DEREF,
    C_ADDR,
    C_PRE, // prefix ++ and --
    C_CAST,
    C_SIZEOF,
    C_RETURN,
    C_COUNT,
};
#define C_FIRST_OP C_ARG
#define C_FIRST_UNARY C_NEG
// Schedule key: (height - 1) * 28 + (class - C_FIRST_OP) for heights 1..9, 255 above.
#define WFB_KSTRIDE 28u
_Static_assert(C_COUNT - C_FIRST_OP <= WFB_KSTRIDE, "a schedule key holds every operator class");

typedef unsigned long long wfb_u64;

typedef struct WfbPlanes
{
    uint64_t w[24];
} WfbPlanes;

enum
{
    PA_ID = 0, PA_LP, PA_RP, PA_VAL, PA_TK, PA_BR, PA_SM, PA_CM,
    PB_ST = 8, PB_AM, PB_PO, PB_INC, PB_IX, PB_EQ, PB_MB, PB_CT,
    PC_LK = 16, PC_RK, PC_QC, PC_SZ, PC_SC, PC_CDG, PC_RET, PC_FOR,
};

typedef struct WfbBatch
{
    const uint8_t* kind;  // readable from -64 to n + WFB_PAD
    const uint8_t* pdep;  // paren depth, a closer has its opener's outside depth
    const uint32_t* data;
    const uint64_t* binds;
    uint32_t n; // a multiple of 64

    WfbPlanes* pl;
    uint64_t* tdm;
    uint64_t* begin;
    uint8_t* depth;
    uint8_t* lbp;
    uint8_t* rbp;
    uint8_t* ocls;
    uint8_t* rcls;
    uint8_t* off;
    uint8_t* mins[6];
    uint16_t* base;
    uint16_t* lt;   // commas: the separator or opener before them
    uint16_t* cidx; // call closers: the call's number

    uint16_t* rd; // reducers
    uint16_t* re; // their ends
    uint32_t nrd;
    uint16_t* ow; // own nodes with one operand
    uint32_t now;
    uint16_t* lf; // leaves
    uint32_t nlf;
    uint16_t* cal; // call openers
    uint32_t ncal;
    uint16_t* cma; // commas
    uint32_t ncma;
    uint16_t* ixo; // index openers
    uint16_t* ixe; // their closers
    uint32_t nixo;
    uint16_t* cand;
    uint16_t* szt; // sizeof(type) closers
    uint32_t nszt;

    uint32_t ncall;
    uint16_t* copen;
    uint16_t* cclose;
    uint16_t* psep;
    uint8_t* cnarg;
    uint16_t* cend; // WFB_CALL_ARGS per call: where each argument ends

    uint32_t nn;
    uint32_t* rec; // token | class << 16 | left distance << 24, by rank
    uint8_t* nh;   // height by rank, one guard block in front
    uint8_t* key;  // schedule key of each operator, in postfix order
    uint16_t* ops;
    uint32_t nop;
    uint16_t* order;
    uint32_t bucket[WFB_KEYS + 1u];
    uint32_t longs;
    uint32_t fars;
} WfbBatch;

static const uint8_t wfb_ta[128] __attribute__((aligned(64))) = {
    [1] = 1u << 0,
    [16] = 1u << 1,
    [17] = 1u << 2,
    [2 ... 7] = 1u << 3,
    [21] = 1u << 3,
    [64 ... 81] = 1u << 4,
    [95 ... 99] = 1u << 4,
    [106 ... 111] = 1u << 4,
    [18 ... 19] = 1u << 5,
    [84] = 1u << 5,
    [87] = 1u << 5,
    [22] = 1u << 6,
    [23] = 1u << 7,
};

static const uint8_t wfb_tb[128] __attribute__((aligned(64))) = {
    [58] = 1u << 0,
    [47] = 1u << 1,
    [56 ... 57] = 1u << 1,
    [28] = 1u << 2,
    [61] = 1u << 2,
    [62 ... 63] = 1u << 3,
    [33 ... 46] = 1u << 4,
    [48 ... 55] = 1u << 4,
    [59 ... 60] = 1u << 4,
    [32] = 1u << 5,
    [26 ... 27] = 1u << 6,
    [83] = 1u << 7,
    [85] = 1u << 7,
    [86] = 1u << 7,
    [90] = 1u << 7,
};

static const uint8_t wfb_tc[128] __attribute__((aligned(64))) = {
    [20] = 1u << 0,
    [21] = 1u << 1,
    [24 ... 25] = 1u << 2,
    [93] = 1u << 3,
    [43 ... 44] = 1u << 4,
    [91 ... 92] = 1u << 5,
    [94] = 1u << 5,
    [82] = 1u << 6,
    [86] = 1u << 7,
};

enum
{
    G_NONE = 0, G_ID, G_INT, G_STR, G_I64, G_FLT, G_RP, G_RK, G_TERM, G_COMMA, G_COLON, G_QUEST, G_BNOT, G_LNOT, G_EQ, G_OPASG,
    G_LOR, G_LAND, G_BOR, G_BXOR, G_AMP, G_EQNE, G_REL, G_SHIFT, G_PLUS, G_MINUS, G_STAR, G_DIVMOD, G_INC, G_DEC, G_RETURN, G_SIZEOF,
};

static const uint8_t wfb_tg[128] __attribute__((aligned(64))) = {
    [1] = G_ID, [2] = G_INT, [3] = G_STR, [4] = G_INT, [5] = G_I64, [6] = G_FLT, [17] = G_RP, [18] = G_TERM, [19] = G_TERM, [21] = G_RK,
    [22] = G_TERM, [23] = G_COMMA, [24] = G_COLON, [25] = G_QUEST, [28] = G_BNOT, [32] = G_EQ, [33 ... 42] = G_OPASG, [43] = G_LOR,
    [44] = G_LAND, [45] = G_BOR, [46] = G_BXOR, [47] = G_AMP, [48 ... 49] = G_EQNE, [50 ... 53] = G_REL, [54 ... 55] = G_SHIFT,
    [56] = G_PLUS, [57] = G_MINUS, [58] = G_STAR, [59 ... 60] = G_DIVMOD, [61] = G_LNOT, [62] = G_DEC, [63] = G_INC, [82] = G_RETURN,
    [93] = G_SIZEOF};

// Tables by (group | context << 5). Contexts: 0 value or infix, 1 prefix / member / control paren / statement colon,
// 2 declared name / initializer / cast paren, 3 no node (types, declarators, labels).
#define X1(g) ((g) + 32)
#define X2(g) ((g) + 64)
#define X3(g) ((g) + 96)
static const uint8_t wfb_oc[128] __attribute__((aligned(64))) = {
    [G_ID] = C_ID, [X1(G_ID)] = C_MEMB, [X2(G_ID)] = C_DNAME, [G_INT] = C_INT, [G_STR] = C_STR, [G_I64] = C_I64, [G_FLT] = C_FLT,
    [X1(G_RP)] = C_COND, [G_RK] = C_INDEX, [G_COLON] = C_CPUSH, [G_QUEST] = C_QPUSH, [G_LOR] = C_SCPUSH, [G_LAND] = C_SCPUSH,
    [G_INC] = C_POST, [G_DEC] = C_POST};
static const uint8_t wfb_rc[128] __attribute__((aligned(64))) = {
    [X2(G_RP)] = C_CAST, [G_COLON] = C_TRED, [G_BNOT] = C_NEG, [X1(G_BNOT)] = C_NEG, [G_LNOT] = C_LNOT, [X1(G_LNOT)] = C_LNOT,
    [G_EQ] = C_ASG, [X2(G_EQ)] = C_INIT, [G_OPASG] = C_CASG, [G_LOR] = C_SCRED, [G_LAND] = C_SCRED, [G_BOR] = C_ALU, [G_BXOR] = C_ALU,
    [G_AMP] = C_ALU, [X1(G_AMP)] = C_ADDR, [G_EQNE] = C_CMP, [G_REL] = C_CMP, [G_SHIFT] = C_SHIFT, [G_PLUS] = C_ALU, [X1(G_PLUS)] = C_UPLUS,
    [G_MINUS] = C_ALU, [X1(G_MINUS)] = C_NEG, [G_STAR] = C_ALU, [X1(G_STAR)] = C_DEREF, [G_DIVMOD] = C_DIV, [X1(G_INC)] = C_PRE,
    [X1(G_DEC)] = C_PRE, [X1(G_RETURN)] = C_RETURN, [X1(G_SIZEOF)] = C_SIZEOF};
static const uint8_t wfb_lb[128] __attribute__((aligned(64))) = {
    [0 ... 5] = 255u, [G_RP] = 0u, [G_RK] = 0u, [G_TERM] = 0u, [G_COMMA] = 1u, [G_COLON] = 0u, [G_QUEST] = 3u, [G_BNOT] = 255u,
    [G_LNOT] = 255u, [G_EQ] = 2u, [G_OPASG] = 2u, [G_LOR] = 4u, [G_LAND] = 5u, [G_BOR] = 6u, [G_BXOR] = 7u, [G_AMP] = 8u, [G_EQNE] = 9u,
    [G_REL] = 10u, [G_SHIFT] = 11u, [G_PLUS] = 12u, [G_MINUS] = 12u, [G_STAR] = 13u, [G_DIVMOD] = 13u, [28 ... 31] = 255u,
    [32 ... 127] = 255u, [X1(G_RP)] = 0u, [X1(G_TERM)] = 0u, [X2(G_TERM)] = 0u, [X3(G_TERM)] = 0u, [X1(G_COLON)] = 0u};
// Added to depth * 16: openers look for their closer one level in; casts and ternary colons sit one level in themselves.
static const uint8_t wfb_rb[128] __attribute__((aligned(64))) = {
    [G_NONE] = 16u, [X1(G_NONE)] = 16u, [X2(G_NONE)] = 16u, [X3(G_NONE)] = 16u, [G_COMMA] = 0u, [G_COLON] = 242u, [G_QUEST] = 16u,
    [G_BNOT] = 14u, [X1(G_BNOT)] = 14u, [G_LNOT] = 14u, [X1(G_LNOT)] = 14u, [G_EQ] = 1u, [X2(G_EQ)] = 1u, [G_OPASG] = 1u, [G_LOR] = 3u,
    [G_LAND] = 4u, [G_BOR] = 6u, [G_BXOR] = 7u, [G_AMP] = 8u, [X1(G_AMP)] = 14u, [G_EQNE] = 9u, [G_REL] = 10u, [G_SHIFT] = 11u,
    [G_PLUS] = 12u, [X1(G_PLUS)] = 14u, [G_MINUS] = 12u, [X1(G_MINUS)] = 14u, [G_STAR] = 13u, [X1(G_STAR)] = 14u, [G_DIVMOD] = 13u,
    [X1(G_INC)] = 14u, [X1(G_DEC)] = 14u, [X1(G_RETURN)] = 0u, [X1(G_SIZEOF)] = 14u, [X2(G_RP)] = 254u};

static const uint8_t wfb_iota[64] __attribute__((aligned(64))) = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63};
static const uint8_t wfb_t8x8[64] __attribute__((aligned(64))) = {
    0, 8, 16, 24, 32, 40, 48, 56, 1, 9, 17, 25, 33, 41, 49, 57, 2, 10, 18, 26, 34, 42, 50, 58, 3, 11, 19, 27, 35, 43, 51, 59,
    4, 12, 20, 28, 36, 44, 52, 60, 5, 13, 21, 29, 37, 45, 53, 61, 6, 14, 22, 30, 38, 46, 54, 62, 7, 15, 23, 31, 39, 47, 55, 63};
static const uint8_t wfb_t8x8r[64] __attribute__((aligned(64))) = {
    56, 48, 40, 32, 24, 16, 8, 0, 57, 49, 41, 33, 25, 17, 9, 1, 58, 50, 42, 34, 26, 18, 10, 2, 59, 51, 43, 35, 27, 19, 11, 3,
    60, 52, 44, 36, 28, 20, 12, 4, 61, 53, 45, 37, 29, 21, 13, 5, 62, 54, 46, 38, 30, 22, 14, 6, 63, 55, 47, 39, 31, 23, 15, 7};

#define WFB_INLINE static inline __attribute__((always_inline))

WFB_INLINE __m512i wfb_ld(const uint8_t* t)
{
    return _mm512_load_si512((const void*)t);
}

WFB_INLINE uint64_t wfb_scan(uint64_t m, uint64_t c, unsigned char* carry)
{
    wfb_u64 s;
    *carry = _addcarry_u64(*carry, m, c, &s);
    return (uint64_t)s & ~c;
}

WFB_INLINE uint64_t wfb_span(uint64_t start, uint64_t end, unsigned char* borrow)
{
    wfb_u64 s;
    *borrow = _subborrow_u64(*borrow, end, start, &s);
    return (uint64_t)s;
}

WFB_INLINE uint64_t wfb_prev(uint64_t m, uint64_t* carry)
{
    const uint64_t r = (m << 1) | *carry;
    *carry = m >> 63;
    return r;
}

WFB_INLINE __m512i wfb_scan8(__m512i v)
{
    const __m512i z = _mm512_setzero_si512();
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 1));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 2));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 4));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 8));
    __m512i t = _mm512_shuffle_epi8(v, _mm512_set1_epi8(15));
    t = _mm512_alignr_epi64(t, z, 6);
    t = _mm512_add_epi8(t, _mm512_alignr_epi64(t, z, 6));
    t = _mm512_add_epi8(t, _mm512_alignr_epi64(t, z, 4));
    return _mm512_add_epi8(v, t);
}

WFB_INLINE uint32_t wfb_emit_pos(uint16_t* out, uint32_t n, uint64_t m, uint32_t base)
{
    const __m512i c = _mm512_maskz_compress_epi8((__mmask64)m, wfb_ld(wfb_iota));
    const __m512i b = _mm512_set1_epi16((short)base);
    const uint32_t cnt = (uint32_t)__builtin_popcountll(m);
    _mm512_storeu_si512((void*)(out + n), _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_castsi512_si256(c)), b));
    if (__builtin_expect(cnt > 32u, 0))
    {
        _mm512_storeu_si512((void*)(out + n + 32u), _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(c, 1)), b));
    }
    return n + cnt;
}

// Up to four positions without a branch; more in a loop.
WFB_INLINE uint32_t wfb_emit_few(uint16_t* out, uint32_t n, uint64_t m, uint32_t base)
{
    const uint32_t cnt = (uint32_t)__builtin_popcountll(m);
    out[n] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    m = _blsr_u64(m);
    out[n + 1u] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    m = _blsr_u64(m);
    out[n + 2u] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    m = _blsr_u64(m);
    out[n + 3u] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
    if (__builtin_expect(cnt > 4u, 0))
    {
        uint32_t at = n + 4u;
        for (m = _blsr_u64(m); m != 0u; m = _blsr_u64(m))
        {
            out[at++] = (uint16_t)(base + (uint32_t)_tzcnt_u64(m));
        }
    }
    return n + cnt;
}

// L1.
static void wfb_planes(WfbBatch* b)
{
    const uint8_t* const kind = b->kind;
    const uint32_t blocks = b->n >> 6;
    const __m512i rev = _mm512_set1_epi64(0x0001020304050607ll);
    const __m512i rev16 = _mm512_add_epi8(rev, _mm512_set4_epi32(0x08080808, 0x08080808, 0, 0));
    const __m512i bits = _mm512_set1_epi64((long long)0x8040201008040201ull);
    const __m512i tr = wfb_ld(wfb_t8x8);
    const __m512i a0 = wfb_ld(wfb_ta), a1 = wfb_ld(wfb_ta + 64), b0 = wfb_ld(wfb_tb), b1 = wfb_ld(wfb_tb + 64), c0 = wfb_ld(wfb_tc), c1 = wfb_ld(wfb_tc + 64);
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const __m512i k = _mm512_shuffle_epi8(_mm512_load_si512((const void*)(kind + ((size_t)w << 6))), rev16);
        const __m512i fa = _mm512_permutex2var_epi8(a0, k, a1);
        const __m512i fb = _mm512_permutex2var_epi8(b0, k, b1);
        const __m512i fc = _mm512_permutex2var_epi8(c0, k, c1);
        _mm512_store_si512((void*)(b->pl[w].w), _mm512_permutexvar_epi8(tr, _mm512_gf2p8affine_epi64_epi8(bits, fa, 0)));
        _mm512_store_si512((void*)(b->pl[w].w + 8), _mm512_permutexvar_epi8(tr, _mm512_gf2p8affine_epi64_epi8(bits, fb, 0)));
        _mm512_store_si512((void*)(b->pl[w].w + 16), _mm512_permutexvar_epi8(tr, _mm512_gf2p8affine_epi64_epi8(bits, fc, 0)));
    }
    memset(&b->pl[blocks], 0, sizeof(WfbPlanes));
}

#define NX(i) ((c->w[i] >> 1) | (d->w[i] << 63))

// Which `( ident` tokens name a type (the only identifiers the parse must look up).
static void wfb_typedefs(WfbBatch* b)
{
    const uint32_t blocks = b->n >> 6;
    uint32_t nc = 0u;
    uint64_t p_lp = 0u;
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const WfbPlanes* const c = &b->pl[w];
        const WfbPlanes* const d = &b->pl[w + 1u];
        const uint64_t m = c->w[PA_ID] & wfb_prev(c->w[PA_LP], &p_lp) & (NX(PA_RP) | NX(PB_ST) | NX(PA_TK));
        nc = wfb_emit_few(b->cand, nc, m, w << 6);
        b->tdm[w] = 0u;
    }
    b->tdm[blocks] = 0u;
    const uint32_t* const data = b->data;
    const uint64_t* const binds = b->binds;
    for (uint32_t i = 0u; i < nc; i += 1u)
    {
        const uint32_t p = b->cand[i];
        const uint32_t v = (uint32_t)binds[data[p]];
        b->tdm[p >> 6] |= (uint64_t)((v & 0x8fu) == 7u) << (p & 63u);
    }
}

typedef struct WfbState
{
    uint64_t p_id, p_ct, p_for, p_fro, p_end, p_dsp, p_oe, p_mb, p_sz, p_str, p_cd, p_lab, p_goto;
    unsigned char c_ty, b_ty, c_ct, c_ds, b_ds, c_dc, b_dc, c_sz, c_fd, b_fd, c_case, c_q;
} WfbState;

// L2 and L3.
static void wfb_grammar(WfbBatch* b)
{
    const uint8_t* const kind = b->kind;
    const uint32_t blocks = b->n >> 6;
    WfbState s;
    memset(&s, 0, sizeof(s));
    uint32_t nrd = 0u;
    uint32_t now = 0u;
    uint32_t nlf = 0u;
    uint32_t ncal = 0u;
    uint32_t ncma = 0u;
    uint32_t nixo = 0u;
    uint32_t nszt = 0u;
    __m512i depth0 = _mm512_setzero_si512();
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const uint32_t p = w << 6;
        const WfbPlanes* const c = &b->pl[w];
        const WfbPlanes* const d = &b->pl[w + 1u];
        const uint64_t id = c->w[PA_ID];
        const uint64_t lp = c->w[PA_LP];
        const uint64_t rp = c->w[PA_RP];
        const uint64_t sm = c->w[PA_SM];
        const uint64_t br = c->w[PA_BR];
        const uint64_t cm = c->w[PA_CM];
        const uint64_t tk = c->w[PA_TK];
        const uint64_t st = c->w[PB_ST];
        const uint64_t eq = c->w[PB_EQ];
        const uint64_t lk = c->w[PC_LK];
        const uint64_t rk = c->w[PC_RK];
        const uint64_t qc = c->w[PC_QC];
        const uint64_t sz = c->w[PC_SZ];
        const uint64_t cdg = c->w[PC_CDG];
        const uint64_t p0 = (uint64_t)_mm512_testn_epi8_mask(_mm512_load_si512((const void*)(b->pdep + p)), _mm512_load_si512((const void*)(b->pdep + p)));
        const uint64_t term = sm | br;

        // Type parens and control parens.
        const uint64_t cto = lp & wfb_prev(c->w[PB_CT], &s.p_ct);
        const uint64_t n_ty = NX(PA_TK) | (b->tdm[w] >> 1) | (b->tdm[w + 1u] << 63);
        const uint64_t tyo = lp & n_ty & ~(wfb_prev(id, &s.p_id) | cto);
        const uint64_t tyc = wfb_scan(tyo, ~rp, &s.c_ty) & rp;
        const uint64_t tyr = wfb_span(tyo, tyc, &s.b_ty) | tyc;
        const uint64_t rp0 = rp & p0 & ~tyr;
        const uint64_t ctc = wfb_scan(cto, ~rp0, &s.c_ct) & rp0;

        // Conditionals, labels, case and default colons, goto targets: rare enough for a branch.
        uint64_t tern = 0u;
        uint64_t quest = 0u;
        uint64_t stcol = 0u;
        uint64_t label = 0u;
        const uint64_t cd_prev = s.p_cd | s.p_lab | s.p_goto | (uint64_t)s.c_case | (uint64_t)s.c_q;
        if (__builtin_expect((qc | cdg | cd_prev | (d->w[PC_QC] & 1u)) != 0u, 0))
        {
            const __m512i k = _mm512_load_si512((const void*)(kind + p));
            const uint64_t colon = qc & (uint64_t)_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(24));
            const uint64_t casekw = cdg & (uint64_t)_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(91));
            const uint64_t defkw = cdg & (uint64_t)_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8(92));
            const uint64_t gotokw = cdg & ~(casekw | defkw);
            quest = qc & ~colon;
            const uint64_t defcol = wfb_prev(defkw, &s.p_cd) & colon;
            const uint64_t casecol = wfb_scan(casekw, ~colon, &s.c_case) & colon;
            const uint64_t before = (term << 1) | s.p_end | ((defcol | casecol) << 1);
            const uint64_t n_colon = (colon >> 1) | ((uint64_t)(kind[p + 64u] == 24u) << 63); // a label can end its word
            const uint64_t lab = id & n_colon & before;
            const uint64_t labcol = wfb_prev(lab, &s.p_lab);
            stcol = defcol | casecol | labcol;
            wfb_u64 qsum;
            s.c_q = _addcarry_u64(s.c_q, quest, ~term, &qsum);
            tern = colon & (((uint64_t)qsum ^ ~term) | quest) & ~stcol;
            label = lab | (id & wfb_prev(gotokw, &s.p_goto));
        }

        // Statement beginnings; declarations; declarators end at `=`, `;` or a top-level comma.
        const uint64_t fro = lp & wfb_prev(c->w[PC_FOR], &s.p_for);
        const uint64_t ends = term | ctc | stcol | fro;
        const uint64_t beg = wfb_prev(ends, &s.p_end);
        const uint64_t dst = beg & (tk | (id & (NX(PA_ID) | NX(PB_ST) | NX(PA_TK))));
        const uint64_t dse = wfb_scan(dst, ~sm, &s.c_ds) & sm;
        const uint64_t dsm = wfb_span(dst, dse, &s.b_ds);
        uint64_t d0 = p0;
        if (__builtin_expect((fro | s.p_fro | (uint64_t)s.c_fd | (uint64_t)s.b_fd) != 0u, 0))
        {
            // The declarators of `for (int i = 0, n = 5;` are separated one paren in.
            const __m512i pd = _mm512_load_si512((const void*)(b->pdep + p));
            const uint64_t p1 = (uint64_t)_mm512_cmpeq_epi8_mask(pd, _mm512_set1_epi8(1));
            const uint64_t fdst = dst & wfb_prev(fro, &s.p_fro);
            const uint64_t fdse = wfb_scan(fdst, ~sm, &s.c_fd) & sm;
            d0 |= p1 & wfb_span(fdst, fdse, &s.b_fd);
        }
        const uint64_t dsp = cm & dsm & d0;
        const uint64_t dbg = dst | wfb_prev(dsp, &s.p_dsp);
        const uint64_t stop = eq | sm | dsp;
        const uint64_t stp = wfb_scan(dbg, ~stop, &s.c_dc);
        const uint64_t drg = wfb_span(dbg, stp, &s.b_dc);
        const uint64_t ini = stp & eq;
        const uint64_t dnm = drg & id & NX(PB_EQ);

        // sizeof(type) is a leaf at its paren; sizeof expr a prefix operator.
        uint64_t sze = 0u;
        uint64_t szc = 0u;
        if (__builtin_expect((sz | s.p_sz | (uint64_t)s.c_sz) != 0u, 0))
        {
            const uint64_t szo = tyo & wfb_prev(sz, &s.p_sz);
            szc = wfb_scan(szo, ~rp, &s.c_sz) & rp & ~drg;
            const uint64_t ty = tk | b->tdm[w];
            const uint64_t tyn = d->w[PA_TK] | b->tdm[w + 1u];
            sze = sz & ~(NX(PA_LP) & ((ty >> 2) | (tyn << 62))) & ~drg;
            nszt = wfb_emit_few(b->szt, nszt, szc, p);
        }

        // Prefix, infix and postfix readings.
        const uint64_t dead = tyr | drg;
        const uint64_t val = c->w[PA_VAL];
        const uint64_t oe1 = ((id | val | rp) & ~(dead | ctc | label)) | dnm | szc;
        const uint64_t inc = c->w[PB_INC];
        const uint64_t post = inc & ((oe1 << 1) | s.p_oe);
        const uint64_t oe2 = oe1 | post;
        const uint64_t poe = (oe2 << 1) | s.p_oe;
        s.p_oe = oe2 >> 63;
        const uint64_t amb = st | c->w[PB_AM];
        const uint64_t px = (amb | c->w[PB_PO] | inc) & ~(poe | dead);
        const uint64_t inf = (c->w[PB_IX] | (eq & ~ini) | (amb & poe)) & ~dead;
        const uint64_t mem = id & wfb_prev(c->w[PB_MB], &s.p_mb) & ~dead;
        const uint64_t castc = tyc & ~(szc | drg);
        const uint64_t rtx = c->w[PC_RET] & ~NX(PA_SM);
        const uint64_t lits = val & ~rk;
        const uint64_t str2 = lits & ((lits << 1) | s.p_str); // only adjacent string literals are two literals in a row
        s.p_str = lits >> 63;

        const uint64_t alt1 = px | mem | ctc | stcol | sze | rtx;
        const uint64_t alt2 = dnm | ini | castc;
        const uint64_t none = (dead & ~(alt2 | term | dsp)) | label | str2;
        const uint64_t x0 = alt1 | none;
        const uint64_t x1 = alt2 | none;
        const uint64_t opens = (lp & ~cto) | lk | quest;
        const uint64_t closes = (rp & ~ctc) | rk | tern;
        b->begin[w] = beg;

        // Event lists.
        const uint64_t live = ~dead;
        const uint64_t rdm = px | inf | castc | tern | ini | rtx | sze;
        const uint64_t owm = mem | post | ctc | ((quest | tern | c->w[PC_SC]) & live);
        const uint64_t lfm = ((id & ~mem) | (lits & ~str2)) & ~(dead | label);
        const uint64_t leaves = lfm | dnm;
        nrd = wfb_emit_pos(b->rd, nrd, rdm, p);
        now = wfb_emit_pos(b->ow, now, owm, p);
        nlf = wfb_emit_pos(b->lf, nlf, leaves, p);
        ncal = wfb_emit_few(b->cal, ncal, lp & poe & live, p);
        ncma = wfb_emit_few(b->cma, ncma, cm & live & ~dsp, p);
        nixo = wfb_emit_few(b->ixo, nixo, lk & live, p);

        // L3: planes back to bytes, classes and keys from tables, depth by prefix sum.
        const __m512i planes = _mm512_set_epi64(0, (long long)x1, (long long)x0, 0, 0, 0, (long long)closes, (long long)opens);
        const __m512i ctx = _mm512_gf2p8affine_epi64_epi8(_mm512_set1_epi64((long long)0x8040201008040201ull), _mm512_permutexvar_epi8(wfb_ld(wfb_t8x8r), planes), 0);
        const __m512i g = _mm512_permutex2var_epi8(wfb_ld(wfb_tg), _mm512_load_si512((const void*)(kind + p)), wfb_ld(wfb_tg + 64));
        const __m512i ix = _mm512_ternarylogic_epi32(g, ctx, _mm512_set1_epi8(0x60), 0xf8); // g | (ctx & 0x60)
        const __m512i delta = _mm512_shuffle_epi8(_mm512_set4_epi32(0, 0, 0, 0x00ff0100), _mm512_and_si512(ctx, _mm512_set1_epi8(3)));
        const __m512i inc_d = _mm512_add_epi8(wfb_scan8(delta), depth0);
        const __m512i dep = _mm512_sub_epi8(inc_d, delta);
        depth0 = _mm512_permutexvar_epi8(_mm512_set1_epi8(63), inc_d);
        const __m512i dhi = _mm512_gf2p8affine_epi64_epi8(dep, _mm512_set1_epi64(0x0000000001020408ll), 0); // x << 4 in bytes
        _mm512_store_si512((void*)(b->ocls + p), _mm512_permutex2var_epi8(wfb_ld(wfb_oc), ix, wfb_ld(wfb_oc + 64)));
        _mm512_store_si512((void*)(b->rcls + p), _mm512_permutex2var_epi8(wfb_ld(wfb_rc), ix, wfb_ld(wfb_rc + 64)));
        _mm512_store_si512((void*)(b->lbp + p), _mm512_or_si512(dhi, _mm512_permutex2var_epi8(wfb_ld(wfb_lb), ix, wfb_ld(wfb_lb + 64))));
        _mm512_store_si512((void*)(b->rbp + p), _mm512_add_epi8(dhi, _mm512_permutex2var_epi8(wfb_ld(wfb_rb), ix, wfb_ld(wfb_rb + 64))));
        _mm512_store_si512((void*)(b->depth + p), dep);
    }
    b->nrd = nrd;
    b->now = now;
    b->nlf = nlf;
    b->ncal = ncal;
    b->ncma = ncma;
    b->nixo = nixo;
    b->nszt = nszt;
    memset(b->lbp + b->n, 0, WFB_PAD);
    memset(b->depth + b->n, 0, WFB_PAD);
}

// X: off[i] = distance to the nearest j > i with lbp[j] <= rbp[i], within 64 tokens; 0 when farther or nested deeper than the keys hold.
static void wfb_extents(WfbBatch* b)
{
    const uint32_t n = b->n;
    for (uint32_t l = 1u; l < 6u; l += 1u)
    {
        const uint8_t* const src = b->mins[l - 1u];
        uint8_t* const dst = b->mins[l];
        const uint32_t step = 1u << (l - 1u);
        for (uint32_t p = 0u; p < n + 64u; p += 64u)
        {
            _mm512_store_si512((void*)(dst + p), _mm512_min_epu8(_mm512_load_si512((const void*)(src + p)), _mm512_loadu_si512((const void*)(src + p + step))));
        }
    }
    const __m512i one = _mm512_set1_epi8(1);
    const __m512i iota1 = _mm512_add_epi8(wfb_ld(wfb_iota), one);
    const uint8_t* const m0 = b->mins[0];
    const uint8_t* const m1 = b->mins[1];
    const uint8_t* const m2 = b->mins[2];
    const uint8_t* const m3 = b->mins[3];
    const uint8_t* const m4 = b->mins[4];
    const uint8_t* const m5 = b->mins[5];
    for (uint32_t p = 0u; p < n; p += 64u)
    {
        const __m512i rb = _mm512_load_si512((const void*)(b->rbp + p));
        __m512i ix = iota1;
#define WFB_STEP(m, len)                                                                                                                            \
    ix = _mm512_mask_add_epi8(ix, _mm512_cmpgt_epu8_mask(_mm512_permutex2var_epi8(_mm512_load_si512((const void*)((m) + p)), ix, _mm512_load_si512((const void*)((m) + p + 64u))), rb), ix, _mm512_set1_epi8(len));
        WFB_STEP(m5, 32)
        WFB_STEP(m4, 16)
        WFB_STEP(m3, 8)
        WFB_STEP(m2, 4)
        WFB_STEP(m1, 2)
        WFB_STEP(m0, 1)
#undef WFB_STEP
        const __m512i v = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(m0 + p)), ix, _mm512_load_si512((const void*)(m0 + p + 64u)));
        const __mmask64 ok = _mm512_cmple_epu8_mask(v, rb);
        const __m512i top = _mm512_max_epu8(_mm512_load_si512((const void*)(b->depth + p)), _mm512_load_si512((const void*)(b->depth + p + 64u)));
        const uint64_t deep = (uint64_t)_mm512_cmpgt_epu8_mask(top, _mm512_set1_epi8(14));
        const __m512i o = _mm512_sub_epi8(ix, wfb_ld(wfb_iota));
        _mm512_store_si512((void*)(b->off + p), _mm512_maskz_mov_epi8(ok & (0u - (uint64_t)(deep == 0u)), o));
    }
}

__attribute__((noinline, cold)) static uint32_t wfb_long_extent(const WfbBatch* b, uint32_t p)
{
    // Full depths: the key's low nibble is the binding power, 255 marks a token that never stops an operator.
    const uint32_t pw = b->rbp[p] & 15u;
    const uint32_t c = b->rcls[p];
    const bool on_closer = c == C_CAST || c == C_TRED;
    const uint32_t k = b->kind[p];
    const bool opener = k == 16u || k == 20u || k == 25u;
    const __m512i di = _mm512_set1_epi8((char)((uint32_t)b->depth[p] + (opener ? 1u : 0u) - (on_closer ? 1u : 0u)));
    const __m512i pi = _mm512_set1_epi8((char)pw);
    uint32_t found = b->n;
    for (uint32_t e = p + 1u; e < b->n; e += 64u)
    {
        const __m512i l = _mm512_loadu_si512((const void*)(b->lbp + e));
        const __m512i dd = _mm512_loadu_si512((const void*)(b->depth + e));
        const uint64_t live = (uint64_t)_mm512_cmpneq_epi8_mask(l, _mm512_set1_epi8((char)0xff));
        const uint64_t lt = (uint64_t)_mm512_cmplt_epu8_mask(dd, di);
        const uint64_t le = (uint64_t)_mm512_mask_cmple_epu8_mask(_mm512_cmpeq_epi8_mask(dd, di), _mm512_and_si512(l, _mm512_set1_epi8(15)), pi);
        const uint64_t m = live & (lt | le);
        if (m != 0u)
        {
            found = e + (uint32_t)_tzcnt_u64(m);
            break;
        }
    }
    return found < b->n ? found : b->n;
}

WFB_INLINE uint32_t wfb_end_of(WfbBatch* b, uint32_t p)
{
    const uint32_t o = b->off[p];
    uint32_t e = p + o;
    if (__builtin_expect(o == 0u, 0))
    {
        e = wfb_long_extent(b, p);
        b->longs += 1u;
    }
    return e;
}

// B and the first half of R: calls, arguments, and the histogram of nodes per token.
static void wfb_calls(WfbBatch* b)
{
    const uint32_t n = b->n;
    uint16_t* const base = b->base;
    b->longs = 0u;
    b->fars = 0u;
    memset(b->cidx, 0, ((size_t)n + 64u) * sizeof(uint16_t));
    // Static own nodes: one per token with an own class.
    for (uint32_t p = 0u; p < n; p += 64u)
    {
        const __m512i oc = _mm512_load_si512((const void*)(b->ocls + p));
        const uint64_t own = (uint64_t)_mm512_test_epi8_mask(oc, oc);
        _mm512_store_si512((void*)(base + p), _mm512_maskz_set1_epi16((__mmask32)own, 1));
        _mm512_store_si512((void*)(base + p + 32u), _mm512_maskz_set1_epi16((__mmask32)(own >> 32), 1));
    }
    memset(base + n, 0, 64u * sizeof(uint16_t));
    const uint32_t nszt = b->nszt;
    for (uint32_t i = 0u; i < nszt; i += 1u)
    {
        const uint32_t p = b->szt[i];
        b->ocls[p] = C_SIZET;
        base[p] = (uint16_t)(base[p] + 1u);
    }
    const uint32_t ncal = b->ncal;
    for (uint32_t i = 0u; i < ncal; i += 1u)
    {
        const uint32_t o = b->cal[i];
        const uint32_t e = wfb_end_of(b, o);
        b->copen[i + 1u] = (uint16_t)o;
        b->cclose[i + 1u] = (uint16_t)e;
        b->psep[i + 1u] = (uint16_t)o;
        b->cnarg[i + 1u] = 0u;
        b->cidx[e] = (uint16_t)(i + 1u);
        b->ocls[e] = C_CALL;
        base[e] = (uint16_t)(base[e] + 1u);
    }
    b->ncall = ncal;
    b->cnarg[0] = 0u;
    const uint32_t ncma = b->ncma;
    for (uint32_t i = 0u; i < ncma; i += 1u)
    {
        const uint32_t p = b->cma[i];
        const uint32_t e = wfb_end_of(b, p);
        const uint32_t ci = b->cidx[e];
        const uint32_t k = b->cnarg[ci];
        const uint32_t is = (uint32_t)(ci != 0u);
        b->cend[ci * WFB_CALL_ARGS + (k & (WFB_CALL_ARGS - 1u))] = (uint16_t)p;
        b->cnarg[ci] = (uint8_t)(k + 1u);
        b->lt[p] = b->psep[ci];
        b->psep[ci] = (uint16_t)p;
        b->ocls[p] = (uint8_t)(is * C_ARG);
        base[p] = (uint16_t)(base[p] + is);
    }
    const uint32_t nixo = b->nixo;
    for (uint32_t i = 0u; i < nixo; i += 1u)
    {
        const uint32_t o = b->ixo[i];
        b->ixe[i] = (uint16_t)wfb_end_of(b, o);
    }
}

// R.
static void wfb_ranks(WfbBatch* b)
{
    const uint32_t n = b->n;
    uint16_t* const base = b->base;
    const uint32_t nrd = b->nrd;
    for (uint32_t i = 0u; i < nrd; i += 1u)
    {
        const uint32_t p = b->rd[i];
        const uint32_t e = wfb_end_of(b, p);
        b->re[i] = (uint16_t)e;
        base[e] += 1u;
    }
    __m512i carry = _mm512_setzero_si512();
    const __m512i z = _mm512_setzero_si512();
    for (uint32_t p = 0u; p < n; p += 32u)
    {
        const __m512i v0 = _mm512_load_si512((const void*)(base + p));
        __m512i v = _mm512_add_epi16(v0, _mm512_bslli_epi128(v0, 2));
        v = _mm512_add_epi16(v, _mm512_bslli_epi128(v, 4));
        v = _mm512_add_epi16(v, _mm512_bslli_epi128(v, 8));
        __m512i t = _mm512_shuffle_epi8(v, _mm512_set1_epi16(0x0f0e));
        t = _mm512_alignr_epi64(t, z, 6);
        t = _mm512_add_epi16(t, _mm512_alignr_epi64(t, z, 6));
        t = _mm512_add_epi16(t, _mm512_alignr_epi64(t, z, 4));
        const __m512i in = _mm512_add_epi16(_mm512_add_epi16(v, t), carry);
        _mm512_store_si512((void*)(base + p), _mm512_sub_epi16(in, v0));
        carry = _mm512_permutexvar_epi16(_mm512_set1_epi16(31), in);
    }
    const uint32_t nn = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(carry)) & 0xffffu;
    base[n] = (uint16_t)nn;
    b->nn = nn;
    uint32_t* const rec = b->rec;
    memset(rec, 0, ((size_t)nn + 64u) * sizeof(uint32_t));
    const uint8_t* const rcls = b->rcls;
    // Reducers, last first. An infix operator's left operand is the last node produced up to its own token; a prefix
    // operator's only operand is the node before it.
    for (uint32_t i = nrd; i != 0u; i -= 1u)
    {
        const uint32_t p = b->rd[i - 1u];
        const uint32_t e = b->re[i - 1u];
        const uint32_t c = rcls[p];
        const uint32_t r = base[e];
        base[e] = (uint16_t)(r + 1u);
        const uint32_t dist = r + 1u - base[p + 1u];
        const uint32_t un = (uint32_t)-(int32_t)(c >= C_FIRST_UNARY);
        const uint32_t dl = (dist & ~un) | (1u & un);
        rec[r] = p | (c << 16) | (dl << 24);
        b->fars += (uint32_t)(dl > 63u);
    }
    const uint32_t now = b->now;
    for (uint32_t i = 0u; i < now; i += 1u)
    {
        const uint32_t p = b->ow[i];
        const uint32_t r = base[p];
        rec[r] = p | ((uint32_t)b->ocls[p] << 16) | (1u << 24);
    }
    const uint32_t nixo = b->nixo;
    for (uint32_t i = 0u; i < nixo; i += 1u)
    {
        const uint32_t o = b->ixo[i];
        const uint32_t e = b->ixe[i];
        const uint32_t r = base[e];
        const uint32_t dl = r + 1u - base[o + 1u];
        rec[r] = e | ((uint32_t)C_INDEX << 16) | (dl << 24);
        b->fars += (uint32_t)(dl > 63u);
    }
    const uint32_t ncma = b->ncma;
    for (uint32_t i = 0u; i < ncma; i += 1u)
    {
        const uint32_t p = b->cma[i];
        const uint32_t r = base[p];
        const uint32_t q = b->lt[p];
        const uint32_t dl = r + 1u - base[q + 1u];
        const uint32_t is = b->ocls[p];
        // A comma operator has no node: its write lands on the next node's record, so it must come before that one's.
        if (is != 0u)
        {
            rec[r] = p | (is << 16) | (dl << 24);
            b->fars += (uint32_t)(dl > 63u);
        }
    }
    const uint32_t ncall = b->ncall;
    for (uint32_t i = 1u; i <= ncall; i += 1u)
    {
        const uint32_t e = b->cclose[i];
        const uint32_t r = base[e];
        const uint32_t dl = r + 1u - base[(uint32_t)b->psep[i] + 1u];
        rec[r] = e | ((uint32_t)C_CALL << 16) | (dl << 24);
        b->fars += (uint32_t)(dl > 63u);
    }
}

// H: height = 1 + max over operands. Operands lie at rank - 1 and rank - distance; almost always within 63 nodes, so 64
// nodes relax in registers against the finished 64 before them.
static void wfb_heights(WfbBatch* b)
{
    const uint32_t nn = b->nn;
    const uint32_t* const rec = b->rec;
    uint8_t* const nh = b->nh;
    static const uint8_t lo[64] __attribute__((aligned(64))) = {
        2, 6, 10, 14, 18, 22, 26, 30, 34, 38, 42, 46, 50, 54, 58, 62, 66, 70, 74, 78, 82, 86, 90, 94, 98, 102, 106, 110, 114, 118, 122, 126,
        3, 7, 11, 15, 19, 23, 27, 31, 35, 39, 43, 47, 51, 55, 59, 63, 67, 71, 75, 79, 83, 87, 91, 95, 99, 103, 107, 111, 115, 119, 123, 127};
    const __m512i pick = wfb_ld(lo);
    const __m512i iota = wfb_ld(wfb_iota);
    const __m512i one = _mm512_set1_epi8(1);
    const __m512i i64 = _mm512_add_epi8(iota, _mm512_set1_epi8(64));
    const __m512i ir = _mm512_add_epi8(iota, _mm512_set1_epi8(63));
    const __m512i first = _mm512_set1_epi8(C_FIRST_OP);
    static const uint8_t hk[16] = {0, 0, 28, 56, 84, 112, 140, 168, 196, 224, 255, 255, 255, 255, 255, 255};
    const __m512i hkey = _mm512_broadcast_i32x4(_mm_loadu_si128((const __m128i*)(const void*)hk));
    __m512i prev = _mm512_setzero_si512();
    uint32_t nop = 0u;
    for (uint32_t r = 0u; r < nn; r += 64u)
    {
        // class bytes in the low half, distance bytes in the high half
        const __m512i a = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(rec + r)), pick, _mm512_load_si512((const void*)(rec + r + 16u)));
        const __m512i c = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(rec + r + 32u)), pick, _mm512_load_si512((const void*)(rec + r + 48u)));
        const __m512i cls = _mm512_shuffle_i64x2(a, c, _MM_SHUFFLE(1, 0, 1, 0));
        const __m512i dst = _mm512_shuffle_i64x2(a, c, _MM_SHUFFLE(3, 2, 3, 2));
        const __mmask64 op = _mm512_cmpge_epu8_mask(cls, first);
        // Operands lie strictly before their operator whatever the tokens were, so the relaxation ends.
        const __m512i il = _mm512_sub_epi8(i64, _mm512_min_epu8(_mm512_max_epu8(dst, one), _mm512_set1_epi8(64)));
        __m512i h = _mm512_maskz_mov_epi8(op, one);
        __m512i last;
#define WFB_RELAX h = _mm512_maskz_add_epi8(op, _mm512_max_epu8(_mm512_permutex2var_epi8(prev, il, h), _mm512_permutex2var_epi8(prev, ir, h)), one);
        WFB_RELAX
        WFB_RELAX
        WFB_RELAX
        WFB_RELAX
        do
        {
            WFB_RELAX
            last = h;
            WFB_RELAX
        } while (__builtin_expect(_mm512_cmpneq_epi8_mask(last, h) != 0u, 0));
#undef WFB_RELAX
        prev = h;
        _mm512_store_si512((void*)(nh + r), h);
        const __m512i hc = _mm512_min_epu8(h, _mm512_set1_epi8(10));
        const __m512i key = _mm512_adds_epu8(_mm512_shuffle_epi8(hkey, hc), _mm512_sub_epi8(cls, first));
        _mm512_storeu_si512((void*)(b->key + nop), _mm512_maskz_compress_epi8(op, key));
        nop = wfb_emit_pos(b->ops, nop, (uint64_t)op, r);
    }
    b->nop = nop;
}

// Left operands more than 63 nodes away: rare; one scalar pass over the batch.
__attribute__((noinline, cold)) static void wfb_heights_far(WfbBatch* b)
{
    static const uint8_t hk[16] = {0, 0, 28, 56, 84, 112, 140, 168, 196, 224, 255, 255, 255, 255, 255, 255};
    // Distances saturate in the record; recompute them from the ranks.
    const uint32_t nop = b->nop;
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        const uint32_t r = b->ops[i];
        const uint32_t p = b->rec[r] & 0xffffu;
        const uint32_t c = (b->rec[r] >> 16) & 255u;
        uint32_t left = r - 1u;
        if (c >= C_ASG && c < C_FIRST_UNARY)
        {
            left = (uint32_t)b->base[p + 1u] - 1u;
        }
        else if (c == C_ARG)
        {
            left = (uint32_t)b->base[(uint32_t)b->lt[p] + 1u] - 1u;
        }
        else if (c == C_CALL)
        {
            left = (uint32_t)b->base[(uint32_t)b->psep[b->cidx[p]] + 1u] - 1u;
        }
        else if (c == C_INDEX)
        {
            left = r - (b->rec[r] >> 24);
        }
        const uint32_t hl = left < r ? b->nh[left] : 0u;
        const uint32_t hr = b->nh[(ptrdiff_t)r - 1];
        const uint32_t h = (hl > hr ? hl : hr) + 1u;
        b->nh[r] = (uint8_t)(h < 200u ? h : 200u);
        const uint32_t k = h < 10u ? hk[h] + c - C_FIRST_OP : 255u;
        b->key[i] = (uint8_t)k;
    }
}

// S.
static void wfb_sort(WfbBatch* b)
{
    if (__builtin_expect(b->fars != 0u, 0))
    {
        wfb_heights_far(b);
    }
    const uint32_t nop = b->nop;
    uint32_t* const cnt = b->bucket;
    memset(cnt, 0, sizeof(b->bucket));
    const uint8_t* const key = b->key;
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        cnt[key[i] + 1u] += 1u;
    }
    uint32_t sum = 0u;
    for (uint32_t k = 0u; k <= WFB_KEYS; k += 1u)
    {
        sum += cnt[k];
        cnt[k] = sum;
    }
    const uint16_t* const ops = b->ops;
    uint16_t* const order = b->order;
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        const uint32_t k = key[i];
        const uint32_t at = cnt[k];
        cnt[k] = at + 1u;
        order[at] = ops[i];
    }
}

// Only for checking: the leaves' records.
static void wfb_leaf_records(WfbBatch* b)
{
    for (uint32_t i = 0u; i < b->nlf; i += 1u)
    {
        const uint32_t p = b->lf[i];
        b->rec[b->base[p]] = p | ((uint32_t)b->ocls[p] << 16);
    }
    for (uint32_t i = 0u; i < b->nszt; i += 1u)
    {
        const uint32_t p = b->szt[i];
        b->rec[b->base[p]] = p | ((uint32_t)C_SIZET << 16);
    }
}

static void wfb_parse(WfbBatch* b)
{
    wfb_planes(b);
    wfb_typedefs(b);
    wfb_grammar(b);
    wfb_extents(b);
    wfb_calls(b);
    wfb_ranks(b);
    wfb_heights(b);
    wfb_sort(b);
}
