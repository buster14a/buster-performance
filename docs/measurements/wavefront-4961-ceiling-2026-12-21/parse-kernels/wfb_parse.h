// Data-parallel parse of C function bodies: tokens -> postfix (RPN) node stream, 64 tokens a step, no data-dependent
// branches. Research prototype for #4961.
//
// Pipeline (all arrays are per batch, token positions and node ranks are 16-bit):
//   1. candidates  `( ident )` / `( ident *` whose identifier must be looked up to tell a cast from a group
//   2. block pass  class masks -> casts, sizeof(type), labels, ternary colons, control parens, declaration regions,
//                  prefix/infix/postfix roles, depth, binding-power keys, compressed event lists
//   3. brackets    one forward pass over openers, commas and closers with depth-indexed arrays (call/index/group)
//   4. extents     nearest token to the right whose left binding power is <= an operator's right binding power,
//                  by range-minimum doubling and binary descent in byte lanes
//   5. ranks       postfix position of every node: histogram of reductions, prefix sum, reverse placement
//   6. heights     1 + max over operands, then a counting sort by (height, class)
#include <immintrin.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define WFB_MAX_TOK 65536u
#define WFB_PAD 192u
#define WFB_HEIGHTS 16u
#define WFB_CLASSES 64u

enum
{
    // Leaves (own nodes, height 0).
    C_NONE = 0,
    C_ID,    // identifier used as a value
    C_INT,   // int and char constants
    C_STR,   // string literal (the first of adjacent ones)
    C_I64,   // wide integer constant
    C_FLT,   // floating constant
    C_DNAME, // declared name with an initializer
    C_SIZET, // sizeof(type), at its closing paren
    C_RARE,  // a token this parse does not model
    // Own nodes with operands, produced at their token's position.
    C_ARG,     // argument separator of a call
    C_DOT,     // .member, at the member name
    C_ARROW,   // ->member, at the member name
    C_INDEX,   // a[i], at the closing bracket
    C_CALL,    // f(...), at the closing paren
    C_PINC,    // postfix ++
    C_PDEC,    // postfix --
    C_ANDPUSH, // && after its left operand
    C_ORPUSH,  // || after its left operand
    C_QPUSH,   // ? after its condition
    C_CPUSH,   // : after the true operand
    C_COND,    // closing paren of if/while/for/switch
    // Reducers with two operands, produced where their right operand ends.
    C_ASG = 32,
    C_CASG,
    C_ALU, // + - & | ^ *
    C_CMP,
    C_SHIFT,
    C_DIV,
    C_ANDRED,
    C_ORRED,
    C_TRED,
    C_INIT, // `=` of a declarator's initializer
    // Reducers with one operand.
    C_NEG,
    C_BNOT,
    C_LNOT,
    C_UPLUS,
    C_DEREF,
    C_ADDR,
    C_PREINC,
    C_PREDEC,
    C_CAST, // at the closing paren of the type
    C_SIZEOF,
    C_RETURN,
};
#define C_FIRST_OP C_ARG
#define C_FIRST_UNARY C_NEG

typedef struct WfbBatch
{
    const uint8_t* kind;    // readable from -64 to n + WFB_PAD
    const uint32_t* data;   // same index space
    const uint64_t* binds;  // by identifier id; low nibble 7 with bit 7 clear marks a typedef name
    uint32_t n;             // tokens, rounded up to a multiple of 64 by the caller's padding

    // outputs, token space
    uint8_t* depth;   // expression depth (parens, brackets, ternary middles; control parens not counted)
    uint8_t* lbp;     // key at which the token stops an operator on its left, 255 = never
    uint8_t* rbp;     // key of an operator's right side
    uint8_t* ocls;    // class of the token's own node, 0 = none
    uint8_t* rcls;    // class of the token's reducer node, 0 = none
    uint8_t* off;     // distance from an operator to the token that ends its right operand, 0 = beyond the window
    uint16_t* lt;     // the token before a node's left operand boundary: p - 1, or the previous separator or opener
    uint16_t* base;   // prefix sum: rank of the first node produced at or after the token
    uint64_t* tdm;    // typedef-name bits
    uint64_t* stb;    // statement-begin bits
    uint64_t* rare;   // tokens this parse does not model
    uint8_t* mins[6]; // range minima of lbp over 1, 2, 4, 8, 16, 32 tokens

    // event lists
    uint16_t* br;   // bracket events in token order
    uint8_t* brty;  // their types
    uint32_t nbr;
    uint16_t* rd;   // reducers in token order
    uint16_t* re;   // the token that ends each reducer
    uint32_t nrd;
    uint16_t* own;  // tokens with own nodes, in order
    uint32_t nown;
    uint16_t* cand; // cast candidates
    uint32_t ncand;

    // outputs, node space
    uint32_t nn;
    uint8_t* nk;    // node class
    uint16_t* np;   // node token
    uint16_t* nl;   // left dependency (rank), or rank - 1
    uint8_t* nh;    // height, leaves 0
    uint16_t* ops;  // ranks of the nodes with operands, in order
    uint32_t nop;
    uint16_t* order; // operator ranks sorted by (height, class)
    uint32_t bucket[WFB_HEIGHTS * WFB_CLASSES + 1u];
} WfbBatch;

// Token flags (one byte per kind, kinds 0..127).
#define FL_OE 1u    // ends an operand
#define FL_TK 2u    // starts a type
#define FL_TERM 4u  // ; { }
#define FL_VAL 8u   // literal leaf
#define FL_CTL 16u  // if while for switch
#define FL_PFX 32u  // can be a prefix operator
#define FL_AMB 64u  // prefix or infix by context: + - * &
#define FL_INFIX 128u

static const uint8_t wfb_flags[128] __attribute__((aligned(64))) = {
    [1] = FL_OE,
    [2 ... 7] = FL_OE | FL_VAL,
    [17] = FL_OE, // )
    [21] = FL_OE, // ]
    [18] = FL_TERM,
    [19] = FL_TERM,
    [22] = FL_TERM,
    [28] = FL_PFX, // ~
    [61] = FL_PFX, // !
    [62] = FL_PFX, // --
    [63] = FL_PFX, // ++
    [32 ... 46] = FL_INFIX,
    [47] = FL_PFX | FL_AMB | FL_INFIX,
    [48 ... 55] = FL_INFIX,
    [56 ... 58] = FL_PFX | FL_AMB | FL_INFIX,
    [59 ... 60] = FL_INFIX,
    [64 ... 81] = FL_TK,
    [95 ... 99] = FL_TK,
    [106 ... 111] = FL_TK,
    [83] = FL_CTL,
    [85] = FL_CTL,
    [86] = FL_CTL,
    [90] = FL_CTL,
};

// Kinds whose statements the parse hands over: attributes, asm, builtins, _Generic, _Alignof, spelled numbers.
static const uint8_t wfb_rare_lo[128] __attribute__((aligned(64))) = {
    [0] = 0u,
    [7] = 255u,
    [100 ... 105] = 255u,
    [112 ... 127] = 255u,
};

// Own-node class by kind before context fixes.
static const uint8_t wfb_own[128] __attribute__((aligned(64))) = {
    [1] = C_ID,
    [2] = C_INT,
    [3] = C_STR,
    [4] = C_INT,
    [5] = C_I64,
    [6] = C_FLT,
    [7] = C_RARE,
    [25] = C_QPUSH,
    [43] = C_ORPUSH,
    [44] = C_ANDPUSH,
};

// Reducer class by kind (infix reading).
static const uint8_t wfb_infix[128] __attribute__((aligned(64))) = {
    [32] = C_ASG,
    [33 ... 42] = C_CASG,
    [43] = C_ORRED,
    [44] = C_ANDRED,
    [45 ... 47] = C_ALU,
    [48 ... 53] = C_CMP,
    [54 ... 55] = C_SHIFT,
    [56 ... 58] = C_ALU,
    [59 ... 60] = C_DIV,
    [82] = C_RETURN,
    [93] = C_SIZEOF,
};

// Reducer class by kind (prefix reading).
static const uint8_t wfb_prefix[128] __attribute__((aligned(64))) = {
    [28] = C_BNOT,
    [47] = C_ADDR,
    [56] = C_UPLUS,
    [57] = C_NEG,
    [58] = C_DEREF,
    [61] = C_LNOT,
    [62] = C_PREDEC,
    [63] = C_PREINC,
};

// Left binding power nibble; 0x80 marks a token that never stops an operator.
static const uint8_t wfb_lbp[128] __attribute__((aligned(64))) = {
    [0 ... 15] = 0x80u,
    [16] = 0x80u,
    [17] = 0u,
    [18] = 0u,
    [19] = 0u,
    [20] = 0x80u,
    [21] = 0u,
    [22] = 0u,
    [23] = 1u,
    [24] = 0u,
    [25] = 3u,
    [26 ... 31] = 0x80u,
    [32 ... 42] = 2u,
    [43] = 4u,
    [44] = 5u,
    [45] = 6u,
    [46] = 7u,
    [47] = 8u,
    [48 ... 49] = 9u,
    [50 ... 53] = 10u,
    [54 ... 55] = 11u,
    [56 ... 57] = 12u,
    [58 ... 60] = 13u,
    [61 ... 63] = 0x80u,
    [64 ... 127] = 0x80u,
};

// Right binding power nibble of the infix reading (right-associative operators one lower).
static const uint8_t wfb_rbp[128] __attribute__((aligned(64))) = {
    [24] = 2u,
    [32 ... 42] = 1u,
    [43] = 3u,
    [44] = 4u,
    [45] = 6u,
    [46] = 7u,
    [47] = 8u,
    [48 ... 49] = 9u,
    [50 ... 53] = 10u,
    [54 ... 55] = 11u,
    [56 ... 57] = 12u,
    [58 ... 60] = 13u,
    [82] = 0u,
    [93] = 14u,
};

typedef unsigned long long wfb_u64;

static inline __attribute__((always_inline)) __m512i wfb_lut(const uint8_t* t, __m512i k)
{
    return _mm512_permutex2var_epi8(_mm512_load_si512((const void*)t), k, _mm512_load_si512((const void*)(t + 64)));
}

static inline __attribute__((always_inline)) uint64_t wfb_eq(__m512i k, uint8_t c)
{
    return (uint64_t)_mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8((char)c));
}

static inline __attribute__((always_inline)) uint64_t wfb_bit(__m512i f, uint8_t b)
{
    return (uint64_t)_mm512_test_epi8_mask(f, _mm512_set1_epi8((char)b));
}

// Moves each marker bit in m through the run of class bits c it starts in; returns the first position past the run.
static inline __attribute__((always_inline)) uint64_t wfb_scan(uint64_t m, uint64_t c, unsigned char* carry)
{
    wfb_u64 s;
    *carry = _addcarry_u64(*carry, m, c, &s);
    return (uint64_t)s & ~c;
}

// Bits from each start (inclusive) to its end (exclusive); starts and ends alternate.
static inline __attribute__((always_inline)) uint64_t wfb_span(uint64_t start, uint64_t end, unsigned char* borrow)
{
    wfb_u64 s;
    *borrow = _subborrow_u64(*borrow, end, start, &s);
    return (uint64_t)s;
}

static inline __attribute__((always_inline)) uint64_t wfb_prev(uint64_t m, uint64_t* carry)
{
    const uint64_t r = (m << 1) | *carry;
    *carry = m >> 63;
    return r;
}

// Inclusive prefix sum of signed bytes over 64 lanes.
static inline __attribute__((always_inline)) __m512i wfb_scan8(__m512i v)
{
    const __m512i z = _mm512_setzero_si512();
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 1));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 2));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 4));
    v = _mm512_add_epi8(v, _mm512_bslli_epi128(v, 8));
    const __m512i t = _mm512_shuffle_epi8(v, _mm512_set1_epi8(15));
    const __m512i s1 = _mm512_alignr_epi64(t, z, 6); // t shifted up by one 128-bit lane
    const __m512i s2 = _mm512_alignr_epi64(t, z, 4); // by two
    const __m512i s3 = _mm512_alignr_epi64(t, z, 2); // by three
    return _mm512_add_epi8(_mm512_add_epi8(v, s1), _mm512_add_epi8(s2, s3));
}

static inline __attribute__((always_inline)) uint32_t wfb_emit_pos(uint16_t* out, uint32_t n, uint64_t m, uint32_t base)
{
    // Positions of the set bits of m plus base, as 16-bit values.
    const __m512i iota = _mm512_set_epi8(63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
    const __m512i c = _mm512_maskz_compress_epi8((__mmask64)m, iota);
    const __m512i b = _mm512_set1_epi16((short)base);
    _mm512_storeu_si512((void*)(out + n), _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_castsi512_si256(c)), b));
    _mm512_storeu_si512((void*)(out + n + 32u), _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(c, 1)), b));
    return n + (uint32_t)__builtin_popcountll(m);
}

// Step 1: which `( ident` candidates name a type.
static void wfb_candidates(WfbBatch* b)
{
    const uint8_t* const kind = b->kind;
    uint32_t nc = 0u;
    const uint32_t blocks = b->n >> 6;
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const uint32_t p = w << 6;
        const __m512i kp = _mm512_loadu_si512((const void*)(kind + p - 1u));
        const __m512i k = _mm512_load_si512((const void*)(kind + p));
        const __m512i kn = _mm512_loadu_si512((const void*)(kind + p + 1u));
        // `)`, `*`, const, volatile
        const uint64_t after = wfb_eq(kn, 17u) | wfb_eq(kn, 58u) | wfb_eq(_mm512_and_si512(kn, _mm512_set1_epi8((char)0xfe)), 78u);
        const uint64_t m = wfb_eq(k, 1u) & wfb_eq(kp, 16u) & after;
        nc = wfb_emit_pos(b->cand, nc, m, p);
        b->tdm[w] = 0u;
    }
    b->tdm[blocks] = 0u;
    b->ncand = nc;
    for (uint32_t i = 0u; i < nc; i += 1u)
    {
        const uint32_t p = b->cand[i];
        const uint64_t v = b->binds[b->data[p]];
        const uint64_t is_td = (uint64_t)((v & 0x8fu) == 7u);
        b->tdm[p >> 6] |= is_td << (p & 63u);
    }
}

typedef struct WfbCarry
{
    uint64_t p_ident, p_lparen, p_sizeof, p_oe, p_ctl, p_forkw, p_begin, p_lab, p_defkw, p_memb, p_str, p_dsep, p_arrow, p_goto, p_case;
    unsigned char c_cast, b_cast, c_szt, b_szt, c_case, c_ctl, b_ctl, c_dst, b_dst, c_dcl, b_dcl, c_quest;
    uint32_t depth;
} WfbCarry;

// Step 2.
static void wfb_blocks(WfbBatch* b)
{
    const uint8_t* const kind = b->kind;
    const uint32_t blocks = b->n >> 6;
    WfbCarry c;
    memset(&c, 0, sizeof(c));
    uint32_t nbr = 0u;
    uint32_t nrd = 0u;
    const __m512i wiota = _mm512_set_epi16(30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, -1);
    for (uint32_t w = 0u; w < blocks; w += 1u)
    {
        const uint32_t p = w << 6;
        _mm512_store_si512((void*)(b->lt + p), _mm512_add_epi16(wiota, _mm512_set1_epi16((short)p)));
        _mm512_store_si512((void*)(b->lt + p + 32u), _mm512_add_epi16(wiota, _mm512_set1_epi16((short)(p + 32u))));
        const __m512i k = _mm512_load_si512((const void*)(kind + p));
        const __m512i kn = _mm512_loadu_si512((const void*)(kind + p + 1u));
        const __m512i kn2 = _mm512_loadu_si512((const void*)(kind + p + 2u));
        const __m512i f = wfb_lut(wfb_flags, k);
        const __m512i fn = wfb_lut(wfb_flags, kn);
        const uint64_t rare_hi = (uint64_t)_mm512_movepi8_mask(k);
        const uint64_t rare = rare_hi | (uint64_t)_mm512_movepi8_mask(wfb_lut(wfb_rare_lo, k));

        const uint64_t ident = wfb_eq(k, 1u);
        const uint64_t lp = wfb_eq(k, 16u);
        const uint64_t rp = wfb_eq(k, 17u);
        const uint64_t lk = wfb_eq(k, 20u);
        const uint64_t rk = wfb_eq(k, 21u);
        const uint64_t semi = wfb_eq(k, 22u);
        const uint64_t comma = wfb_eq(k, 23u);
        const uint64_t colon = wfb_eq(k, 24u);
        const uint64_t quest = wfb_eq(k, 25u);
        const uint64_t dot = wfb_eq(k, 26u);
        const uint64_t arrow = wfb_eq(k, 27u);
        const uint64_t eq = wfb_eq(k, 32u);
        const uint64_t szof = wfb_eq(k, 93u);
        const uint64_t str = wfb_eq(k, 3u);
        const uint64_t casekw = wfb_eq(k, 91u);
        const uint64_t defkw = wfb_eq(k, 92u);
        const uint64_t gotokw = wfb_eq(k, 94u);
        const uint64_t forkw = wfb_eq(k, 86u);
        const uint64_t elsedo = wfb_eq(k, 84u) | wfb_eq(k, 87u);
        const uint64_t term = wfb_bit(f, FL_TERM);
        const uint64_t oe0 = wfb_bit(f, FL_OE);
        const uint64_t tk = wfb_bit(f, FL_TK);
        const uint64_t ctl = wfb_bit(f, FL_CTL);
        const uint64_t pfx = wfb_bit(f, FL_PFX);
        const uint64_t amb = wfb_bit(f, FL_AMB);
        const uint64_t infix0 = (uint64_t)_mm512_movepi8_mask(f);
        const uint64_t n_ident = wfb_eq(kn, 1u);
        const uint64_t n_colon = wfb_eq(kn, 24u);
        const uint64_t n_star = wfb_eq(kn, 58u);
        const uint64_t n_eq = wfb_eq(kn, 32u);
        const uint64_t n_tk = wfb_bit(fn, FL_TK) | (b->tdm[w] >> 1) | (b->tdm[w + 1u] << 63);

        // Casts and sizeof(type): a paren before a type name runs to the next closing paren.
        const uint64_t pv_ident = wfb_prev(ident, &c.p_ident);
        const uint64_t pv_szof = wfb_prev(szof, &c.p_sizeof);
        const uint64_t ctlo = lp & wfb_prev(ctl, &c.p_ctl);
        const uint64_t tyopen = lp & n_tk & ~(pv_ident | ctlo);
        const uint64_t casto = tyopen & ~pv_szof;
        const uint64_t szto = tyopen & pv_szof;
        const uint64_t castc = wfb_scan(casto, ~rp, &c.c_cast) & rp;
        const uint64_t sztc = wfb_scan(szto, ~rp, &c.c_szt) & rp;
        const uint64_t castr = wfb_span(casto, castc, &c.b_cast) | castc;
        const uint64_t sztr = wfb_span(szto, sztc, &c.b_szt) | sztc;
        const uint64_t tyr = castr | sztr;
        const uint64_t bad_ty = lp & tyr & ~tyopen;

        // Labels, case colons, ternary colons.
        const uint64_t begin0 = wfb_prev(term, &c.p_begin);
        const uint64_t defcol = wfb_prev(defkw, &c.p_defkw) & colon;
        const uint64_t casecol = wfb_scan(casekw, ~colon, &c.c_case) & colon;
        const uint64_t lab = ident & n_colon & (begin0 | wfb_prev(defcol | casecol, &c.p_case));
        const uint64_t labcol = wfb_prev(lab, &c.p_lab);
        const uint64_t stcol = labcol | defcol | casecol;
        // A colon belongs to a conditional only after a `?` of the same statement (not in asm, bit-fields, _Generic).
        wfb_u64 qsum;
        c.c_quest = _addcarry_u64(c.c_quest, quest, ~term, &qsum);
        const uint64_t after_q = (((uint64_t)qsum ^ ~term) | quest) & ~term;
        const uint64_t tern = colon & after_q & ~stcol;

        // Depth over parens, brackets and ternary middles.
        const uint64_t opens = lp | lk | quest;
        const uint64_t closes = rp | rk | tern;
        const __m512i one = _mm512_set1_epi8(1);
        const __m512i delta = _mm512_sub_epi8(_mm512_maskz_mov_epi8((__mmask64)opens, one), _mm512_maskz_mov_epi8((__mmask64)closes, one));
        __m512i dep = _mm512_add_epi8(_mm512_sub_epi8(wfb_scan8(delta), delta), _mm512_set1_epi8((char)c.depth));
        c.depth = (c.depth + (uint32_t)__builtin_popcountll(opens) - (uint32_t)__builtin_popcountll(closes)) & 255u;

        // Control parens: the first closer back at depth one.
        const uint64_t rp1 = rp & ~tyr & (uint64_t)_mm512_cmpeq_epi8_mask(dep, one);
        const uint64_t ctlc = wfb_scan(ctlo, ~rp1, &c.c_ctl) & rp1;
        const uint64_t ctlr = wfb_span(ctlo, ctlc, &c.b_ctl) & ~ctlo;
        dep = _mm512_mask_sub_epi8(dep, (__mmask64)(ctlr | ctlc), dep, one);
        const uint64_t d0 = (uint64_t)_mm512_testn_epi8_mask(dep, dep);
        const uint64_t foro = ctlo & wfb_prev(forkw, &c.p_forkw);

        // Statement beginnings and declarations.
        const uint64_t endst = (semi & d0) | (term & ~semi) | ctlc | elsedo | stcol | foro;
        const uint64_t begin = wfb_prev(endst, &c.p_lparen);
        const uint64_t dst = begin & (tk | (ident & (n_ident | n_star | wfb_bit(fn, FL_TK))));
        const uint64_t dsem = wfb_scan(dst, ~semi, &c.c_dst) & semi;
        const uint64_t dstm = wfb_span(dst, dsem, &c.b_dst);
        const uint64_t dsep = comma & dstm & d0;
        const uint64_t dbeg = dst | (wfb_prev(dsep, &c.p_dsep) & ~term);
        const uint64_t dstop0 = eq | semi | dsep;
        const uint64_t dstop = wfb_scan(dbeg, ~dstop0, &c.c_dcl);
        const uint64_t drg = wfb_span(dbeg, dstop, &c.b_dcl);
        const uint64_t initeq = dstop & eq;
        const uint64_t dname = drg & ident & n_eq;

        // Operand ends decide prefix against infix.
        const uint64_t oe1 = (oe0 & ~(tyr | ctlc | drg)) | sztc | dname;
        const uint64_t incdec = wfb_eq(k, 62u) | wfb_eq(k, 63u);
        const uint64_t oe_shift = (oe1 << 1) | c.p_oe;
        const uint64_t post = incdec & oe_shift;
        const uint64_t oe2 = oe1 | post;
        const uint64_t pv_oe = (oe2 << 1) | c.p_oe;
        c.p_oe = oe2 >> 63;
        const uint64_t dead = tyr | drg;
        const uint64_t px = pfx & ~pv_oe & ~dead;
        const uint64_t ix = infix0 & ~(amb & ~pv_oe) & ~dead;
        const uint64_t memb = dot | arrow;
        const uint64_t mname = ident & wfb_prev(memb, &c.p_memb);
        const uint64_t mname_a = ident & wfb_prev(arrow, &c.p_arrow);
        const uint64_t gname = ident & wfb_prev(gotokw, &c.p_goto);
        const uint64_t str2 = str & wfb_prev(str, &c.p_str);

        // Own classes.
        const uint64_t own_dead = dead | lab | gname | str2;
        __m512i oc = _mm512_maskz_permutex2var_epi8((__mmask64)~own_dead, _mm512_load_si512((const void*)wfb_own), k, _mm512_load_si512((const void*)(wfb_own + 64)));
        oc = _mm512_mask_mov_epi8(oc, (__mmask64)(mname & ~dead), _mm512_set1_epi8(C_DOT));
        oc = _mm512_mask_mov_epi8(oc, (__mmask64)(mname_a & ~dead), _mm512_set1_epi8(C_ARROW));
        oc = _mm512_mask_sub_epi8(oc, (__mmask64)post, _mm512_set1_epi8((char)(63 + C_PINC)), k); // ++ is 63, -- is 62
        oc = _mm512_mask_mov_epi8(oc, (__mmask64)dname, _mm512_set1_epi8(C_DNAME));
        oc = _mm512_mask_mov_epi8(oc, (__mmask64)(sztc & ~drg), _mm512_set1_epi8(C_SIZET));
        oc = _mm512_mask_mov_epi8(oc, (__mmask64)(tern & ~dead), _mm512_set1_epi8(C_CPUSH));
        oc = _mm512_mask_mov_epi8(oc, (__mmask64)ctlc, _mm512_set1_epi8(C_COND));
        _mm512_store_si512((void*)(b->ocls + p), oc);

        // Reducer classes.
        const uint64_t ret = wfb_eq(k, 82u) & ~wfb_eq(kn, 22u);
        const uint64_t n2_ty = wfb_bit(wfb_lut(wfb_flags, kn2), FL_TK) | (b->tdm[w] >> 2) | (b->tdm[w + 1u] << 62);
        const uint64_t sze = szof & ~(wfb_eq(kn, 16u) & n2_ty) & ~drg;
        __m512i rc = _mm512_maskz_permutex2var_epi8((__mmask64)(ix | ret | sze), _mm512_load_si512((const void*)wfb_infix), k, _mm512_load_si512((const void*)(wfb_infix + 64)));
        rc = _mm512_mask_mov_epi8(rc, (__mmask64)px, wfb_lut(wfb_prefix, k));
        rc = _mm512_mask_mov_epi8(rc, (__mmask64)(castc & ~drg), _mm512_set1_epi8(C_CAST));
        rc = _mm512_mask_mov_epi8(rc, (__mmask64)(tern & ~dead), _mm512_set1_epi8(C_TRED));
        rc = _mm512_mask_mov_epi8(rc, (__mmask64)initeq, _mm512_set1_epi8(C_INIT));
        _mm512_store_si512((void*)(b->rcls + p), rc);
        const uint64_t red = (uint64_t)_mm512_test_epi8_mask(rc, rc);

        // Keys: depth in the high nibble, binding power in the low one.
        const __m512i dhi = _mm512_and_si512(_mm512_slli_epi16(dep, 4), _mm512_set1_epi8((char)0xf0));
        const __m512i lb0 = wfb_lut(wfb_lbp, k);
        const uint64_t nostop = (uint64_t)_mm512_movepi8_mask(lb0) | px | post | tyr | (drg & ~(semi | dsep));
        const __m512i lb = _mm512_mask_mov_epi8(_mm512_or_si512(dhi, lb0), (__mmask64)nostop, _mm512_set1_epi8((char)0xff));
        const __m512i lb1 = _mm512_mask_mov_epi8(lb, (__mmask64)(ctlc | stcol | (semi & d0) | (term & ~semi)), _mm512_setzero_si512());
        _mm512_store_si512((void*)(b->lbp + p), lb1);
        __m512i rb = wfb_lut(wfb_rbp, k);
        rb = _mm512_mask_mov_epi8(rb, (__mmask64)(px | castc), _mm512_set1_epi8(14));
        rb = _mm512_or_si512(dhi, rb);
        rb = _mm512_mask_sub_epi8(rb, (__mmask64)(tern | castc), rb, _mm512_set1_epi8(16)); // both sit on a closer, one level inside
        _mm512_store_si512((void*)(b->rbp + p), rb);
        _mm512_store_si512((void*)(b->depth + p), dep);

        // Event lists.
        const uint64_t callo = lp & pv_oe & ~dead & ~ctlo;
        const uint64_t grpo = lp & ~pv_oe & ~dead & ~ctlo;
        const uint64_t idxo = lk & ~dead;
        const uint64_t evc = (comma & ~dsep & ~dead);
        const uint64_t evx = (rp & ~dead & ~ctlc) | (rk & ~dead);
        const uint64_t ev = callo | grpo | idxo | evc | evx | ((quest | tern) & ~dead);
        // types: 0 group open, 1 call open, 2 index open, 3 comma, 4 closer (parens, brackets, ternary colon)
        const __m512i et = _mm512_or_si512(_mm512_or_si512(_mm512_maskz_set1_epi8((__mmask64)callo, 1), _mm512_maskz_set1_epi8((__mmask64)idxo, 2)),
                                           _mm512_or_si512(_mm512_maskz_set1_epi8((__mmask64)evc, 3), _mm512_maskz_set1_epi8((__mmask64)(evx | (tern & ~dead)), 4)));
        _mm512_storeu_si512((void*)(b->brty + nbr), _mm512_maskz_compress_epi8((__mmask64)ev, et));
        nbr = wfb_emit_pos(b->br, nbr, ev, p);
        nrd = wfb_emit_pos(b->rd, nrd, red, p);
        b->stb[w] = begin;
        b->rare[w] = rare | bad_ty;
    }
    b->nbr = nbr;
    b->nrd = nrd;
    memset(b->lbp + b->n, 0, WFB_PAD);
    memset(b->depth + b->n, 0, WFB_PAD);
}

// Step 3: match brackets with arrays indexed by depth; classify closers and commas; link each to what precedes it.
static void wfb_brackets(WfbBatch* b)
{
    static const uint8_t cls[8][4] = {
        {0u, 0u, 0u, 0u},
        {0u, 0u, 0u, 0u},
        {0u, 0u, 0u, 0u},
        {0u, C_ARG, 0u, 0u},       // comma inside group, call, index: a comma operator needs no node
        {0u, C_CALL, C_INDEX, 0u}, // closer of group, call, index
    };
    uint16_t last[260];
    uint8_t type[260];
    memset(last, 0, sizeof(last));
    memset(type, 0, sizeof(type));
    const uint32_t n = b->nbr;
    for (uint32_t i = 0u; i < n; i += 1u)
    {
        const uint32_t p = b->br[i];
        const uint32_t e = b->brty[i];
        const uint32_t open = (uint32_t)(e < 3u);
        const uint32_t d = (uint32_t)b->depth[p] + open;
        const uint32_t ty = open != 0u ? e : type[d];
        const uint16_t dflt = b->lt[p];
        b->lt[p] = cls[e][ty] != 0u ? last[d] : dflt;
        last[d] = (uint16_t)p;
        type[d] = (uint8_t)ty;
        b->ocls[p] = (uint8_t)(b->ocls[p] | cls[e][ty]);
    }
}

// Step 4: off[i] = distance to the nearest j > i with lbp[j] <= rbp[i], within 64 tokens.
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
    const __m512i iota1 = _mm512_add_epi8(_mm512_set_epi8(63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0), _mm512_set1_epi8(1));
    for (uint32_t p = 0u; p < n; p += 64u)
    {
        const __m512i rb = _mm512_load_si512((const void*)(b->rbp + p));
        __m512i idx = iota1;
        for (int l = 5; l >= 0; l -= 1)
        {
            const uint8_t* const m = b->mins[l];
            const __m512i v = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(m + p)), idx, _mm512_load_si512((const void*)(m + p + 64u)));
            const __mmask64 gt = _mm512_cmpgt_epu8_mask(v, rb);
            idx = _mm512_mask_add_epi8(idx, gt, idx, _mm512_set1_epi8((char)(1 << l)));
        }
        // idx is now the stop position relative to p when one exists within the window (index 127 at most).
        const __m512i v = _mm512_permutex2var_epi8(_mm512_load_si512((const void*)(b->mins[0] + p)), idx, _mm512_load_si512((const void*)(b->mins[0] + p + 64u)));
        const __mmask64 ok = _mm512_cmple_epu8_mask(v, rb) & _mm512_movepi8_mask(_mm512_xor_si512(idx, _mm512_set1_epi8((char)0x80)));
        const __m512i o = _mm512_sub_epi8(idx, _mm512_sub_epi8(iota1, _mm512_set1_epi8(1)));
        // Keys hold four bits of depth: a window that nests deeper hands its operators to the exact path.
        const __m512i top = _mm512_max_epu8(_mm512_load_si512((const void*)(b->depth + p)), _mm512_load_si512((const void*)(b->depth + p + 64u)));
        const uint64_t deep = (uint64_t)_mm512_cmpgt_epu8_mask(top, _mm512_set1_epi8(14));
        _mm512_store_si512((void*)(b->off + p), _mm512_maskz_mov_epi8(ok & (0u - (uint64_t)(deep == 0u)), o));
    }
}

// The token that ends the operator at p when it lies past the 64-token window, or where depth exceeds the keys' nibble:
// compares full depths.
__attribute__((noinline, cold)) static uint32_t wfb_long_extent(const WfbBatch* b, uint32_t p)
{
    const uint32_t c = b->rcls[p];
    const uint32_t outer = (uint32_t)(c == C_CAST || c == C_TRED); // both sit on a closer, one level inside
    const __m512i di = _mm512_set1_epi8((char)(b->depth[p] - outer));
    const __m512i pi = _mm512_set1_epi8((char)(b->rbp[p] & 15u));
    uint32_t found = b->n;
    for (uint32_t e = p + 1u; e < b->n; e += 64u)
    {
        const __m512i l = _mm512_loadu_si512((const void*)(b->lbp + e));
        const __m512i d = _mm512_loadu_si512((const void*)(b->depth + e));
        const uint64_t live = (uint64_t)_mm512_cmpneq_epi8_mask(l, _mm512_set1_epi8((char)0xff));
        const uint64_t lt = (uint64_t)_mm512_cmplt_epu8_mask(d, di);
        const uint64_t eq = (uint64_t)_mm512_mask_cmple_epu8_mask(_mm512_cmpeq_epi8_mask(d, di), _mm512_and_si512(l, _mm512_set1_epi8(15)), pi);
        const uint64_t m = live & (lt | eq);
        if (m != 0u)
        {
            found = e + (uint32_t)__builtin_ctzll(m);
            break;
        }
    }
    return found < b->n ? found : b->n;
}

// Step 5: postfix ranks.
static void wfb_ranks(WfbBatch* b)
{
    const uint32_t n = b->n;
    uint16_t* const base = b->base;
    memset(base, 0, ((size_t)n + 64u) * sizeof(uint16_t));
    const uint32_t nrd = b->nrd;
    for (uint32_t i = 0u; i < nrd; i += 1u)
    {
        const uint32_t p = b->rd[i];
        const uint32_t o = b->off[p];
        uint32_t e = p + o;
        if (__builtin_expect(o == 0u, 0))
        {
            e = wfb_long_extent(b, p);
        }
        b->re[i] = (uint16_t)e;
        base[e] = (uint16_t)(base[e] + 1u);
    }
    // Exclusive prefix sum of (reductions + own node), and the list of own nodes.
    __m512i carry = _mm512_setzero_si512();
    const __m512i z = _mm512_setzero_si512();
    uint32_t nown = 0u;
    for (uint32_t p = 0u; p < n; p += 64u)
    {
        const __m512i oc = _mm512_load_si512((const void*)(b->ocls + p));
        const uint64_t own = (uint64_t)_mm512_test_epi8_mask(oc, oc);
        nown = wfb_emit_pos(b->own, nown, own, p);
        for (uint32_t h = 0u; h < 2u; h += 1u)
        {
            uint16_t* const at = base + p + h * 32u;
            const __m512i v0 = _mm512_sub_epi16(_mm512_load_si512((const void*)at), _mm512_movm_epi16((__mmask32)(own >> (h * 32u))));
            __m512i v = _mm512_add_epi16(v0, _mm512_bslli_epi128(v0, 2));
            v = _mm512_add_epi16(v, _mm512_bslli_epi128(v, 4));
            v = _mm512_add_epi16(v, _mm512_bslli_epi128(v, 8));
            const __m512i t = _mm512_shuffle_epi8(v, _mm512_set1_epi16(0x0f0e));
            v = _mm512_add_epi16(_mm512_add_epi16(v, _mm512_alignr_epi64(t, z, 6)), _mm512_add_epi16(_mm512_alignr_epi64(t, z, 4), _mm512_alignr_epi64(t, z, 2)));
            const __m512i inc = _mm512_add_epi16(v, carry);
            _mm512_store_si512((void*)at, _mm512_sub_epi16(inc, v0));
            carry = _mm512_permutexvar_epi16(_mm512_set1_epi16(31), inc);
        }
    }
    b->nown = nown;
    const uint32_t nn = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(carry)) & 0xffffu;
    base[n] = (uint16_t)(base[n] + nn);
    b->nn = nn + (uint32_t)(base[n] - nn);

    // Reducers, last first: each takes the next rank of the token that ends it. A prefix operator's only operand is
    // the node before it; an infix operator's left operand is the last node produced up to its own token.
    for (uint32_t i = nrd; i != 0u; i -= 1u)
    {
        const uint32_t p = b->rd[i - 1u];
        const uint32_t e = b->re[i - 1u];
        const uint32_t c = b->rcls[p];
        const uint32_t r = base[e];
        const uint32_t left = (uint32_t)base[p + 1u] - 1u;
        base[e] = (uint16_t)(r + 1u);
        b->nk[r] = (uint8_t)c;
        b->np[r] = (uint16_t)p;
        b->nl[r] = (uint16_t)(c >= C_FIRST_UNARY ? r - 1u : left);
    }
    for (uint32_t i = 0u; i < nown; i += 1u)
    {
        const uint32_t p = b->own[i];
        const uint32_t r = base[p];
        const uint32_t q = b->lt[p];
        b->nk[r] = b->ocls[p];
        b->np[r] = (uint16_t)p;
        b->nl[r] = (uint16_t)(base[(q + 1u) & 0xffffu] - 1u);
    }
}

// Step 6: heights and the counting sort by (height, class).
static void wfb_schedule(WfbBatch* b)
{
    const uint32_t nn = b->nn;
    uint8_t* const nh = b->nh;
    memset(nh, 0, ((size_t)nn + 127u) & ~(size_t)63u);
    uint32_t nop = 0u;
    for (uint32_t r = 0u; r < nn; r += 64u)
    {
        const uint64_t live = nn - r >= 64u ? ~UINT64_C(0) : (UINT64_C(1) << (nn - r)) - 1u;
        const uint64_t m = live & (uint64_t)_mm512_cmpge_epu8_mask(_mm512_load_si512((const void*)(b->nk + r)), _mm512_set1_epi8(C_FIRST_OP));
        nop = wfb_emit_pos(b->ops, nop, m, r);
    }
    b->nop = nop;
    uint32_t* const cnt = b->bucket;
    memset(cnt, 0, sizeof(b->bucket));
    uint16_t* const key = b->order + WFB_MAX_TOK * 2u; // scratch half
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        const uint32_t r = b->ops[i];
        const uint32_t hl = nh[b->nl[r]];
        const uint32_t hr = nh[(ptrdiff_t)r - 1]; // nh has a guard byte in front
        const uint32_t h0 = (hl > hr ? hl : hr) + 1u;
        const uint32_t h = h0 < WFB_HEIGHTS ? h0 : WFB_HEIGHTS - 1u;
        nh[r] = (uint8_t)h;
        const uint32_t k = h * WFB_CLASSES + b->nk[r];
        key[i] = (uint16_t)k;
        cnt[k + 1u] += 1u;
    }
    uint32_t sum = 0u;
    for (uint32_t k = 0u; k <= WFB_HEIGHTS * WFB_CLASSES; k += 1u)
    {
        sum += cnt[k];
        cnt[k] = sum;
    }
    for (uint32_t i = 0u; i < nop; i += 1u)
    {
        const uint32_t k = key[i];
        const uint32_t at = cnt[k];
        cnt[k] = at + 1u;
        b->order[at] = b->ops[i];
    }
    // cnt[k] is now the end of bucket k, which is the start of bucket k + 1.
}

static void wfb_parse(WfbBatch* b)
{
    wfb_candidates(b);
    wfb_blocks(b);
    wfb_brackets(b);
    wfb_extents(b);
    wfb_ranks(b);
}
