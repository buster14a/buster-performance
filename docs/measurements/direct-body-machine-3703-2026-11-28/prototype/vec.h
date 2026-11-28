// The body machine's vector passes: a body's tokens read 64 a step into masks and byte columns, its statements walked
// by searches over them, and its expressions' records made without a stack: each operator's operand ends where the
// first token of a lower key stands (a compare of 64 keys), and a record's place in the postfix order is a prefix sum.
//
//   1. vec_index   the brackets' depth by a prefix sum, the identifiers that are no member's name
//   2. vec_walk    the statements: each expression's range and context; its identifiers' facts, loaded in one loop
//   3. vec_roles   each expression token's role (operand, prefix, binary, postfix, a type name's) and its key
//   4. vec_bounds  each operator's right end, by a compare of the keys after it
//   5. vec_emit    the records' places by prefix sums, and the records
//
// What a pass does not take (a statement expression, a body past the arrays, a count past a byte) sends the body to
// the reference path; an expression with a token or a fact outside the tables goes there alone.
#ifndef BODY_VEC_H
#define BODY_VEC_H

#include "body.h"
#include "twin.h"
#include <x86intrin.h>

// The passes apart in a profile (-DPASS_NOINLINE='__attribute__((noinline))').
#ifndef PASS_NOINLINE
#define PASS_NOINLINE
#endif

enum
{
    VB_IDENTLEAF, VB_EXPR, VB_TD, VB_COLD, VB_BAD, VB_OWN_IDENT, VB_OWN_LIT, VB_OWN_STR, VB_OWN_SIZEOF, VB_MEMBER, VB_POSTINC, VB_COND, VB_CLOSE,
    VB_CALLCLOSE, VB_SUBCLOSE, VB_GROUPCLOSE, VB_BINARY, VB_PREFIX, VB_CAST, VB_COMMA, VB_SEP, VB_CALLOPEN, VB_SUBOPEN, VB_CALLED, VB_LASTARG, VB_CALLEE, VB_REREAD, VB_EVENT, VB_COUNT
};

#define VEC_FALLBACK 1u     // the body goes to the reference path

typedef struct Vec Vec;
struct Vec
{
    // By token of the body.
    uint8_t* pdepth;      // the brackets' depth: an opening one's is its group's outside, as its closing one's
    uint8_t* kdepth;      // an expression's own depth: groups, calls, subscripts and conditionals' middles
    uint8_t* key;         // the token's key: its depth and precedence where it bounds an operand, 0xff where it is inside one
    uint8_t* skey;        // an operator's key to search with (one less where it associates to the right)
    uint8_t* hist;        // the operators that end at the token
    uint8_t* rank;        // an operator's place among those that end where it does
    uint8_t* argc;        // a call's arguments, at its `)`; an argument's place among them, at the `,` that ends it
    uint8_t* rop;         // by record: its operator, for the sweep's search of the operators' records (0x80 with it: in sizeof's operand)
    uint64_t* opbits;     // by record, a bit each: an operator's record; one that modifies a variable; an `&`; one refused
    uint64_t* modbits;
    uint64_t* addrbits;
    uint64_t* refbits;
    uint64_t* membits;    // a member's record (`.`, `->`) where code is made; a leaf's
    uint64_t* leafbits;
    uint32_t* dead;       // the records of expressions the reference parser read again: first and count, a pair each
    uint32_t dead_count;
    uint16_t* q;          // the records before the token's own (operators that end at it included)
    uint16_t* c;          // the tokens before it that make a record (a `?` makes two)
    uint32_t* bound;      // an operator's right end
    uint32_t* opener;     // a closing bracket's opening one; a `?`'s `:`; an argument's `,`'s call's `(`
    uint64_t* bits[VB_COUNT];
    uint32_t blocks;
    uint32_t flags;
    uint32_t records;     // the body's records by the vector passes
    uint32_t cap;
    uint64_t slow_exprs;  // expressions the reference parser read, and their tokens
    uint64_t slow_tokens;
    uint64_t fallbacks;   // bodies the reference path read whole
    uint64_t ticks[8];    // the passes' TSC ticks, where they are read apart
    bool split;
};

static void* vec_alloc(size_t bytes)
{
    // 256 bytes before and after, zero: a search may read past a body's ends.
    uint8_t* p = (uint8_t*)aligned_alloc(64, (bytes + 512u + 63u) & ~(size_t)63u);
    memset(p, 0, (bytes + 512u + 63u) & ~(size_t)63u);
    return p + 256;
}

static void vec_init(Vec* v, uint32_t cap)
{
    memset(v, 0, sizeof(*v));
    v->cap = cap;
    v->pdepth = (uint8_t*)vec_alloc(cap);
    v->kdepth = (uint8_t*)vec_alloc(cap);
    v->key = (uint8_t*)vec_alloc(cap);
    v->skey = (uint8_t*)vec_alloc(cap);
    v->hist = (uint8_t*)vec_alloc(cap);
    v->rank = (uint8_t*)vec_alloc(cap);
    v->argc = (uint8_t*)vec_alloc(cap);
    v->rop = (uint8_t*)vec_alloc((size_t)cap + 4096u);
    v->opbits = (uint64_t*)vec_alloc((size_t)cap / 8u + 64u);
    v->modbits = (uint64_t*)vec_alloc((size_t)cap / 8u + 64u);
    v->addrbits = (uint64_t*)vec_alloc((size_t)cap / 8u + 64u);
    v->refbits = (uint64_t*)vec_alloc((size_t)cap / 8u + 64u);
    v->membits = (uint64_t*)vec_alloc((size_t)cap / 8u + 64u);
    v->leafbits = (uint64_t*)vec_alloc((size_t)cap / 8u + 64u);
    v->dead = (uint32_t*)vec_alloc((size_t)cap * 4u);
    v->q = (uint16_t*)vec_alloc((size_t)cap * 2u);
    v->c = (uint16_t*)vec_alloc((size_t)cap * 2u);
    v->bound = (uint32_t*)vec_alloc((size_t)cap * 4u);
    v->opener = (uint32_t*)vec_alloc((size_t)cap * 4u);
    for (uint32_t i = 0; i < VB_COUNT; i += 1) { v->bits[i] = (uint64_t*)vec_alloc((size_t)cap / 8u + 64u); }
}

// The class of a token's kind in an expression, a bit a property (a permute's table of 128 bytes).
#define CA_OAFTER 0x01u   // an operand ends with it: a name, a literal, `)`, `]`
#define CA_INCDEC 0x02u
#define CA_AMBIG 0x04u    // + - * &: a prefix operator where a value is expected, else a binary one
#define CA_PREFIX 0x08u   // ~ !
#define CA_BINARY 0x10u   // a binary operator alone
#define CA_TYPEKW 0x20u   // a keyword that starts a type name
#define CA_LITERAL 0x40u
#define CA_BAD 0x80u      // a token the vector passes take in no expression
static uint8_t vec_class[128];
static uint8_t vec_prec[128];     // a binary operator's precedence; 0x10 where it associates to the right
static uint8_t vec_prefix_node[128];
static uint8_t vec_literal_node[128];

static void vec_tables(void)
{
    memset(vec_class, CA_BAD, sizeof(vec_class));
    static const uint8_t oafter[] = { K_IDENT, K_INT_LIT, K_FLOAT_LIT, K_CHAR_LIT, K_STR_LIT, K_RPAREN, K_RBRACKET, K_INT_U32, K_INT_I64, K_INT_U64, K_FLOAT32, K_KW_FUNC };
    static const uint8_t literal[] = { K_INT_LIT, K_FLOAT_LIT, K_CHAR_LIT, K_INT_U32, K_INT_I64, K_INT_U64, K_FLOAT32 };
    static const uint8_t plain[] = { K_LPAREN, K_LBRACKET, K_COMMA, K_DOT, K_ARROW, K_QUESTION, K_COLON, K_KW_SIZEOF, K_KW_ALIGNOF };
    for (uint32_t i = 0; i < sizeof(oafter); i += 1) { vec_class[oafter[i]] = CA_OAFTER; }
    for (uint32_t i = 0; i < sizeof(literal); i += 1) { vec_class[literal[i]] |= CA_LITERAL; }
    for (uint32_t i = 0; i < sizeof(plain); i += 1) { vec_class[plain[i]] = 0; }
    vec_class[K_INC] = CA_INCDEC;
    vec_class[K_DEC] = CA_INCDEC;
    vec_class[K_PLUS] = CA_AMBIG;
    vec_class[K_MINUS] = CA_AMBIG;
    vec_class[K_STAR] = CA_AMBIG;
    vec_class[K_AMP] = CA_AMBIG;
    vec_class[K_TILDE] = CA_PREFIX;
    vec_class[K_BANG] = CA_PREFIX;
    for (uint32_t k = 0; k < 64u; k += 1)
    {
        const uint8_t prec = binary_prec(k);
        if (prec >= 2u && k != K_QUESTION)
        {
            if ((vec_class[k] & CA_AMBIG) == 0) { vec_class[k] = CA_BINARY; }
            vec_prec[k] = (uint8_t)(prec | (k >= K_ASSIGN && k <= K_SHR_ASSIGN ? 0x10u : 0u));
        }
    }
    for (uint32_t k = 64; k < 128u; k += 1)
    {
        if (((TYPE_NAME_KEYWORDS >> (k - 64u)) & 1u) != 0) { vec_class[k] = CA_TYPEKW; }
    }
    vec_prefix_node[K_PLUS] = N_PLUS1;
    vec_prefix_node[K_MINUS] = N_MINUS1;
    vec_prefix_node[K_TILDE] = N_TILDE;
    vec_prefix_node[K_BANG] = N_BANG;
    vec_prefix_node[K_STAR] = N_DEREF;
    vec_prefix_node[K_AMP] = N_ADDR;
    vec_prefix_node[K_INC] = N_PREINC;
    vec_prefix_node[K_DEC] = N_PREDEC;
    vec_prefix_node[K_KW_SIZEOF] = N_SIZEOF_E;
    vec_literal_node[K_INT_LIT] = N_INT;
    vec_literal_node[K_INT_U32] = N_UINT;
    vec_literal_node[K_INT_I64] = N_I64;
    vec_literal_node[K_INT_U64] = N_U64;
    vec_literal_node[K_CHAR_LIT] = N_CHAR;
    vec_literal_node[K_FLOAT_LIT] = N_F64;
    vec_literal_node[K_FLOAT32] = N_F32;
}

// Byte i: the bits of MASK at or below i, counted.
static inline __m512i vec_prefix_bits(uint64_t mask)
{
    const __m512i lane_low = _mm512_set_epi64(0x00ffffffffffffffLL, 0x0000ffffffffffffLL, 0x000000ffffffffffLL, 0x00000000ffffffffLL, 0x0000000000ffffffLL,
                                              0x000000000000ffffLL, 0x00000000000000ffLL, 0);
    const __m512i spread = _mm512_set4_epi32(0x08080808, 0x08080808, 0x00000000, 0x00000000);
    const __m512i ones = _mm512_maskz_set1_epi8((__mmask64)mask, 1);
    const __m512i within = _mm512_mullo_epi64(ones, _mm512_set1_epi64(0x0101010101010101LL));
    const __m512i before = _mm512_popcnt_epi64(_mm512_and_si512(_mm512_set1_epi64((long long)mask), lane_low));
    return _mm512_add_epi8(within, _mm512_shuffle_epi8(before, spread));
}

// Byte i: the sum of V's bytes at or below i (a block's total under 256).
static inline __m512i vec_prefix_bytes(__m512i v)
{
    const __m512i spread = _mm512_set4_epi32(0x08080808, 0x08080808, 0x00000000, 0x00000000);
    const __m512i within = _mm512_mullo_epi64(v, _mm512_set1_epi64(0x0101010101010101LL));
    const __m512i lanes = _mm512_sad_epu8(v, _mm512_setzero_si512());
    const __m512i s1 = _mm512_add_epi64(lanes, _mm512_maskz_permutexvar_epi64(0xfe, _mm512_set_epi64(6, 5, 4, 3, 2, 1, 0, 0), lanes));
    const __m512i s2 = _mm512_add_epi64(s1, _mm512_maskz_permutexvar_epi64(0xfc, _mm512_set_epi64(5, 4, 3, 2, 1, 0, 0, 0), s1));
    const __m512i s4 = _mm512_add_epi64(s2, _mm512_maskz_permutexvar_epi64(0xf0, _mm512_set_epi64(3, 2, 1, 0, 0, 0, 0, 0), s2));
    const __m512i before = _mm512_sub_epi64(s4, lanes);
    return _mm512_add_epi8(within, _mm512_shuffle_epi8(before, spread));
}

static inline uint64_t vec_eq(__m512i k, uint8_t kind) { return _mm512_cmpeq_epi8_mask(k, _mm512_set1_epi8((char)kind)); }

// --------------------------------------------------------------------------------------------------------------------
// 1. The index.

PASS_NOINLINE static void vec_index(Machine* m, Vec* v)
{
    const uint32_t n = m->end - m->begin;
    const uint32_t blocks = (n + 63u) / 64u;
    const uint8_t* kinds = m->kinds + m->begin;
    v->blocks = blocks;
    v->flags = 0;
    uint32_t base = 0;
    uint64_t statement_expression = 0;
    uint32_t deepest = 0;
    for (uint32_t b = 0; b < blocks; b += 1)
    {
        const __m512i k = _mm512_loadu_si512(kinds + (size_t)b * 64u);
        const __m512i kp = _mm512_loadu_si512(kinds + (size_t)b * 64u - 1u);
        const __m512i kn = _mm512_loadu_si512(kinds + (size_t)b * 64u + 1u);
        const uint64_t valid = b + 1u < blocks || (n & 63u) == 0 ? ~UINT64_C(0) : _bzhi_u64(~UINT64_C(0), n & 63u);
        const uint64_t lparen = vec_eq(k, K_LPAREN);
        const uint64_t opens = (lparen | vec_eq(k, K_LBRACKET)) & valid;
        const uint64_t closes = (vec_eq(k, K_RPAREN) | vec_eq(k, K_RBRACKET)) & valid;
        const uint64_t member_before = vec_eq(kp, K_DOT) | vec_eq(kp, K_ARROW);
        statement_expression |= lparen & vec_eq(kn, K_LBRACE) & valid;
        const __m512i depth = _mm512_add_epi8(_mm512_set1_epi8((char)base), _mm512_sub_epi8(vec_prefix_bits(opens << 1), vec_prefix_bits(closes)));
        _mm512_storeu_si512(v->pdepth + (size_t)b * 64u, depth);
        base += (uint32_t)__builtin_popcountll(opens) - (uint32_t)__builtin_popcountll(closes);
        deepest = base > deepest ? base : deepest;
        // (A member's name is no leaf, and a tag's after its keyword is no symbol's.)
        const uint64_t tag_before = vec_eq(kp, K_KW_STRUCT) | vec_eq(kp, K_KW_UNION) | vec_eq(kp, K_KW_ENUM);
        v->bits[VB_IDENTLEAF][b] = vec_eq(k, K_IDENT) & ~member_before & ~tag_before & valid;
        v->bits[VB_EXPR][b] = 0;
        v->bits[VB_TD][b] = 0;
        v->bits[VB_COLD][b] = 0;
        v->bits[VB_CALLEE][b] = 0;
        v->bits[VB_REREAD][b] = 0;
        v->bits[VB_EVENT][b] = 0;
        _mm512_storeu_si512(v->hist + (size_t)b * 64u, _mm512_setzero_si512());
    }
    v->bits[VB_EVENT][blocks] = 0;
    v->bits[VB_EXPR][blocks] = 0;
    v->bits[VB_TD][blocks] = 0;
    v->bits[VB_COLD][blocks] = 0;
    v->bits[VB_CALLEE][blocks] = 0;
    v->bits[VB_REREAD][blocks] = 0;
    _mm512_storeu_si512(v->hist + (size_t)blocks * 64u, _mm512_setzero_si512());
    // (A statement expression's `;`s, and a depth past a byte's half: the reference path's.)
    if (statement_expression != 0 || deepest > 100u || base != 0) { v->flags |= VEC_FALLBACK; }
}

// --------------------------------------------------------------------------------------------------------------------
// 2. The walk.

// The names' facts: every identifier of the body that is no member's or tag's name gets its fact as the body's events
// leave it where it stands, 16 bytes a name, in one loop over the body's identifiers. The events' places are a bitmap,
// so that a name is asked nothing but where one stands before it in its 64 tokens.
PASS_NOINLINE static void vec_facts(Machine* m, Vec* v)
{
    const uint32_t n = m->end - m->begin;
    const uint32_t* data = m->data + m->begin;
    const LeafFact* facts = m->facts;
    LeafFact* tokfact = m->tokfact;
    uint64_t* at_event = v->bits[VB_EVENT];
    const MEvent* events = m->events;
    const uint32_t event_count = m->event_count;
    for (uint32_t e = 0; e < event_count; e += 1)
    {
        const uint32_t at = events[e].pos <= m->begin ? 0u : events[e].pos - m->begin;
        if (at < n) { at_event[at >> 6] |= UINT64_C(1) << (at & 63u); }
    }
    uint32_t e = 0;
    for (uint32_t b = 0; b < v->blocks; b += 1)
    {
        uint64_t names = v->bits[VB_IDENTLEAF][b];
        uint64_t pending = at_event[b];
        uint64_t typedefs = 0;
        uint64_t cold = 0;
        uint64_t callee = 0;
        while (names != 0)
        {
            const uint32_t bit = (uint32_t)__builtin_ctzll(names);
            const uint32_t at = b * 64u + bit;
            const uint64_t upto = (UINT64_C(2) << bit) - 1u;
            if ((pending & upto) != 0)
            {
                while (e < event_count && events[e].pos <= m->begin + at) { machine_apply(m, events + e); e += 1u; }
                pending &= ~upto;
            }
            const __m128i fact = _mm_loadu_si128((const __m128i*)(facts + data[at]));
            _mm_storeu_si128((__m128i*)(tokfact + at), fact);
            const uint32_t kind = (uint32_t)_mm_extract_epi8(fact, 6);
            if ((kind & (LEAF_COLD | LEAF_CALLEE)) != 0 || (kind & LEAF_KIND_MASK) == FK_TYPEDEF)
            {
                typedefs |= (uint64_t)((kind & LEAF_KIND_MASK) == FK_TYPEDEF) << bit;
                cold |= (uint64_t)(kind >> 7) << bit;
                callee |= (uint64_t)((kind >> 6) & 1u) << bit;
            }
            names &= names - 1u;
        }
        if (pending != 0)
        {
            while (e < event_count && events[e].pos < m->begin + (b + 1u) * 64u) { machine_apply(m, events + e); e += 1u; }
        }
        v->bits[VB_TD][b] = typedefs;
        v->bits[VB_COLD][b] = cold;
        v->bits[VB_CALLEE][b] = callee;
    }
    while (e < event_count) { machine_apply(m, events + e); e += 1u; }
}

typedef struct VecWalk VecWalk;
struct VecWalk
{
    Machine* m;
    Vec* v;
    uint32_t event;       // the events passed so far
    uint32_t bind_pos;    // the last binding passed: where, whose, and the name's type after it
    uint32_t bind_ident;
    FType bind_type;
};

// The events up to POS passed (the facts' pass applied them): the last name bound, for a declaration's initializer.
PASS_NOINLINE static void walk_apply(VecWalk* w, uint32_t pos)
{
    Machine* m = w->m;
    uint32_t e = w->event;
    while (e < m->event_count && m->events[e].pos <= pos)
    {
        const MEvent* ev = m->events + e;
        if (ev->is_tag == 0)
        {
            if (ev->what == DG_BIND) { w->bind_pos = ev->pos; w->bind_ident = ev->ident; w->bind_type = ev->leaf.type; }
            else if (ev->ident == w->bind_ident) { w->bind_type = ev->leaf.type; }
        }
        e += 1u;
    }
    w->event = e;
}

// The first token from POS on of kind A or B at the depth of the token at AT.
PASS_NOINLINE static uint32_t walk_find(const Machine* m, const Vec* v, uint32_t pos, uint32_t at, uint8_t kind_a, uint8_t kind_b)
{
    const __m512i depth = _mm512_set1_epi8((char)v->pdepth[at - m->begin]);
    uint32_t p = pos;
    uint32_t found = m->end;
    while (p < m->end)
    {
        const __m512i k = _mm512_loadu_si512(m->kinds + p);
        const __m512i d = _mm512_loadu_si512(v->pdepth + (p - m->begin));
        const uint64_t hit = (vec_eq(k, kind_a) | vec_eq(k, kind_b)) & _mm512_cmpeq_epi8_mask(d, depth);
        if (hit != 0) { found = p + (uint32_t)__builtin_ctzll(hit); break; }
        p += 64u;
    }
    return found < m->end ? found : m->end;
}

// The bracket that closes the one at OPEN: the first token after it at its depth.
PASS_NOINLINE static uint32_t walk_match(const Machine* m, const Vec* v, uint32_t open)
{
    const __m512i depth = _mm512_set1_epi8((char)v->pdepth[open - m->begin]);
    uint32_t p = open + 1u;
    uint32_t found = m->end;
    while (p < m->end)
    {
        const uint64_t hit = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(v->pdepth + (p - m->begin)), depth);
        if (hit != 0) { found = p + (uint32_t)__builtin_ctzll(hit); break; }
        p += 64u;
    }
    return found < m->end ? found : m->end;
}

// An expression's tokens [START, END): its bits, and its identifiers' facts, each where it stands.
PASS_NOINLINE static void walk_gather(VecWalk* w, uint32_t start, uint32_t end)
{
    Machine* m = w->m;
    Vec* v = w->v;
    const uint32_t s = start - m->begin;
    const uint32_t e = end - m->begin;
    for (uint32_t word = s >> 6; word <= ((e - 1u) >> 6) && s < e; word += 1)
    {
        const uint32_t lo = word == (s >> 6) ? (s & 63u) : 0u;
        const uint32_t hi = word == ((e - 1u) >> 6) ? ((e - 1u) & 63u) + 1u : 64u;
        const uint64_t range = (hi == 64u ? ~UINT64_C(0) : _bzhi_u64(~UINT64_C(0), hi)) & ~_bzhi_u64(~UINT64_C(0), lo);
        v->bits[VB_EXPR][word] |= range;
    }
}

static inline uint32_t walk_unit(Machine* m, uint32_t start)
{
    const uint32_t index = m->unit_count;
    m->units[index] = (Unit){ .first = m->expr_count, .start = start };
    m->unit_count = index + 1u;
    return index;
}

PASS_NOINLINE static void walk_expr(VecWalk* w, uint32_t start, uint32_t end, uint8_t context, bool stop_at_comma, FType target, uint32_t unit)
{
    Machine* m = w->m;
    walk_apply(w, start);
    if (end > start)
    {
        walk_gather(w, start, end);
        m->exprs[m->expr_count++] = (Expr){ .start = start, .end = end, .context = context, .stop_at_comma = stop_at_comma, .target = target, .unit = unit,
                                            .after_return = (uint8_t)(context == CTX_RETURN) };
        m->units[unit].count += 1u;
    }
    else
    {
        m->units[unit].refuse = R_SHAPE;
    }
}

static inline bool walk_type_start(const Machine* m, uint32_t pos)
{
    const uint32_t k = m->kinds[pos];
    bool starts = false;
    if (k == K_IDENT) { starts = (m->tokfact[pos - m->begin].kind & LEAF_KIND_MASK) == FK_TYPEDEF; }
    else { starts = k >= 64u && ((TYPE_NAME_KEYWORDS >> ((k - 64u) & 63u)) & 1u) != 0; }
    return starts;
}

// A declaration from POS to its `;`, as twin_declaration reads one: each initializer that is an expression.
PASS_NOINLINE static uint32_t walk_declaration(VecWalk* w, uint32_t pos, uint32_t unit)
{
    Machine* m = w->m;
    const uint8_t* const kinds = m->kinds;
    Vec* v = w->v;
    // The specifiers' words and the first declarator's: a storage class among them (a static's initializer is a
    // constant the generator's own evaluator reads; a typedef and an extern have none), and whether anything follows.
    uint32_t p = pos;
    bool storage = false;
    uint32_t k = kinds[p];
    while (k != K_ASSIGN && k != K_COMMA && k != K_SEMI && k != K_LPAREN && k != K_LBRACKET && k != K_LBRACE && k != K_EOF)
    {
        storage = storage || k == K_KW_STATIC || k == K_KW_TYPEDEF || k == K_KW_EXTERN;
        p += 1u;
        k = kinds[p];
    }
    if (k == K_SEMI) { return p + 1u; }
    const uint32_t semi = statement_semi(m, pos);
    if (storage) { return semi + 1u; }
    // The declarators: an `=` outside every bracket starts an initializer.
    uint32_t brackets = 0;
    while (p < semi)
    {
        k = kinds[p];
        if (k == K_LPAREN || k == K_LBRACKET || k == K_LBRACE) { brackets += 1u; p += 1u; continue; }
        if (k == K_RPAREN || k == K_RBRACKET || k == K_RBRACE) { brackets -= 1u; p += 1u; continue; }
        if (brackets != 0 || k != K_ASSIGN) { p += 1u; continue; }
        const uint32_t name = p - 1u;
        const uint32_t value = p + 1u;
        walk_apply(w, p);
        const bool bound = w->bind_pos == p && kinds[name] == K_IDENT && w->bind_ident == m->data[name];
        uint32_t next = value;
        const bool zero = kinds[value] == K_LBRACE && kinds[value + 1u] == K_INT_LIT && m->data[value + 1u] == 0 &&
                          (kinds[value + 2u] == K_RBRACE || (kinds[value + 2u] == K_COMMA && kinds[value + 3u] == K_RBRACE));
        const bool literal = kinds[value] == K_STR_LIT || (kinds[value] == K_LBRACE && kinds[value + 1u] == K_STR_LIT);
        if (!bound)
        {
            if (!(kinds[name] == K_RBRACKET && (literal || zero))) { m->units[unit].refuse = R_SHAPE; }
        }
        else
        {
            const FType type = w->bind_type;
            const bool chars = ft_is_array(type) && (m->ctypes[type & FT_CIDX_MASK].inner & FT_PLAIN & ~1u) == T_I8;
            if (ft_is_unsupported(type)) { m->units[unit].refuse = R_TYPE; }
            else if (chars && literal) { }
            else if (ft_is_scalar(type) || (ft_is_record(type) && kinds[value] != K_LBRACE))
            {
                if (kinds[value] == K_LBRACE) { m->units[unit].refuse = R_SHAPE; }
                else
                {
                    // The initializer ends at the first `,` or `;` outside brackets; a conditional's middle may hold a
                    // `,` of its own, which the reference walk reads.
                    const uint32_t end = walk_find(m, v, value, pos, K_COMMA, K_SEMI);
                    uint32_t questions = 0;
                    uint32_t colons = 0;
                    for (uint32_t t = value; t < end; t += 1) { questions += kinds[t] == K_QUESTION; colons += kinds[t] == K_COLON; }
                    if (questions != colons)
                    {
                        const uint32_t whole = expr_end_by_brackets(m, value, true);
                        walk_expr(w, value, whole, CTX_STORE, true, type, unit);
                        v->bits[VB_REREAD][(value - m->begin) >> 6] |= UINT64_C(1) << ((value - m->begin) & 63u);
                        next = whole;
                    }
                    else { walk_expr(w, value, end, CTX_STORE, true, type, unit); next = end; }
                }
            }
            else if (!zero) { m->units[unit].refuse = R_SHAPE; }
        }
        uint32_t d = 0;
        uint32_t conditionals = 0;
        p = next > value ? next : value;
        while (p < semi)
        {
            const uint32_t kk = kinds[p];
            if (kk == K_LPAREN || kk == K_LBRACKET || kk == K_LBRACE) { d += 1u; }
            else if (kk == K_RPAREN || kk == K_RBRACKET || kk == K_RBRACE) { d -= 1u; }
            else if (kk == K_QUESTION && d == 0) { conditionals += 1u; }
            else if (kk == K_COLON && d == 0 && conditionals != 0) { conditionals -= 1u; }
            else if (kk == K_COMMA && d == 0 && conditionals == 0) { break; }
            p += 1u;
        }
    }
    return semi + 1u;
}

PASS_NOINLINE static void vec_walk(Machine* m, Vec* v)
{
    const uint8_t* const kinds = m->kinds;
    VecWalk walk = { .m = m, .v = v, .bind_pos = UINT32_MAX };
    VecWalk* w = &walk;
    m->node_count = 0;
    m->expr_count = 0;
    m->unit_count = 0;
    uint32_t depth = 1;
    uint32_t pos = m->begin + 1u;
    // `((void)(0));`, an assert's expansion without its condition: nine tokens' kinds as one compare.
    const __m128i assert_kinds = _mm_setr_epi8(K_LPAREN, K_LPAREN, K_KW_VOID, K_RPAREN, K_LPAREN, K_INT_LIT, K_RPAREN, K_RPAREN, K_SEMI, 0, 0, 0, 0, 0, 0, 0);
    while (depth != 0 && pos < m->end)
    {
        const uint32_t k = kinds[pos];
        if (k == K_RBRACE) { depth -= 1u; pos += 1u; continue; }
        if (k == K_LBRACE) { depth += 1u; pos += 1u; continue; }
        if (k == K_SEMI || k == K_KW_ELSE || k == K_KW_DO) { pos += 1u; continue; }
        if (k == K_LPAREN && (_mm_cmpeq_epi8_mask(_mm_loadu_si128((const __m128i*)(kinds + pos)), assert_kinds) & 0x1ffu) == 0x1ffu) { pos += 9u; continue; }
        if (k == K_KW_IF || k == K_KW_WHILE || k == K_KW_SWITCH)
        {
            const uint32_t unit = walk_unit(m, pos);
            const uint32_t close = walk_match(m, v, pos + 1u);
            walk_expr(w, pos + 2u, close, k == K_KW_SWITCH ? CTX_SWITCH : CTX_BRANCH, false, 0, unit);
            pos = close + 1u;
            continue;
        }
        if (k == K_KW_RETURN)
        {
            pos += 1u;
            if (kinds[pos] != K_SEMI)
            {
                const uint32_t unit = walk_unit(m, pos - 1u);
                const uint32_t semi = walk_find(m, v, pos, pos, K_SEMI, K_SEMI);
                walk_expr(w, pos, semi, CTX_RETURN, false, m->ret_type, unit);
                pos = semi;
            }
            pos += 1u;
            continue;
        }
        if (k == K_KW_CASE)
        {
            uint32_t d = 0;
            uint32_t conditionals = 0;
            pos += 1u;
            for (;;)
            {
                const uint32_t kk = kinds[pos];
                if (kk == K_EOF) { break; }
                if (kk == K_LPAREN || kk == K_LBRACKET) { d += 1u; }
                else if (kk == K_RPAREN || kk == K_RBRACKET) { d -= 1u; }
                else if (kk == K_QUESTION) { conditionals += 1u; }
                else if (kk == K_COLON && d == 0) { if (conditionals == 0) { break; } conditionals -= 1u; }
                pos += 1u;
            }
            pos += 1u;
            continue;
        }
        if (k == K_KW_DEFAULT) { pos += 2u; continue; }
        if (k == K_IDENT && kinds[pos + 1u] == K_COLON) { pos += 2u; continue; }
        if (k == K_KW_BREAK || k == K_KW_CONTINUE) { pos += 2u; continue; }
        if (k == K_KW_GOTO) { pos += 3u; continue; }
        if (k == K_KW_FOR)
        {
            const uint32_t unit = walk_unit(m, pos);
            const uint32_t close = walk_match(m, v, pos + 1u);
            uint32_t p = pos + 2u;
            walk_apply(w, p);
            uint32_t q = p;
            while (kinds[q] == K_KW_EXTENSION) { q += 1u; }
            if (kinds[p] == K_SEMI) { p += 1u; }
            else if (walk_type_start(m, q)) { p = walk_declaration(w, p, unit); }
            else
            {
                const uint32_t semi = walk_find(m, v, p, p, K_SEMI, K_SEMI);
                walk_expr(w, p, semi, CTX_DISCARD, false, 0, unit);
                p = semi + 1u;
            }
            if (p < close && kinds[p] != K_SEMI)
            {
                const uint32_t semi = walk_find(m, v, p, p, K_SEMI, K_SEMI);
                walk_expr(w, p, semi, CTX_BRANCH, false, 0, unit);
                p = semi;
            }
            p += 1u;
            if (p < close) { walk_expr(w, p, close, CTX_DISCARD, false, 0, unit); }
            pos = close + 1u;
            continue;
        }
        if (k == K_KW_ATTRIBUTE || k == K_KW_STATIC_ASSERT) { pos = walk_find(m, v, pos, pos, K_SEMI, K_SEMI) + 1u; continue; }
        if (k == K_KW_ASM)
        {
            const uint32_t unit = walk_unit(m, pos);
            m->units[unit].refuse = R_SHAPE;
            pos = walk_find(m, v, pos, pos, K_SEMI, K_SEMI) + 1u;
            continue;
        }
        walk_apply(w, pos);
        {
            uint32_t q = pos;
            while (kinds[q] == K_KW_EXTENSION) { q += 1u; }
            if (walk_type_start(m, q))
            {
                const uint32_t unit = walk_unit(m, pos);
                pos = walk_declaration(w, pos, unit);
                continue;
            }
        }
        {
            const uint32_t unit = walk_unit(m, pos);
            const uint32_t semi = walk_find(m, v, pos, pos, K_SEMI, K_SEMI);
            walk_expr(w, pos, semi, CTX_DISCARD, false, 0, unit);
            pos = semi + 1u;
        }
    }
    walk_apply(w, UINT32_MAX);
}

// --------------------------------------------------------------------------------------------------------------------
// 3. The roles and the keys.

PASS_NOINLINE static void vec_roles(Machine* m, Vec* v)
{
    uint64_t* const bits_bad = v->bits[VB_BAD];
    uint64_t* const bits_binary = v->bits[VB_BINARY];
    uint64_t* const bits_callclose = v->bits[VB_CALLCLOSE];
    uint64_t* const bits_called = v->bits[VB_CALLED];
    uint64_t* const bits_callee = v->bits[VB_CALLEE];
    uint64_t* const bits_callopen = v->bits[VB_CALLOPEN];
    uint64_t* const bits_cast = v->bits[VB_CAST];
    uint64_t* const bits_close = v->bits[VB_CLOSE];
    uint64_t* const bits_comma = v->bits[VB_COMMA];
    uint64_t* const bits_cond = v->bits[VB_COND];
    uint64_t* const bits_expr = v->bits[VB_EXPR];
    uint64_t* const bits_groupclose = v->bits[VB_GROUPCLOSE];
    uint64_t* const bits_lastarg = v->bits[VB_LASTARG];
    uint64_t* const bits_member = v->bits[VB_MEMBER];
    uint64_t* const bits_own_ident = v->bits[VB_OWN_IDENT];
    uint64_t* const bits_own_lit = v->bits[VB_OWN_LIT];
    uint64_t* const bits_own_sizeof = v->bits[VB_OWN_SIZEOF];
    uint64_t* const bits_own_str = v->bits[VB_OWN_STR];
    uint64_t* const bits_postinc = v->bits[VB_POSTINC];
    uint64_t* const bits_prefix = v->bits[VB_PREFIX];
    uint64_t* const bits_sep = v->bits[VB_SEP];
    uint64_t* const bits_subclose = v->bits[VB_SUBCLOSE];
    uint64_t* const bits_subopen = v->bits[VB_SUBOPEN];
    uint64_t* const bits_td = v->bits[VB_TD];
    uint32_t* const vopener = v->opener;
    uint8_t* const vargc = v->argc;
    uint8_t* const vkdepth = v->kdepth;
    uint8_t* const vkey = v->key;
    uint8_t* const vskey = v->skey;
    const uint32_t begin = m->begin;
    const uint8_t* kinds = m->kinds + begin;
    const __m512i class_lo = _mm512_loadu_si512(vec_class);
    const __m512i class_hi = _mm512_loadu_si512(vec_class + 64);
    const __m512i prec_lo = _mm512_loadu_si512(vec_prec);
    const __m512i prec_hi = _mm512_loadu_si512(vec_prec + 64);
    uint64_t carry_oafter = 0;    // the token before the block ends an operand
    unsigned char carry_cast = 0; // the block starts inside a cast's type name, or sizeof's
    unsigned char carry_sizeof = 0;
    uint32_t base = 0;            // the expression's depth at the block's first token
    for (uint32_t b = 0; b < v->blocks; b += 1)
    {
        const size_t at = (size_t)b * 64u;
        const __m512i k = _mm512_loadu_si512(kinds + at);
        const __m512i kp = _mm512_loadu_si512(kinds + at - 1u);
        const __m512i kn = _mm512_loadu_si512(kinds + at + 1u);
        const __m512i knn = _mm512_loadu_si512(kinds + at + 2u);
        const uint64_t expr = bits_expr[b];
        const uint64_t td = bits_td[b];
        const uint64_t td_after = bits_td[b + 1u];
        const __m512i cls = _mm512_permutex2var_epi8(class_lo, k, class_hi);
        const uint64_t c_oafter = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_OAFTER));
        const uint64_t c_incdec = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_INCDEC));
        const uint64_t c_ambig = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_AMBIG));
        const uint64_t c_prefix = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_PREFIX));
        const uint64_t c_binary = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_BINARY));
        const uint64_t c_typekw = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_TYPEKW));
        const uint64_t c_literal = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_LITERAL));
        const uint64_t c_bad = _mm512_test_epi8_mask(cls, _mm512_set1_epi8((char)CA_BAD));
        const uint64_t ident = vec_eq(k, K_IDENT);
        const uint64_t lparen = vec_eq(k, K_LPAREN);
        const uint64_t rparen = vec_eq(k, K_RPAREN);
        const uint64_t lbracket = vec_eq(k, K_LBRACKET);
        const uint64_t rbracket = vec_eq(k, K_RBRACKET);
        const uint64_t comma = vec_eq(k, K_COMMA);
        const uint64_t question = vec_eq(k, K_QUESTION);
        const uint64_t colon = vec_eq(k, K_COLON);
        const uint64_t str = vec_eq(k, K_STR_LIT);
        const uint64_t func = vec_eq(k, K_KW_FUNC);
        const uint64_t size_of = vec_eq(k, K_KW_SIZEOF);
        const uint64_t align_of = vec_eq(k, K_KW_ALIGNOF);
        const uint64_t member_op = vec_eq(k, K_DOT) | vec_eq(k, K_ARROW);
        const uint64_t member_before = vec_eq(kp, K_DOT) | vec_eq(kp, K_ARROW);
        const uint64_t sizeof_before = vec_eq(kp, K_KW_SIZEOF) | vec_eq(kp, K_KW_ALIGNOF);
        const uint64_t lparen_after = vec_eq(kn, K_LPAREN);
        // The token after starts a type name: a keyword, or a name the walk found a typedef's. And the one after that.
        const __m512i cls_n = _mm512_permutex2var_epi8(class_lo, kn, class_hi);
        const __m512i cls_nn = _mm512_permutex2var_epi8(class_lo, knn, class_hi);
        const uint64_t type_after = _mm512_test_epi8_mask(cls_n, _mm512_set1_epi8((char)CA_TYPEKW)) | (td >> 1) | (td_after << 63);
        const uint64_t type_after2 = _mm512_test_epi8_mask(cls_nn, _mm512_set1_epi8((char)CA_TYPEKW)) | (td >> 2) | (td_after << 62);

        // sizeof (type): from the keyword to the first `)`, a carry through the tokens that are no `)`.
        const uint64_t not_rparen = ~rparen;
        const uint64_t sizeof_type = (size_of | align_of) & lparen_after & type_after2 & expr;
        unsigned long long sum_sizeof = 0;
        const unsigned char carry_sizeof_out = _addcarry_u64(carry_sizeof, not_rparen, sizeof_type, &sum_sizeof);
        const uint64_t type_sizeof = not_rparen ^ sum_sizeof;

        // A cast's `(` stands where a value is expected, before a type name's start; its `)` ends no operand, so that a
        // `(` after it is in turn a cast's or a group's: found by rounds, each with the casts' `)`s of the round before.
        uint64_t cast_close = 0;
        uint64_t cast_open = 0;
        uint64_t type_cast = 0;
        uint64_t oafter = 0;
        uint64_t context_o = 0;
        unsigned char carry_cast_out = 0;
        bool unsettled = false;
        for (uint32_t round = 0; round < 6u; round += 1)
        {
            const uint64_t base_o = c_oafter & expr & ~cast_close;
            const uint64_t before_o = (base_o << 1) | carry_oafter;
            oafter = base_o | (c_incdec & expr & before_o);
            context_o = (oafter << 1) | carry_oafter;
            const uint64_t opens = lparen & ~context_o & type_after & ~sizeof_before & expr & ~type_sizeof;
            unsigned long long sum = 0;
            carry_cast_out = _addcarry_u64(carry_cast, not_rparen, opens, &sum);
            const uint64_t closes = (uint64_t)sum & rparen;
            type_cast = not_rparen ^ (uint64_t)sum;
            const bool settled = closes == cast_close && opens == cast_open;
            cast_close = closes;
            cast_open = opens;
            if (settled) { break; }
            unsettled = round == 5u;
        }
        const uint64_t type = type_cast | type_sizeof;
        const uint64_t in = expr & ~type;
        const uint64_t context_v = ~context_o;

        const uint64_t own_ident = ident & ~member_before & in;
        const uint64_t own_member = ident & member_before & in;
        const uint64_t own_lit = c_literal & in;
        const uint64_t own_str = (str | func) & ~(str & vec_eq(kp, K_STR_LIT)) & in;
        const uint64_t postinc = c_incdec & context_o & in;
        const uint64_t preinc = c_incdec & context_v & in;
        const uint64_t sizeof_expr = size_of & ~sizeof_type & in;
        const uint64_t prefix = ((c_ambig | c_prefix) & context_v & in) | preinc | sizeof_expr;
        const uint64_t binary = (c_ambig | c_binary) & context_o & in;
        const uint64_t q = question & in;
        const uint64_t colons = colon & in;
        const uint64_t commas = comma & in;
        const uint64_t group_open = lparen & context_v & in;
        const uint64_t call_open = lparen & context_o & in;
        const uint64_t sub_open = lbracket & context_o & in;
        const uint64_t close_paren = rparen & in;
        const uint64_t close_sub = rbracket & in;

        // What the passes don't take: a token of no expression's, a type keyword outside a type name, an operator where
        // it can't stand, a typedef's name as a value, a type name with brackets of its own, two steps in a row.
        uint64_t bad = (c_bad & expr) | (c_typekw & in) | (c_incdec & (c_incdec << 1) & expr) | (c_prefix & context_o & in) | (c_binary & context_v & in) |
                       (own_ident & td) | (type & (lparen | lbracket) & ~cast_open & ~(sizeof_type << 1)) | (align_of & ~sizeof_type & in) | (lbracket & context_v & in) |
                       ((q | colons | commas | close_paren | close_sub | member_op) & context_v & in & ~(close_paren & (call_open << 1))) |
                       ((own_ident | own_lit | own_str) & context_o) | (unsettled ? expr : 0u) | (bits_callee[b] & ~lparen_after & expr);
        bits_bad[b] = bad;

        // The expression's depth: an opening token's is its group's outside, as its closing one's.
        const uint64_t opens_e = group_open | call_open | sub_open | q;
        const uint64_t closes_e = close_paren | close_sub | colons;
        const __m512i depth = _mm512_add_epi8(_mm512_set1_epi8((char)base), _mm512_sub_epi8(vec_prefix_bits(opens_e << 1), vec_prefix_bits(closes_e)));
        base += (uint32_t)__builtin_popcountll(opens_e) - (uint32_t)__builtin_popcountll(closes_e);
        _mm512_storeu_si512(vkdepth + at, depth);
        bits_bad[b] |= _mm512_cmpgt_epu8_mask(depth, _mm512_set1_epi8(13)) & expr;

        // The keys: an operator's depth and precedence; a closing token's the depth inside it; 0xff inside an operand;
        // 0 outside the expressions, where every operand ends.
        const __m512i depth16 = _mm512_and_si512(_mm512_slli_epi16(depth, 4), _mm512_set1_epi8((char)0xf0));
        const __m512i precedence = _mm512_and_si512(_mm512_permutex2var_epi8(prec_lo, k, prec_hi), _mm512_set1_epi8(0x0f));
        const uint64_t right = _mm512_test_epi8_mask(_mm512_permutex2var_epi8(prec_lo, k, prec_hi), _mm512_set1_epi8(0x10)) & binary;
        __m512i key = _mm512_maskz_set1_epi8((__mmask64)expr, (char)0xff);
        key = _mm512_mask_mov_epi8(key, (__mmask64)binary, _mm512_or_si512(depth16, precedence));
        key = _mm512_mask_mov_epi8(key, (__mmask64)(prefix | cast_open), _mm512_or_si512(depth16, _mm512_set1_epi8(14)));
        key = _mm512_mask_mov_epi8(key, (__mmask64)commas, _mm512_or_si512(depth16, _mm512_set1_epi8(1)));
        key = _mm512_mask_mov_epi8(key, (__mmask64)q, _mm512_or_si512(depth16, _mm512_set1_epi8(3)));
        key = _mm512_mask_mov_epi8(key, (__mmask64)closes_e, _mm512_add_epi8(depth16, _mm512_set1_epi8(16)));
        _mm512_storeu_si512(vkey + at, key);
        _mm512_storeu_si512(vskey + at, _mm512_mask_sub_epi8(key, (__mmask64)(prefix | cast_open | q | right), key, _mm512_set1_epi8(1)));

        bits_own_ident[b] = own_ident;
        bits_own_lit[b] = own_lit;
        bits_own_str[b] = own_str;
        bits_own_sizeof[b] = sizeof_type;
        bits_member[b] = own_member;
        bits_postinc[b] = postinc;
        bits_cond[b] = q;
        bits_close[b] = close_paren | close_sub;
        bits_callclose[b] = 0;
        bits_subclose[b] = 0;
        bits_groupclose[b] = 0;
        bits_binary[b] = binary;
        bits_prefix[b] = prefix;
        bits_cast[b] = cast_open;
        bits_comma[b] = commas;
        bits_sep[b] = 0;
        bits_callopen[b] = call_open;
        bits_subopen[b] = sub_open;
        bits_called[b] = own_ident & lparen_after;
        bits_lastarg[b] = 0;

        carry_oafter = oafter >> 63;
        carry_cast = carry_cast_out;
        carry_sizeof = carry_sizeof_out;
    }
    const uint32_t blocks = v->blocks;
    for (uint32_t i = 0; i < VB_COUNT; i += 1) { if (i != VB_EXPR && i != VB_TD && i != VB_COLD && i != VB_IDENTLEAF && i != VB_CALLEE && i != VB_REREAD) { v->bits[i][blocks] = 0; } }
    _mm512_storeu_si512(vkey + (size_t)blocks * 64u, _mm512_setzero_si512());
    _mm512_storeu_si512(vkdepth + (size_t)blocks * 64u, _mm512_set1_epi8((char)0xff));

    // The closing brackets: each one's opening bracket is the token before it at its depth; a call's `)` counts its
    // arguments, whose `,`s are no operators.
    const uint8_t* kdepth = v->kdepth;
    for (uint32_t b = 0; b < blocks; b += 1)
    {
        uint64_t closes = bits_close[b];
        while (closes != 0)
        {
            const uint32_t bit = (uint32_t)__builtin_ctzll(closes);
            const uint32_t c = b * 64u + bit;
            const __m512i depth = _mm512_set1_epi8((char)kdepth[c]);
            uint32_t end = c;
            uint32_t open = UINT32_MAX;
            while (end != 0)
            {
                const uint64_t same = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(kdepth + end - 64u), depth) & (end >= 64u ? ~UINT64_C(0) : ~_bzhi_u64(~UINT64_C(0), 64u - end));
                if (same != 0) { open = end - 1u - (uint32_t)__builtin_clzll(same); break; }
                end = end >= 64u ? end - 64u : 0u;
            }
            closes &= closes - 1u;
            if (open == UINT32_MAX) { bits_bad[b] |= UINT64_C(1) << bit; continue; }
            vopener[c] = open;
            const uint64_t open_bit = UINT64_C(1) << (open & 63u);
            if ((bits_callopen[open >> 6] & open_bit) != 0)
            {
                // The call's separators: the `,`s between its brackets at the depth inside them.
                const __m512i inside = _mm512_set1_epi8((char)(kdepth[c] + 1u));
                uint32_t separators = 0;
                for (uint32_t p = open + 1u; p < c; p += 64u)
                {
                    const uint32_t left = c - p;
                    const uint64_t window = (bits_comma[p >> 6] >> (p & 63u)) | ((p & 63u) != 0 ? bits_comma[(p >> 6) + 1u] << (64u - (p & 63u)) : 0u);
                    const uint64_t separator = window & _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(kdepth + p), inside) & (left >= 64u ? ~UINT64_C(0) : _bzhi_u64(~UINT64_C(0), left));
                    // Each separator ends an argument: its place among the call's, and the call's bracket.
                    uint64_t each = separator;
                    while (each != 0)
                    {
                        const uint32_t s = p + (uint32_t)__builtin_ctzll(each);
                        vopener[s] = open;
                        vargc[s] = (uint8_t)(separators > 255u ? 255u : separators);
                        separators += 1u;
                        each &= each - 1u;
                    }
                    bits_sep[p >> 6] |= separator << (p & 63u);
                    if ((p & 63u) != 0) { bits_sep[(p >> 6) + 1u] |= separator >> (64u - (p & 63u)); }
                }
                const uint32_t arguments = separators + (uint32_t)(c != open + 1u);
                vargc[c] = (uint8_t)(arguments > 255u ? 255u : arguments);
                if (arguments > 254u) { bits_bad[b] |= UINT64_C(1) << bit; }
                bits_callclose[b] |= UINT64_C(1) << bit;
                if (c != open + 1u) { bits_lastarg[b] |= UINT64_C(1) << bit; }
            }
            else if ((bits_subopen[open >> 6] & open_bit) != 0) { bits_subclose[b] |= UINT64_C(1) << bit; }
            else if (m->kinds[begin + open] == K_LPAREN && m->kinds[begin + c] == K_RPAREN) { bits_groupclose[b] |= UINT64_C(1) << bit; }
            else { bits_bad[b] |= UINT64_C(1) << bit; }
        }
    }
}

// --------------------------------------------------------------------------------------------------------------------
// 4. The operators' ends.

PASS_NOINLINE static void vec_bounds(Machine* m, Vec* v)
{
    uint64_t* const bits_binary = v->bits[VB_BINARY];
    uint64_t* const bits_cast = v->bits[VB_CAST];
    uint64_t* const bits_comma = v->bits[VB_COMMA];
    uint64_t* const bits_cond = v->bits[VB_COND];
    uint64_t* const bits_prefix = v->bits[VB_PREFIX];
    uint64_t* const bits_sep = v->bits[VB_SEP];
    uint32_t* const vbound = v->bound;
    uint8_t* const vrank = v->rank;
    uint32_t* const vopener = v->opener;
    uint8_t* const vhist = v->hist;
    const uint8_t* const vskey = v->skey;
    uint8_t* const vkdepth = v->kdepth;
    (void)m;
    const uint8_t* key = v->key;
    for (uint32_t b = 0; b < v->blocks; b += 1)
    {
        uint64_t ops = bits_binary[b] | bits_prefix[b] | bits_cast[b] | bits_cond[b] | (bits_comma[b] & ~bits_sep[b]);
        while (ops != 0)
        {
            const uint32_t i = b * 64u + (uint32_t)__builtin_ctzll(ops);
            const __m512i wanted = _mm512_set1_epi8((char)vskey[i]);
            uint32_t p = i + 1u;
            uint64_t hit = _mm512_cmple_epu8_mask(_mm512_loadu_si512(key + p), wanted);
            while (hit == 0)
            {
                p += 64u;
                hit = _mm512_cmple_epu8_mask(_mm512_loadu_si512(key + p), wanted);
            }
            const uint32_t end = p + (uint32_t)__builtin_ctzll(hit);
            const uint8_t rank = vhist[end];
            vbound[i] = end;
            vrank[i] = rank;
            vhist[end] = (uint8_t)(rank + 1u);
            if (rank == 254u) { v->flags |= VEC_FALLBACK; }
            ops &= ops - 1u;
        }
        // A conditional's `:` is the first token after its `?` at its depth.
        uint64_t conditionals = bits_cond[b];
        while (conditionals != 0)
        {
            const uint32_t i = b * 64u + (uint32_t)__builtin_ctzll(conditionals);
            const __m512i depth = _mm512_set1_epi8((char)vkdepth[i]);
            uint32_t p = i + 1u;
            uint64_t hit = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(vkdepth + p), depth);
            while (hit == 0 && p < v->blocks * 64u)
            {
                p += 64u;
                hit = _mm512_cmpeq_epi8_mask(_mm512_loadu_si512(vkdepth + p), depth);
            }
            vopener[i] = hit != 0 ? p + (uint32_t)__builtin_ctzll(hit) : i;
            conditionals &= conditionals - 1u;
        }
    }
}

// --------------------------------------------------------------------------------------------------------------------
// 5. The records.

// A record's first sixteen bytes: its operator, flags, distances, a call's arguments, and its token.
static inline __m128i vec_head(uint32_t op, uint32_t aux, uint32_t left, uint32_t argc, uint32_t tok)
{
    const uint64_t low = (uint64_t)op | ((uint64_t)aux << 8) | ((uint64_t)(left & 0xffffu) << 16) | ((uint64_t)argc << 48);
    return _mm_set_epi64x((long long)(uint64_t)tok, (long long)low);
}

PASS_NOINLINE static void vec_emit(Machine* m, Vec* v)
{
    uint64_t* const bits_bad = v->bits[VB_BAD];
    uint64_t* const bits_binary = v->bits[VB_BINARY];
    uint64_t* const bits_callclose = v->bits[VB_CALLCLOSE];
    uint64_t* const bits_called = v->bits[VB_CALLED];
    uint64_t* const bits_cast = v->bits[VB_CAST];
    uint64_t* const bits_comma = v->bits[VB_COMMA];
    uint64_t* const bits_cond = v->bits[VB_COND];
    uint64_t* const bits_groupclose = v->bits[VB_GROUPCLOSE];
    uint64_t* const bits_lastarg = v->bits[VB_LASTARG];
    uint64_t* const bits_member = v->bits[VB_MEMBER];
    uint64_t* const bits_own_ident = v->bits[VB_OWN_IDENT];
    uint64_t* const bits_own_lit = v->bits[VB_OWN_LIT];
    uint64_t* const bits_own_sizeof = v->bits[VB_OWN_SIZEOF];
    uint64_t* const bits_own_str = v->bits[VB_OWN_STR];
    uint64_t* const bits_postinc = v->bits[VB_POSTINC];
    uint64_t* const bits_prefix = v->bits[VB_PREFIX];
    uint64_t* const bits_sep = v->bits[VB_SEP];
    uint64_t* const bits_subclose = v->bits[VB_SUBCLOSE];
    uint16_t* const vq = v->q;
    uint16_t* const vc = v->c;
    uint32_t* const vbound = v->bound;
    uint8_t* const vrank = v->rank;
    uint32_t* const vopener = v->opener;
    uint8_t* const vargc = v->argc;
    uint8_t* const vhist = v->hist;
    LeafFact* const tokfact = m->tokfact;
    const uint64_t* const nums = m->nums;
    const FType* const string_types = m->string_types;
    const uint32_t begin = m->begin;
    const uint32_t blocks = v->blocks;
    const uint8_t* kinds = m->kinds + begin;
    const uint32_t* data = m->data + begin;
    Node* nodes = m->nodes;
    uint8_t* rop = v->rop;
    // The records before each token: its own stands after the operators that end at it.
    uint32_t base_q = 0;
    uint32_t base_c = 0;
    for (uint32_t b = 0; b < blocks; b += 1)
    {
        const size_t at = (size_t)b * 64u;
        // (A call's `)` after arguments makes two: the last argument's and the call's.)
        const uint64_t own = bits_own_ident[b] | bits_own_lit[b] | bits_own_str[b] | bits_own_sizeof[b] | bits_member[b] |
                             bits_postinc[b] | bits_cond[b] | bits_callclose[b] | bits_subclose[b] | bits_sep[b];
        const uint64_t last = bits_lastarg[b];
        const uint64_t ops = bits_binary[b] | bits_prefix[b] | bits_cast[b] | bits_cond[b] | (bits_comma[b] & ~bits_sep[b]);
        const __m512i hist = _mm512_loadu_si512(vhist + at);
        const __m512i ended = vec_prefix_bytes(hist);
        const __m512i own_before = _mm512_add_epi8(vec_prefix_bits(own << 1), vec_prefix_bits(last << 1));
        const __m512i ops_before = vec_prefix_bits(ops << 1);
        const __m512i q8 = _mm512_add_epi8(own_before, ended);
        const __m512i c8 = _mm512_add_epi8(own_before, ops_before);
        const uint32_t ended_total = (uint32_t)_mm512_reduce_add_epi64(_mm512_sad_epu8(hist, _mm512_setzero_si512()));
        if (ended_total + 100u > 255u) { v->flags |= VEC_FALLBACK; }
        _mm512_storeu_si512(vq + at, _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_castsi512_si256(q8)), _mm512_set1_epi16((short)base_q)));
        _mm512_storeu_si512(vq + at + 32u, _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(q8, 1)), _mm512_set1_epi16((short)base_q)));
        _mm512_storeu_si512(vc + at, _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_castsi512_si256(c8)), _mm512_set1_epi16((short)base_c)));
        _mm512_storeu_si512(vc + at + 32u, _mm512_add_epi16(_mm512_cvtepu8_epi16(_mm512_extracti64x4_epi64(c8, 1)), _mm512_set1_epi16((short)base_c)));
        base_q += (uint32_t)__builtin_popcountll(own) + (uint32_t)__builtin_popcountll(last) + ended_total;
        base_c += (uint32_t)__builtin_popcountll(own) + (uint32_t)__builtin_popcountll(last) + (uint32_t)__builtin_popcountll(ops);
    }
    vq[(size_t)blocks * 64u] = (uint16_t)base_q;
    vc[(size_t)blocks * 64u] = (uint16_t)base_c;
    v->records = base_q;
    if (base_q + 64u > m->node_cap || base_q > 65000u || base_c > 65000u) { v->flags |= VEC_FALLBACK; return; }

    const __m128i fact_mask = _mm_setr_epi8(-1, -1, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1);
    for (uint32_t b = 0; b < blocks; b += 1)
    {
        // The identifiers: a fact's load and the record's stores.
        uint64_t bits = bits_own_ident[b];
        const uint64_t called = bits_called[b];
        while (bits != 0)
        {
            const uint32_t bit = (uint32_t)__builtin_ctzll(bits);
            const uint32_t j = b * 64u + bit;
            Node* n = nodes + vq[j];
            rop[vq[j]] = N_IDENT;
            // The fact's type ends the record's first half; its value's kind, marks and place, and its value widened,
            // are the second: two stores, each a half, so that a load of any field is one store's.
            const __m128i fact = _mm_loadu_si128((const __m128i*)(tokfact + j));
            const __m128i head = vec_head(N_IDENT, (uint32_t)((called >> bit) & 1u) * AUX_CALLED, 0, 0, begin + j);
            const __m128i tail = _mm_blend_epi32(_mm_srli_si128(fact, 4), _mm_srai_epi32(fact, 31), 0x8);
            _mm_storeu_si128((__m128i*)n, _mm_blend_epi32(head, _mm_shuffle_epi32(fact, 0x00), 0x8));
            _mm_storeu_si128((__m128i*)((uint8_t*)n + 16), _mm_and_si128(tail, fact_mask));
            bits &= bits - 1u;
        }
        // The literals: the type and the value's kind by the token's kind, the value from its data or the pool.
        bits = bits_own_lit[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + vq[j];
            const uint32_t k = kinds[j];
            const uint32_t d = data[j];
            static const uint8_t literal_type[128] = { [K_INT_LIT] = T_I32, [K_INT_U32] = T_U32, [K_INT_I64] = T_I64, [K_INT_U64] = T_U64, [K_CHAR_LIT] = T_I32,
                                                       [K_FLOAT_LIT] = T_F64, [K_FLOAT32] = T_F32 };
            static const uint8_t literal_vk[128] = { [K_INT_LIT] = VK_IMM, [K_INT_U32] = VK_IMM, [K_INT_I64] = VK_IMM, [K_INT_U64] = VK_IMM, [K_CHAR_LIT] = VK_IMM,
                                                     [K_FLOAT_LIT] = VK_FIMM, [K_FLOAT32] = VK_FIMM };
            // 0 the data's 32 bits sign-extended, 1 zero-extended, 2 the pool's 64.
            static const uint8_t literal_value[128] = { [K_INT_LIT] = 0, [K_INT_U32] = 1, [K_INT_I64] = 2, [K_INT_U64] = 2, [K_CHAR_LIT] = 0, [K_FLOAT_LIT] = 2, [K_FLOAT32] = 1 };
            const uint32_t how = literal_value[k];
            const uint64_t pooled = nums[how == 2u ? d : 0u];
            const uint64_t inline_value = how == 0 ? (uint64_t)(int64_t)(int32_t)d : (uint64_t)d;
            const uint64_t value = how == 2u ? pooled : inline_value;
            const uint32_t character = (uint32_t)(k == K_CHAR_LIT);
            const uint64_t word = (uint64_t)literal_type[k] | ((uint64_t)literal_vk[k] << 32) | ((uint64_t)(character * MARK_NONLITERAL) << 40) | ((uint64_t)(character * K_CHAR_LIT) << 48);
            rop[vq[j]] = vec_literal_node[k];
            _mm_storeu_si128((__m128i*)n, _mm_set_epi64x((long long)((uint64_t)(begin + j) | (word << 32)), (long long)(uint64_t)vec_literal_node[k]));
            _mm_storeu_si128((__m128i*)((uint8_t*)n + 16), _mm_set_epi64x((long long)value, (long long)(word >> 32)));
            bits &= bits - 1u;
        }
        bits = bits_member[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + vq[j];
            rop[vq[j]] = (uint8_t)(N_DOT + (uint32_t)(kinds[j - 1u] == K_ARROW));
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(N_DOT + (uint32_t)(kinds[j - 1u] == K_ARROW), 0, 0, 0, begin + j - 1u)));
            bits &= bits - 1u;
        }
        bits = bits_postinc[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + vq[j];
            rop[vq[j]] = (uint8_t)(N_POSTINC + (uint32_t)(kinds[j] == K_DEC));
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(N_POSTINC + (uint32_t)(kinds[j] == K_DEC), 0, 0, 0, begin + j)));
            bits &= bits - 1u;
        }
        bits = bits_cond[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + vq[j];
            rop[vq[j]] = N_COND;
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(N_COND, 0, 0, 0, begin + j)));
            // The conditional itself, at its end: its then arm's root is the record before its `:`, its condition's the
            // one at its `?`.
            const uint32_t end = vbound[j];
            const uint32_t colon = vopener[j];
            const uint32_t place = vq[end] - 1u - vrank[j];
            Node* t = nodes + place;
            rop[place] = N_TERNARY;
            _mm_storeu_si128((__m128i*)t, _mm_or_si128(vec_head(N_TERNARY, 0, 1u + vc[end] - vc[colon + 1u], 0, begin + j),
                                                        _mm_cvtsi64_si128((long long)((uint64_t)((place - vq[j]) & 0xffffu) << 32))));
            _mm_storeu_si128((__m128i*)((uint8_t*)t + 16), _mm_setzero_si128());
            bits &= bits - 1u;
        }
        bits = bits_subclose[b] | bits_callclose[b];
        const uint64_t calls = bits_callclose[b];
        while (bits != 0)
        {
            const uint32_t bit = (uint32_t)__builtin_ctzll(bits);
            const uint32_t j = b * 64u + bit;
            const uint32_t open = vopener[j];
            const uint32_t call = (uint32_t)((calls >> bit) & 1u);
            const uint32_t last = (uint32_t)((bits_lastarg[b] >> bit) & 1u);
            const uint32_t place = vq[j];
            const uint32_t distance = 1u + vc[j] - vc[open + 1u];
            // (A call's last argument, before the call: written whether there is one or not, the call's record over it.)
            Node* n = nodes + place;
            rop[place] = N_ARG;
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(N_ARG, 0, distance, (uint32_t)vargc[j] - 1u, begin + j)));
            n += last;
            rop[place + last] = (uint8_t)(N_SUBSCRIPT + call);
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(N_SUBSCRIPT + call, 0, distance + last, call * vargc[j], begin + open)));
            bits &= bits - 1u;
        }
        // The arguments that a `,` ends.
        bits = bits_sep[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            const uint32_t open = vopener[j];
            Node* n = nodes + vq[j];
            rop[vq[j]] = N_ARG;
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(N_ARG, 0, 1u + vc[j] - vc[open + 1u], vargc[j], begin + j)));
            bits &= bits - 1u;
        }
        // The binary operators (a `,` that separates no arguments among them), the prefix ones and the casts.
        bits = bits_binary[b] | (bits_comma[b] & ~bits_sep[b]);
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            const uint32_t end = vbound[j];
            const uint32_t place = vq[end] - 1u - vrank[j];
            Node* n = nodes + place;
            rop[place] = binary_node(kinds[j]);
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(binary_node(kinds[j]), 0, 1u + vc[end] - vc[j + 1u], 0, begin + j)));
            bits &= bits - 1u;
        }
        bits = bits_prefix[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            const uint32_t end = vbound[j];
            const uint32_t place = vq[end] - 1u - vrank[j];
            Node* n = nodes + place;
            rop[place] = vec_prefix_node[kinds[j]];
            _mm256_storeu_si256((__m256i*)n, _mm256_zextsi128_si256(vec_head(vec_prefix_node[kinds[j]], 0, 0, 0, begin + j)));
            bits &= bits - 1u;
        }
    }
    // What a few records take that the loops above don't: a string's given type, sizeof's type and a cast's read, a
    // group's root marked, `&`'s operand, sizeof's operand's records.
    for (uint32_t b = 0; b < blocks; b += 1)
    {
        uint64_t bits = bits_own_str[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + vq[j];
            const bool literal = kinds[j] == K_STR_LIT;
            rop[vq[j]] = N_STR;
            *n = (Node){ .op = N_STR, .tok = begin + j, .type = string_types[j], .vk = VK_LVALUE | VK_OBJECT, .top = (uint8_t)(literal ? K_STR_LIT : 0u),
                         .lasting = (uint8_t)(literal ? LAST_STRING : 0u) };
            if (string_types[j] == 0) { bits_bad[b] |= UINT64_C(1) << (j & 63u); }
            bits &= bits - 1u;
        }
        bits = bits_own_sizeof[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + vq[j];
            uint32_t close = 0;
            const FType st = typename_read(m, begin + j + 2u, &close);
            const bool bad = st == FT_NONE || ft_incomplete(m->ctypes, st);
            const uint64_t value = bad ? 0u : kinds[j] == K_KW_ALIGNOF ? ft_align(m->ctypes, st) : ft_size(m->ctypes, st);
            rop[vq[j]] = N_SIZEOF_T;
            *n = (Node){ .op = (uint8_t)(kinds[j] == K_KW_ALIGNOF ? N_ALIGNOF_T : N_SIZEOF_T), .tok = begin + j, .type = T_U64, .vk = VK_IMM,
                         .marks = MARK_NONLITERAL, .imm = (int64_t)value };
            if (bad) { bits_bad[b] |= UINT64_C(1) << (j & 63u); }
            bits &= bits - 1u;
        }
        bits = bits_cast[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            const uint32_t end = vbound[j];
            Node* n = nodes + (vq[end] - 1u - vrank[j]);
            uint32_t close = 0;
            const FType to = typename_read(m, begin + j + 1u, &close);
            rop[vq[end] - 1u - vrank[j]] = N_CAST;
            *n = (Node){ .op = N_CAST, .tok = begin + j, .type = to };
            if (to == FT_NONE) { bits_bad[b] |= UINT64_C(1) << (j & 63u); }
            bits &= bits - 1u;
        }
    }
    for (uint32_t b = 0; b < blocks; b += 1)
    {
        uint64_t bits = bits_groupclose[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            // (The value in parentheses keeps no operator of its own: a leaf's is cleared here, an operator's by the sweep.)
            if (vq[j] != 0) { nodes[vq[j] - 1u].aux |= AUX_PAREN; nodes[vq[j] - 1u].top = 0; }
            bits &= bits - 1u;
        }
        bits = bits_prefix[b];
        while (bits != 0)
        {
            const uint32_t j = b * 64u + (uint32_t)__builtin_ctzll(bits);
            const uint32_t k = kinds[j];
            if (k == K_AMP || k == K_KW_SIZEOF)
            {
                const uint32_t end = vbound[j];
                const uint32_t index = vq[end] - 1u - vrank[j];
                if (k == K_AMP) { if (index != 0) { nodes[index - 1u].aux |= AUX_UNDER_ADDR; } }
                else
                {
                    const uint32_t inside = (uint32_t)vc[end] - vc[j + 1u];
                    for (uint32_t r = 0; r < inside && r < index; r += 1) { nodes[index - 1u - r].aux |= AUX_UNEVALUATED; rop[index - 1u - r] |= 0x80u; }
                }
            }
            bits &= bits - 1u;
        }
    }
    m->node_count = v->records;
}

// An expression the passes don't take (a token or a fact outside the tables) is read by the reference parser alone,
// its records after the body's.
PASS_NOINLINE static void vec_fixups(Machine* m, Vec* v)
{
    v->dead_count = 0;
    for (uint32_t e = 0; e < m->expr_count; e += 1)
    {
        Expr* x = m->exprs + e;
        const uint32_t s = x->start - m->begin;
        const uint32_t t = x->end - m->begin;
        uint64_t bad = 0;
        uint32_t cold = UINT32_MAX;
        for (uint32_t word = s >> 6; word <= ((t - 1u) >> 6); word += 1)
        {
            const uint32_t lo = word == (s >> 6) ? (s & 63u) : 0u;
            const uint32_t hi = word == ((t - 1u) >> 6) ? ((t - 1u) & 63u) + 1u : 64u;
            const uint64_t range = (hi == 64u ? ~UINT64_C(0) : _bzhi_u64(~UINT64_C(0), hi)) & ~_bzhi_u64(~UINT64_C(0), lo);
            const uint64_t colds = v->bits[VB_COLD][word] & range;
            bad |= (v->bits[VB_BAD][word] | v->bits[VB_REREAD][word]) & range;
            if (colds != 0 && cold == UINT32_MAX) { cold = word * 64u + (uint32_t)__builtin_ctzll(colds); }
        }
        x->first = v->q[s];
        x->count = (uint32_t)v->q[t] - v->q[s];
        if (cold != UINT32_MAX || bad != 0)
        {
            v->dead[v->dead_count * 2u] = x->first;
            v->dead[v->dead_count * 2u + 1u] = x->count;
            v->dead_count += 1u;
        }
        if (cold != UINT32_MAX)
        {
            // A name whose use is the generator's own refuses the expression where it stands, unread.
            const uint32_t kind = m->tokfact[cold].kind & LEAF_KIND_MASK;
            x->refuse = kind == FK_BUILTIN ? R_BUILTIN : kind == FK_ENUM_CONST ? R_CONSTANT : kind == FK_TYPEDEF ? R_TYPENAME : kind == FK_NONE ? R_SHAPE : R_FLAGGED;
        }
        else if (bad != 0)
        {
            uint8_t refuse = 0;
            const uint32_t first = m->node_count;
            const uint32_t end = twin_expr(m, x->start, x->stop_at_comma, &refuse);
            x->first = first;
            x->count = m->node_count - first;
            x->refuse = refuse != 0 ? refuse : (uint8_t)(end != x->end ? R_SHAPE : 0u);
            v->slow_exprs += 1u;
            v->slow_tokens += x->end - x->start;
        }
        if (x->refuse != 0 && m->units[x->unit].refuse == 0) { m->units[x->unit].refuse = x->refuse; }
    }
}

// A body by the vector passes: its expressions' records in the machine's arrays, as the reference path leaves them.
static void vec_body(Machine* m, Vec* v)
{
    const uint64_t t0 = v->split ? __rdtsc() : 0u;
    vec_index(m, v);
    const uint64_t t1 = v->split ? __rdtsc() : 0u;
    v->ticks[0] += t1 - t0;
    m->typedef_bits = v->bits[VB_TD];
    if ((v->flags & VEC_FALLBACK) == 0)
    {
        vec_facts(m, v);
        const uint64_t tf = v->split ? __rdtsc() : 0u;
        vec_walk(m, v);
        const uint64_t t2 = v->split ? __rdtsc() : 0u;
        vec_roles(m, v);
        const uint64_t t3 = v->split ? __rdtsc() : 0u;
        vec_bounds(m, v);
        const uint64_t t4 = v->split ? __rdtsc() : 0u;
        vec_emit(m, v);
        const uint64_t t5 = v->split ? __rdtsc() : 0u;
        v->ticks[1] += tf - t1;
        v->ticks[2] += t2 - tf;
        v->ticks[3] += t3 - t2;
        v->ticks[4] += t4 - t3;
        v->ticks[5] += t5 - t4;
    }
    if ((v->flags & VEC_FALLBACK) != 0)
    {
        // The reference path reads the body whole. (A walk already made left the names' facts as the body's end leaves
        // them, which is how its start found them but for the corrections, which are applied again as they were.)
        v->fallbacks += 1u;
        twin_facts(m);
        twin_walk(m);
        return;
    }
    const uint64_t t6 = v->split ? __rdtsc() : 0u;
    vec_fixups(m, v);
    v->ticks[6] += (v->split ? __rdtsc() : 0u) - t6;
}

#endif
