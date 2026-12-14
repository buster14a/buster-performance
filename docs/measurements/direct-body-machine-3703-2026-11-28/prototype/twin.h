// The reference path: a body's facts, statements and expressions' records made a token at a time, as the generator
// reads them (an operator stack and a value stack, its reductions in its order). It is what the vector passes are
// checked against, and the scalar reading they are measured against.
#ifndef BODY_TWIN_H
#define BODY_TWIN_H

#include "body.h"

// The keywords that start a type name (BUSTER_FTOK_TYPE_NAME_KEYWORDS), a bit each of kinds 64..127.
#define KBIT(k) (UINT64_C(1) << ((k) - 64u))
#define TYPE_NAME_KEYWORDS (KBIT(K_KW_VOID) | KBIT(K_KW_CHAR) | KBIT(K_KW_SHORT) | KBIT(K_KW_INT) | KBIT(K_KW_LONG) | KBIT(K_KW_FLOAT) | KBIT(K_KW_DOUBLE) | \
    KBIT(K_KW_SIGNED) | KBIT(K_KW_UNSIGNED) | KBIT(K_KW_BOOL) | KBIT(K_KW_STRUCT) | KBIT(K_KW_UNION) | KBIT(K_KW_ENUM) | KBIT(K_KW_CONST) | KBIT(K_KW_VOLATILE) | \
    KBIT(K_KW_RESTRICT) | KBIT(K_KW_STATIC) | KBIT(K_KW_EXTERN) | KBIT(K_KW_TYPEDEF) | KBIT(K_KW_REGISTER) | KBIT(K_KW_AUTO) | KBIT(K_KW_INLINE) | KBIT(K_KW_NORETURN) | \
    KBIT(K_KW_ALIGNAS) | KBIT(K_KW_ATTRIBUTE) | KBIT(K_KW_BUILTIN_VA_LIST) | KBIT(K_KW_ATOMIC) | KBIT(K_KW_COMPLEX) | KBIT(K_KW_INT128) | KBIT(K_KW_FLOAT128) | \
    KBIT(K_KW_FLOAT16) | KBIT(K_KW_THREAD_LOCAL) | KBIT(K_KW_TYPEOF))

static inline bool is_typedef_at(const Machine* m, uint32_t pos)
{
    const uint32_t at = pos - m->begin;
    return (m->typedef_bits[at >> 6] >> (at & 63u)) & 1u;
}

static inline bool is_type_start(const Machine* m, uint32_t pos)
{
    const uint32_t k = m->kinds[pos];
    bool starts = false;
    if (k == K_IDENT) { starts = pos >= m->begin && pos < m->end && is_typedef_at(m, pos); }
    else { starts = k >= 64u && ((TYPE_NAME_KEYWORDS >> ((k - 64u) & 63u)) & 1u) != 0; }
    return starts;
}

static inline bool is_declaration_start(const Machine* m, uint32_t pos)
{
    uint32_t p = pos;
    while (m->kinds[p] == K_KW_EXTENSION) { p += 1u; }
    return is_type_start(m, p);
}

// The facts of a body's identifiers, each where it stands: the reference loop, an event or a token at a time.
static void twin_facts(Machine* m)
{
    const uint32_t words = (m->end - m->begin + 63u) / 64u + 1u;
    memset(m->typedef_bits, 0, (size_t)words * 8u);
    uint32_t e = 0;
    for (uint32_t pos = m->begin; pos < m->end; pos += 1)
    {
        while (e < m->event_count && m->events[e].pos <= pos) { machine_apply(m, m->events + e); e += 1u; }
        if (m->kinds[pos] == K_IDENT)
        {
            const uint32_t at = pos - m->begin;
            const LeafFact f = m->facts[m->data[pos]];
            m->tokfact[at] = f;
            const uint8_t before = m->kinds[pos - 1u];
            // (A member's name after `.` or `->` is no symbol's use, whatever it names.)
            if ((f.kind & LEAF_KIND_MASK) == FK_TYPEDEF && before != K_DOT && before != K_ARROW) { m->typedef_bits[at >> 6] |= UINT64_C(1) << (at & 63u); }
        }
    }
    while (e < m->event_count) { machine_apply(m, m->events + e); e += 1u; }
}

// A type name from POS: a specifier's words and qualifiers, then `*`s with theirs, up to a `)`. The type and the `)`'s
// place; FT_NONE for a shape this reader doesn't take (an array's or a function's declarator, a tag not yet seen, a type
// the direct path doesn't compile).
static FType typename_read(const Machine* m, uint32_t pos, uint32_t* out_close)
{
    uint32_t saw_void = 0, saw_char = 0, saw_short = 0, saw_int = 0, saw_long = 0, saw_float = 0, saw_double = 0, saw_signed = 0, saw_unsigned = 0, saw_bool = 0;
    uint32_t is_const = 0, is_volatile = 0;
    bool has_explicit = false;
    bool bad = false;
    FType explicit_type = T_I32;
    uint32_t p = pos;
    for (;;)
    {
        const uint32_t k = m->kinds[p];
        if (k == K_KW_CONST) { is_const = 1u; p += 1u; }
        else if (k == K_KW_VOLATILE) { is_volatile = 1u; p += 1u; }
        else if (k == K_KW_VOID) { saw_void += 1u; p += 1u; }
        else if (k == K_KW_CHAR) { saw_char += 1u; p += 1u; }
        else if (k == K_KW_SHORT) { saw_short += 1u; p += 1u; }
        else if (k == K_KW_INT) { saw_int += 1u; p += 1u; }
        else if (k == K_KW_LONG) { saw_long += 1u; p += 1u; }
        else if (k == K_KW_FLOAT) { saw_float += 1u; p += 1u; }
        else if (k == K_KW_DOUBLE) { saw_double += 1u; p += 1u; }
        else if (k == K_KW_SIGNED) { saw_signed += 1u; p += 1u; }
        else if (k == K_KW_UNSIGNED) { saw_unsigned += 1u; p += 1u; }
        else if (k == K_KW_BOOL) { saw_bool += 1u; p += 1u; }
        else if (k == K_KW_STRUCT || k == K_KW_UNION || k == K_KW_ENUM)
        {
            if (has_explicit) { break; }
            const uint32_t cidx = m->kinds[p + 1u] == K_IDENT && m->kinds[p + 2u] != K_LBRACE ? m->tags[m->data[p + 1u]] : 0u;
            const uint32_t want = k == K_KW_STRUCT ? C_STRUCT : k == K_KW_UNION ? C_UNION : C_ENUM;
            if (cidx == 0 || m->ctypes[cidx].kind != want) { bad = true; break; }
            has_explicit = true;
            explicit_type = FT_COMPLEX | ((uint32_t)m->ctypes[cidx].kind << FT_KIND_SH) | cidx;
            p += 2u;
        }
        else if (k == K_IDENT && !has_explicit && (saw_void + saw_char + saw_short + saw_int + saw_long + saw_float + saw_double + saw_signed + saw_unsigned + saw_bool) == 0 &&
                 is_typedef_at(m, p))
        {
            const LeafFact f = m->tokfact[p - m->begin];
            has_explicit = true;
            explicit_type = f.type;
            if ((f.kind & LEAF_COLD) != 0) { bad = true; break; }
            p += 1u;
        }
        else
        {
            break;
        }
    }
    FType res = T_I32;
    const uint32_t words = saw_void + saw_char + saw_short + saw_int + saw_long + saw_float + saw_double + saw_signed + saw_unsigned + saw_bool;
    if (has_explicit) { res = explicit_type; bad = bad || words != 0; }
    else if (saw_void) { res = T_VOID; }
    else if (saw_bool) { res = T_BOOL; }
    else if (saw_float) { res = T_F32; }
    else if (saw_double) { res = T_F64; bad = bad || saw_long != 0; }
    else if (saw_char)
    {
        res = saw_unsigned ? T_U8 : saw_signed ? T_I8 : (m->unsigned_char ? T_U8 : T_I8);
        if (!saw_signed && !saw_unsigned) { res |= FT_CHAR; }
    }
    else if (saw_short) { res = saw_unsigned ? T_U16 : T_I16; }
    else if (saw_long >= 2u) { res = saw_unsigned ? T_U64 : T_I64; }
    else if (saw_long == 1u) { res = (saw_unsigned ? T_U64 : T_I64) | FT_LONG; }
    else if (saw_unsigned) { res = T_U32; }
    else { res = T_I32; bad = bad || (saw_int + saw_signed) == 0; }
    if (is_const) { res |= FT_CONST; }
    if (is_volatile) { res |= FT_VOL; }
    while (!bad && m->kinds[p] == K_STAR)
    {
        p += 1u;
        res = ft_make_ptr(res);
        bad = res == FT_NONE;
        while (m->kinds[p] == K_KW_CONST || m->kinds[p] == K_KW_VOLATILE || m->kinds[p] == K_KW_RESTRICT)
        {
            if (m->kinds[p] == K_KW_CONST) { res |= FT_CONST; }
            else if (m->kinds[p] == K_KW_VOLATILE) { res |= FT_VOL; }
            p += 1u;
        }
    }
    bad = bad || m->kinds[p] != K_RPAREN || ft_is_unsupported(res);
    *out_close = p;
    return bad ? FT_NONE : res;
}

// --------------------------------------------------------------------------------------------------------------------
// An expression's records, a token at a time.

typedef struct TwinOp TwinOp;
struct TwinOp
{
    uint8_t op;           // a node's operator, or a barrier: TO_*
    uint8_t prec;
    uint16_t commas;
    uint32_t tok;
    uint32_t mark;        // a call's: the value stack's height at its `(`; a conditional's: its then arm's root once the `:` is read
    FType type;           // a cast's
    uint32_t start;       // a conditional's: its condition's record
};
enum { TO_LPAREN = 200, TO_SUBSCRIPT, TO_CALL, TO_TERNARY_Q, TO_TERNARY_C };

typedef struct TwinVal TwinVal;
struct TwinVal
{
    uint32_t root;        // the value's record
    uint32_t start;       // its subtree's first record
};

typedef struct Twin Twin;
struct Twin
{
    Machine* m;
    TwinVal vs[160];
    uint32_t vsp;
    TwinOp os[160];
    uint32_t osp;
    uint8_t refuse;
    uint32_t unevaluated; // sizeof's operands open
};

static inline uint8_t binary_prec(uint32_t k)
{
    static const uint8_t prec[64] = {
        [K_STAR] = 13, [K_SLASH] = 13, [K_PERCENT] = 13, [K_PLUS] = 12, [K_MINUS] = 12, [K_LSHIFT] = 11, [K_RSHIFT] = 11,
        [K_LT] = 10, [K_LE] = 10, [K_GT] = 10, [K_GE] = 10, [K_EQ] = 9, [K_NE] = 9, [K_AMP] = 8, [K_CARET] = 7, [K_PIPE] = 6,
        [K_LAND] = 5, [K_LOR] = 4, [K_QUESTION] = 3,
        [K_ASSIGN] = 2, [K_ADD_ASSIGN] = 2, [K_SUB_ASSIGN] = 2, [K_MUL_ASSIGN] = 2, [K_DIV_ASSIGN] = 2, [K_MOD_ASSIGN] = 2, [K_AND_ASSIGN] = 2,
        [K_OR_ASSIGN] = 2, [K_XOR_ASSIGN] = 2, [K_SHL_ASSIGN] = 2, [K_SHR_ASSIGN] = 2, [K_COMMA] = 1,
    };
    return k < 64u ? prec[k] : 0u;
}

static inline uint8_t binary_node(uint32_t k)
{
    static const uint8_t node[64] = {
        [K_STAR] = N_MUL, [K_SLASH] = N_DIV, [K_PERCENT] = N_MOD, [K_PLUS] = N_ADD, [K_MINUS] = N_SUB, [K_LSHIFT] = N_SHL, [K_RSHIFT] = N_SHR,
        [K_LT] = N_LT, [K_LE] = N_LE, [K_GT] = N_GT, [K_GE] = N_GE, [K_EQ] = N_EQ, [K_NE] = N_NE, [K_AMP] = N_AND, [K_CARET] = N_XOR, [K_PIPE] = N_OR,
        [K_LAND] = N_LAND, [K_LOR] = N_LOR,
        [K_ASSIGN] = N_ASSIGN, [K_ADD_ASSIGN] = N_ADD_ASSIGN, [K_SUB_ASSIGN] = N_SUB_ASSIGN, [K_MUL_ASSIGN] = N_MUL_ASSIGN, [K_DIV_ASSIGN] = N_DIV_ASSIGN,
        [K_MOD_ASSIGN] = N_MOD_ASSIGN, [K_AND_ASSIGN] = N_AND_ASSIGN, [K_OR_ASSIGN] = N_OR_ASSIGN, [K_XOR_ASSIGN] = N_XOR_ASSIGN, [K_SHL_ASSIGN] = N_SHL_ASSIGN,
        [K_SHR_ASSIGN] = N_SHR_ASSIGN, [K_COMMA] = N_COMMA,
    };
    return k < 64u ? node[k] : 0u;
}

// A leaf's record from the token at POS: an identifier's from its fact, a literal's from its token. The record's
// value is complete: the sweep reads it as an operand. Returns false for a leaf the machine doesn't take.
static inline bool leaf_make(const Machine* m, Node* n, uint32_t pos, uint8_t* refuse)
{
    const uint32_t k = m->kinds[pos];
    const uint32_t d = m->data[pos];
    bool ok = true;
    *n = (Node){ .tok = pos };
    if (k == K_IDENT)
    {
        const LeafFact f = m->tokfact[pos - m->begin];
        const uint32_t kind = f.kind & LEAF_KIND_MASK;
        n->op = N_IDENT;
        n->type = f.type;
        n->vk = f.vk;
        n->marks = f.marks;
        n->lasting = f.lasting;
        n->place = f.place;
        n->imm = (int64_t)f.value;
        if (kind == FK_TYPEDEF || kind == FK_NONE) { *refuse = R_SHAPE; ok = false; }
        else if ((f.kind & LEAF_CALLEE) != 0)
        {
            if (m->kinds[pos + 1u] != K_LPAREN) { *refuse = R_FLAGGED; ok = false; }
        }
        else if ((f.kind & LEAF_COLD) != 0)
        {
            *refuse = kind == FK_BUILTIN ? R_BUILTIN : kind == FK_ENUM_CONST ? R_CONSTANT : R_FLAGGED;
            ok = false;
        }
    }
    else if (k == K_INT_LIT) { n->op = N_INT; n->type = T_I32; n->vk = VK_IMM; n->imm = (int64_t)(int32_t)d; }
    else if (k == K_INT_U32) { n->op = N_UINT; n->type = T_U32; n->vk = VK_IMM; n->imm = (int64_t)(uint64_t)d; }
    else if (k == K_INT_I64) { n->op = N_I64; n->type = T_I64; n->vk = VK_IMM; n->imm = (int64_t)m->nums[d]; }
    else if (k == K_INT_U64) { n->op = N_U64; n->type = T_U64; n->vk = VK_IMM; n->imm = (int64_t)m->nums[d]; }
    else if (k == K_CHAR_LIT) { n->op = N_CHAR; n->type = T_I32; n->vk = VK_IMM; n->imm = (int64_t)(int32_t)d; n->marks = MARK_NONLITERAL; n->top = K_CHAR_LIT; }
    else if (k == K_FLOAT_LIT) { n->op = N_F64; n->type = T_F64; n->vk = VK_FIMM; n->imm = (int64_t)m->nums[d]; }
    else if (k == K_FLOAT32) { n->op = N_F32; n->type = T_F32; n->vk = VK_FIMM; n->imm = (int64_t)(uint64_t)d; }
    else { ok = false; *refuse = R_SHAPE; }
    return ok;
}

static inline uint32_t twin_push_node(Twin* t, Node n)
{
    Machine* m = t->m;
    uint32_t index = m->node_count;
    if (index < m->node_cap) { m->nodes[index] = n; m->node_count = index + 1u; }
    else { t->refuse = R_LIMIT; index = m->node_cap - 1u; }
    return index;
}

// The operator on the stack's top, reduced: its record, over the values it takes.
static void twin_reduce(Twin* t)
{
    Machine* m = t->m;
    const TwinOp o = t->os[--t->osp];
    if (o.op == TO_TERNARY_C)
    {
        // The else arm on top; the then arm's root and the condition's first record are the operator's.
        if (t->vsp < 1u) { t->refuse = R_SHAPE; return; }
        const TwinVal else_v = t->vs[--t->vsp];
        const uint32_t index = m->node_count;
        twin_push_node(t, (Node){ .op = N_TERNARY, .tok = o.tok, .left = (uint16_t)(index - o.mark), .left2 = (uint16_t)(index - o.start),
                                  .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
        (void)else_v;
        t->vs[t->vsp++] = (TwinVal){ .root = index, .start = index };
    }
    else if (o.op >= N_PLUS1 && o.op <= N_ALIGNOF_E)
    {
        if (t->vsp < 1u) { t->refuse = R_SHAPE; return; }
        const TwinVal v = t->vs[t->vsp - 1u];
        const uint32_t index = m->node_count;
        if (o.op == N_SIZEOF_E || o.op == N_ALIGNOF_E) { t->unevaluated -= 1u; }
        if (o.op == N_ADDR) { m->nodes[v.root].aux |= AUX_UNDER_ADDR; }
        twin_push_node(t, (Node){ .op = o.op, .tok = o.tok, .type = o.type,
                                  .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
        t->vs[t->vsp - 1u] = (TwinVal){ .root = index, .start = v.start };
    }
    else
    {
        if (t->vsp < 2u) { t->refuse = R_SHAPE; return; }
        const TwinVal r = t->vs[--t->vsp];
        const TwinVal l = t->vs[t->vsp - 1u];
        const uint32_t index = m->node_count;
        (void)r;
        twin_push_node(t, (Node){ .op = o.op, .tok = o.tok, .left = (uint16_t)(index - l.root),
                                  .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
        t->vs[t->vsp - 1u] = (TwinVal){ .root = index, .start = l.start };
    }
}

static inline bool twin_reducible(const TwinOp* o) { return o->op < TO_LPAREN || o->op == TO_TERNARY_C; }

// An expression's end by the brackets alone: the first `;`, or closing bracket of none opened in it, or a `,` outside
// every bracket and conditional where the expression stops at one.
static uint32_t expr_end_by_brackets(const Machine* m, uint32_t pos, bool stop_at_comma)
{
    uint32_t depth = 0;
    uint32_t conditionals = 0;
    for (;;)
    {
        const uint32_t k = m->kinds[pos];
        if (k == K_EOF || (k == K_SEMI && depth == 0)) { break; }
        if (k == K_LPAREN || k == K_LBRACKET || k == K_LBRACE) { depth += 1u; }
        else if (k == K_RPAREN || k == K_RBRACKET || k == K_RBRACE) { if (depth == 0) { break; } depth -= 1u; }
        else if (k == K_QUESTION && depth == 0) { conditionals += 1u; }
        else if (k == K_COLON && depth == 0) { if (conditionals == 0) { break; } conditionals -= 1u; }
        else if (k == K_COMMA && depth == 0 && conditionals == 0 && stop_at_comma) { break; }
        pos += 1u;
    }
    return pos;
}

// The expression at POS: its records appended to the machine's, and the token it ends before. A construct the reader
// doesn't take sets `refuse`, and the end is then found by the brackets alone.
static uint32_t twin_expr(Machine* m, uint32_t pos, bool stop_at_comma, uint8_t* out_refuse)
{
    Twin tw;
    Twin* t = &tw;
    t->m = m;
    t->vsp = 0;
    t->osp = 0;
    t->refuse = 0;
    t->unevaluated = 0;
    const uint32_t first = m->node_count;
    const uint32_t begin = pos;
    bool expect = true;
    while (t->refuse == 0)
    {
        if (t->vsp >= 150u || t->osp >= 150u) { t->refuse = R_LIMIT; break; }
        const uint32_t k = m->kinds[pos];
        if (expect)
        {
            if (k == K_IDENT || k == K_INT_LIT || k == K_INT_U32 || k == K_INT_I64 || k == K_INT_U64 || k == K_CHAR_LIT || k == K_FLOAT_LIT || k == K_FLOAT32)
            {
                Node n;
                if (!leaf_make(m, &n, pos, &t->refuse)) { break; }
                if (k == K_IDENT && m->kinds[pos + 1u] == K_LPAREN) { n.aux |= AUX_CALLED; }
                if (t->unevaluated != 0) { n.aux |= AUX_UNEVALUATED; }
                const uint32_t index = twin_push_node(t, n);
                t->vs[t->vsp++] = (TwinVal){ .root = index, .start = index };
                pos += 1u;
                expect = false;
                continue;
            }
            if (k == K_KW_EXTENSION)
            {
                if (m->kinds[pos + 1u] == K_LPAREN && m->kinds[pos + 2u] == K_LBRACE) { t->refuse = R_SHAPE; break; }
                pos += 1u;
                continue;
            }
            if (k == K_LPAREN)
            {
                if (is_type_start(m, pos + 1u))
                {
                    uint32_t close = 0;
                    const FType ct = typename_read(m, pos + 1u, &close);
                    if (ct == FT_NONE) { t->refuse = R_TYPENAME; break; }
                    if (m->kinds[close + 1u] == K_LBRACE) { t->refuse = R_SHAPE; break; }
                    t->os[t->osp++] = (TwinOp){ .op = N_CAST, .prec = 14u, .tok = pos, .type = ct };
                    pos = close + 1u;
                    continue;
                }
                t->os[t->osp++] = (TwinOp){ .op = TO_LPAREN, .tok = pos };
                pos += 1u;
                continue;
            }
            if (k == K_PLUS || k == K_MINUS || k == K_TILDE || k == K_BANG || k == K_STAR || k == K_AMP || k == K_INC || k == K_DEC)
            {
                const uint8_t op = k == K_PLUS ? N_PLUS1 : k == K_MINUS ? N_MINUS1 : k == K_TILDE ? N_TILDE : k == K_BANG ? N_BANG : k == K_STAR ? N_DEREF :
                                   k == K_AMP ? N_ADDR : k == K_INC ? N_PREINC : N_PREDEC;
                t->os[t->osp++] = (TwinOp){ .op = op, .prec = 14u, .tok = pos };
                pos += 1u;
                continue;
            }
            if (k == K_KW_SIZEOF || k == K_KW_ALIGNOF)
            {
                if (m->kinds[pos + 1u] == K_LPAREN && is_type_start(m, pos + 2u))
                {
                    uint32_t close = 0;
                    const FType st = typename_read(m, pos + 2u, &close);
                    if (st == FT_NONE || ft_incomplete(m->ctypes, st)) { t->refuse = R_TYPENAME; break; }
                    const uint64_t value = k == K_KW_ALIGNOF ? ft_align(m->ctypes, st) : ft_size(m->ctypes, st);
                    const uint32_t index = twin_push_node(t, (Node){ .op = k == K_KW_ALIGNOF ? N_ALIGNOF_T : N_SIZEOF_T, .tok = pos, .type = T_U64, .vk = VK_IMM,
                                                                     .marks = MARK_NONLITERAL, .imm = (int64_t)value });
                    t->vs[t->vsp++] = (TwinVal){ .root = index, .start = index };
                    pos = close + 1u;
                    expect = false;
                    continue;
                }
                // (_Alignof of an expression is GNU's, which the generator refuses.)
                if (k == K_KW_ALIGNOF) { t->refuse = R_SHAPE; break; }
                t->os[t->osp++] = (TwinOp){ .op = N_SIZEOF_E, .prec = 14u, .tok = pos };
                t->unevaluated += 1u;
                pos += 1u;
                continue;
            }
            if (k == K_STR_LIT || k == K_KW_FUNC)
            {
                const uint32_t at = pos - m->begin;
                if (m->string_types == NULL || m->string_types[at] == 0) { t->refuse = R_SHAPE; break; }
                const uint32_t index = twin_push_node(t, (Node){ .op = N_STR, .tok = pos, .type = m->string_types[at], .vk = VK_LVALUE | VK_OBJECT,
                                                                 .top = (uint8_t)(k == K_STR_LIT ? K_STR_LIT : 0u), .lasting = (uint8_t)(k == K_STR_LIT ? LAST_STRING : 0u),
                                                                 .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
                t->vs[t->vsp++] = (TwinVal){ .root = index, .start = index };
                pos = m->string_ends[at];
                expect = false;
                continue;
            }
            if (k == K_RPAREN && t->osp > 0 && t->os[t->osp - 1u].op == TO_CALL && t->os[t->osp - 1u].commas == 0 && t->vsp == t->os[t->osp - 1u].mark)
            {
                // A call without arguments.
                const TwinOp o = t->os[--t->osp];
                const TwinVal callee = t->vs[t->vsp - 1u];
                const uint32_t index = m->node_count;
                twin_push_node(t, (Node){ .op = N_CALL, .tok = o.tok, .left = (uint16_t)(index - callee.root), .argc = 0,
                                          .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
                t->vs[t->vsp - 1u] = (TwinVal){ .root = index, .start = callee.start };
                pos += 1u;
                expect = false;
                continue;
            }
            if (k == K_KW_BUILTIN_OFFSETOF || k == K_KW_GENERIC || k == K_KW_BUILTIN_VA_START || k == K_KW_BUILTIN_VA_ARG || k == K_KW_BUILTIN_VA_END ||
                k == K_KW_BUILTIN_VA_COPY)
            {
                t->refuse = R_BUILTIN;
                break;
            }
            t->refuse = R_SHAPE;
            break;
        }
        if (k == K_SEMI) { break; }
        if (k == K_DOT || k == K_ARROW)
        {
            if (m->kinds[pos + 1u] != K_IDENT || t->vsp < 1u) { t->refuse = R_SHAPE; break; }
            const TwinVal v = t->vs[t->vsp - 1u];
            const uint32_t index = m->node_count;
            twin_push_node(t, (Node){ .op = k == K_DOT ? N_DOT : N_ARROW, .tok = pos,
                                      .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
            t->vs[t->vsp - 1u] = (TwinVal){ .root = index, .start = v.start };
            pos += 2u;
            continue;
        }
        if (k == K_INC || k == K_DEC)
        {
            if (t->vsp < 1u) { t->refuse = R_SHAPE; break; }
            const TwinVal v = t->vs[t->vsp - 1u];
            const uint32_t index = m->node_count;
            twin_push_node(t, (Node){ .op = k == K_INC ? N_POSTINC : N_POSTDEC, .tok = pos,
                                      .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
            t->vs[t->vsp - 1u] = (TwinVal){ .root = index, .start = v.start };
            pos += 1u;
            continue;
        }
        if (k == K_LBRACKET)
        {
            t->os[t->osp++] = (TwinOp){ .op = TO_SUBSCRIPT, .tok = pos };
            pos += 1u;
            expect = true;
            continue;
        }
        if (k == K_LPAREN)
        {
            t->os[t->osp++] = (TwinOp){ .op = TO_CALL, .tok = pos, .mark = t->vsp };
            pos += 1u;
            expect = true;
            continue;
        }
        if (k == K_RBRACKET)
        {
            while (t->osp > 0 && twin_reducible(&t->os[t->osp - 1u]) && t->refuse == 0) { twin_reduce(t); }
            if (t->osp == 0 || t->os[t->osp - 1u].op != TO_SUBSCRIPT) { break; }
            const TwinOp o = t->os[--t->osp];
            if (t->vsp < 2u) { t->refuse = R_SHAPE; break; }
            t->vsp -= 1u;
            const TwinVal base = t->vs[t->vsp - 1u];
            const uint32_t index = m->node_count;
            twin_push_node(t, (Node){ .op = N_SUBSCRIPT, .tok = o.tok, .left = (uint16_t)(index - base.root),
                                      .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
            t->vs[t->vsp - 1u] = (TwinVal){ .root = index, .start = base.start };
            pos += 1u;
            continue;
        }
        if (k == K_RPAREN)
        {
            while (t->osp > 0 && twin_reducible(&t->os[t->osp - 1u]) && t->refuse == 0) { twin_reduce(t); }
            if (t->osp == 0) { break; }
            const TwinOp o = t->os[t->osp - 1u];
            if (o.op == TO_LPAREN)
            {
                t->osp -= 1u;
                if (t->vsp != 0) { m->nodes[t->vs[t->vsp - 1u].root].aux |= AUX_PAREN; }
                pos += 1u;
                continue;
            }
            if (o.op == TO_CALL)
            {
                t->osp -= 1u;
                const uint32_t argc = (uint32_t)o.commas + 1u;
                if (o.mark == 0 || t->vsp != o.mark + argc) { t->refuse = R_SHAPE; break; }
                const TwinVal callee = t->vs[o.mark - 1u];
                twin_push_node(t, (Node){ .op = N_ARG, .tok = pos, .left = (uint16_t)(m->node_count - callee.root), .argc = (uint8_t)(o.commas > 255u ? 255u : o.commas),
                                          .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
                const uint32_t index = m->node_count;
                twin_push_node(t, (Node){ .op = N_CALL, .tok = o.tok, .left = (uint16_t)(index - callee.root),
                                          .argc = (uint8_t)(argc > 255u ? 255u : argc), .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
                if (argc > 254u) { t->refuse = R_LIMIT; }
                t->vsp = o.mark;
                t->vs[t->vsp - 1u] = (TwinVal){ .root = index, .start = callee.start };
                pos += 1u;
                continue;
            }
            break;
        }
        if (k == K_COLON)
        {
            while (t->osp > 0 && twin_reducible(&t->os[t->osp - 1u]) && t->refuse == 0) { twin_reduce(t); }
            if (t->osp == 0 || t->os[t->osp - 1u].op != TO_TERNARY_Q) { break; }
            if (t->vsp < 1u) { t->refuse = R_SHAPE; break; }
            const TwinVal then_v = t->vs[--t->vsp];
            t->os[t->osp - 1u].op = TO_TERNARY_C;
            t->os[t->osp - 1u].prec = 3u;
            t->os[t->osp - 1u].mark = then_v.root;
            pos += 1u;
            expect = true;
            continue;
        }
        if (k == K_COMMA)
        {
            while (t->osp > 0 && twin_reducible(&t->os[t->osp - 1u]) && t->os[t->osp - 1u].prec >= 1u && t->refuse == 0) { twin_reduce(t); }
            if (t->osp == 0)
            {
                if (stop_at_comma) { break; }
                t->os[t->osp++] = (TwinOp){ .op = N_COMMA, .prec = 1u, .tok = pos };
                pos += 1u;
                expect = true;
                continue;
            }
            if (t->os[t->osp - 1u].op == TO_CALL)
            {
                TwinOp* call = &t->os[t->osp - 1u];
                if (t->vsp != call->mark + (uint32_t)call->commas + 1u) { t->refuse = R_SHAPE; break; }
                const uint32_t index = m->node_count;
                twin_push_node(t, (Node){ .op = N_ARG, .tok = pos, .left = (uint16_t)(index - t->vs[call->mark - 1u].root), .argc = (uint8_t)(call->commas > 255u ? 255u : call->commas),
                                          .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
                call->commas += 1u;
                pos += 1u;
                expect = true;
                continue;
            }
            t->os[t->osp++] = (TwinOp){ .op = N_COMMA, .prec = 1u, .tok = pos };
            pos += 1u;
            expect = true;
            continue;
        }
        const uint8_t prec = binary_prec(k);
        if (prec == 0) { break; }
        const bool rassoc = k == K_QUESTION || (k >= K_ASSIGN && k <= K_SHR_ASSIGN);
        while (t->osp > 0 && t->refuse == 0)
        {
            const TwinOp* top = &t->os[t->osp - 1u];
            if (!twin_reducible(top) || top->prec == 0) { break; }
            if (top->prec > prec || (top->prec == prec && !rassoc)) { twin_reduce(t); }
            else { break; }
        }
        if (k == K_QUESTION)
        {
            if (t->vsp < 1u) { t->refuse = R_SHAPE; break; }
            const TwinVal cond = t->vs[--t->vsp];
            const uint32_t index = m->node_count;
            twin_push_node(t, (Node){ .op = N_COND, .tok = pos, .aux = (uint8_t)(t->unevaluated != 0 ? AUX_UNEVALUATED : 0u) });
            (void)cond;
            t->os[t->osp++] = (TwinOp){ .op = TO_TERNARY_Q, .prec = 0u, .tok = pos, .start = index };
        }
        else
        {
            t->os[t->osp++] = (TwinOp){ .op = binary_node(k), .prec = prec, .tok = pos };
        }
        pos += 1u;
        expect = true;
    }
    while (t->osp > 0 && t->refuse == 0)
    {
        if (!twin_reducible(&t->os[t->osp - 1u])) { t->refuse = R_SHAPE; break; }
        twin_reduce(t);
    }
    if (t->refuse == 0 && t->vsp != 1u) { t->refuse = R_SHAPE; }
    if (t->refuse != 0)
    {
        m->node_count = first;
        pos = expr_end_by_brackets(m, begin, stop_at_comma);
    }
    *out_refuse = t->refuse;
    return pos;
}

// --------------------------------------------------------------------------------------------------------------------
// A body's statements: the expressions the generator compiles, each with its context, in units the machine takes or
// refuses whole.

static inline uint32_t twin_unit(Machine* m, uint32_t start)
{
    uint32_t index = m->unit_count;
    if (index < m->unit_cap) { m->units[index] = (Unit){ .first = m->expr_count, .start = start }; m->unit_count = index + 1u; }
    return index;
}

static inline uint32_t twin_add_expr(Machine* m, uint32_t pos, uint8_t context, bool stop_at_comma, FType target, uint32_t unit)
{
    uint8_t refuse = 0;
    const uint32_t first = m->node_count;
    const uint32_t end = twin_expr(m, pos, stop_at_comma, &refuse);
    if (m->expr_count < m->expr_cap)
    {
        m->exprs[m->expr_count++] = (Expr){ .start = pos, .end = end, .context = context, .stop_at_comma = stop_at_comma, .refuse = refuse, .target = target, .unit = unit,
                                            .first = first, .count = m->node_count - first, .after_return = (uint8_t)(context == CTX_RETURN) };
        m->units[unit].count += 1u;
        if (refuse != 0 && m->units[unit].refuse == 0) { m->units[unit].refuse = refuse; }
    }
    return end;
}

// The token after the group a bracket at POS opens.
static uint32_t group_end(const Machine* m, uint32_t pos)
{
    uint32_t depth = 0;
    uint32_t p = pos;
    for (;;)
    {
        const uint32_t k = m->kinds[p];
        if (k == K_EOF) { break; }
        if (k == K_LPAREN || k == K_LBRACKET || k == K_LBRACE) { depth += 1u; }
        else if (k == K_RPAREN || k == K_RBRACKET || k == K_RBRACE) { depth -= 1u; if (depth == 0) { p += 1u; break; } }
        p += 1u;
    }
    return p;
}

// The `;` that ends the statement at POS (outside every bracket).
static uint32_t statement_semi(const Machine* m, uint32_t pos)
{
    uint32_t depth = 0;
    uint32_t p = pos;
    for (;;)
    {
        const uint32_t k = m->kinds[p];
        if (k == K_EOF || (k == K_SEMI && depth == 0)) { break; }
        if (k == K_LPAREN || k == K_LBRACKET || k == K_LBRACE) { depth += 1u; }
        else if (k == K_RPAREN || k == K_RBRACKET || k == K_RBRACE) { if (depth == 0) { break; } depth -= 1u; }
        p += 1u;
    }
    return p;
}

// A declaration from POS to its `;`: each initializer that is an expression, with the declared object's type as its
// target. The object's fact is its binding's event, at the token after its declarator. Returns the token after the `;`.
static uint32_t twin_declaration(Machine* m, uint32_t pos, uint32_t* event_cursor)
{
    const uint32_t unit = twin_unit(m, pos);
    const uint32_t semi = statement_semi(m, pos);
    // A static object's initializer is a constant the generator's own evaluator reads, and a typedef or an extern has
    // none: no expression of the declaration is compiled as one.
    bool storage = false;
    uint32_t depth = 0;
    for (uint32_t p = pos; p < semi; p += 1)
    {
        const uint32_t k = m->kinds[p];
        if (k == K_LPAREN || k == K_LBRACKET || k == K_LBRACE) { depth += 1u; }
        else if (k == K_RPAREN || k == K_RBRACKET || k == K_RBRACE) { depth -= 1u; }
        else if (depth == 0 && (k == K_KW_STATIC || k == K_KW_TYPEDEF || k == K_KW_EXTERN)) { storage = true; }
        else if (depth == 0 && (k == K_ASSIGN || k == K_COMMA)) { break; }
    }
    uint32_t p = pos;
    depth = 0;
    while (!storage && p < semi)
    {
        const uint32_t k = m->kinds[p];
        if (k == K_LPAREN || k == K_LBRACKET || k == K_LBRACE) { depth += 1u; p += 1u; continue; }
        if (k == K_RPAREN || k == K_RBRACKET || k == K_RBRACE) { depth -= 1u; p += 1u; continue; }
        if (depth != 0 || k != K_ASSIGN) { p += 1u; continue; }
        // An initializer: the declared name is the token before the `=`, or the declarator is one this walk doesn't read.
        const uint32_t name = p - 1u;
        uint32_t e = *event_cursor;
        while (e < m->event_count && m->events[e].pos < p) { e += 1u; }
        *event_cursor = e;
        const MEvent* bind = NULL;
        for (uint32_t i = e; i < m->event_count && m->events[i].pos == p; i += 1)
        {
            if (m->events[i].what == DG_BIND && !m->events[i].is_tag && m->kinds[name] == K_IDENT && m->events[i].ident == m->data[name]) { bind = m->events + i; }
        }
        const uint32_t value = p + 1u;
        uint32_t next = value;
        if (bind == NULL)
        {
            // An array's or a function pointer's declarator: `T a[N] = "..."` and `= { 0 }` hold no expression; any other
            // initializer is refused with the declaration.
            const bool string = m->kinds[value] == K_STR_LIT || (m->kinds[value] == K_LBRACE && m->kinds[value + 1u] == K_STR_LIT);
            const bool zero = m->kinds[value] == K_LBRACE && m->kinds[value + 1u] == K_INT_LIT && m->data[value + 1u] == 0 &&
                              (m->kinds[value + 2u] == K_RBRACE || (m->kinds[value + 2u] == K_COMMA && m->kinds[value + 3u] == K_RBRACE));
            if (!(m->kinds[name] == K_RBRACKET && (string || zero))) { m->units[unit].refuse = R_SHAPE; }
        }
        else
        {
            const FType type = bind->leaf.type;
            const bool chars = ft_is_array(type) && (m->ctypes[type & FT_CIDX_MASK].inner & FT_PLAIN & ~1u) == T_I8;
            const bool string = chars && (m->kinds[value] == K_STR_LIT || (m->kinds[value] == K_LBRACE && m->kinds[value + 1u] == K_STR_LIT));
            if (ft_is_unsupported(type)) { m->units[unit].refuse = R_TYPE; }
            else if (string) { }
            else if (ft_is_scalar(type) || (ft_is_record(type) && m->kinds[value] != K_LBRACE))
            {
                if (m->kinds[value] == K_LBRACE) { m->units[unit].refuse = R_SHAPE; }
                else { next = twin_add_expr(m, value, CTX_STORE, true, type, unit); }
            }
            else
            {
                const bool zero = m->kinds[value] == K_LBRACE && m->kinds[value + 1u] == K_INT_LIT && m->data[value + 1u] == 0 &&
                                  (m->kinds[value + 2u] == K_RBRACE || (m->kinds[value + 2u] == K_COMMA && m->kinds[value + 3u] == K_RBRACE));
                if (!zero) { m->units[unit].refuse = R_SHAPE; }
            }
        }
        // To the `,` that ends the initializer (outside every bracket and conditional), or the `;`.
        uint32_t d = 0;
        uint32_t conditionals = 0;
        p = next > value ? next : value;
        while (p < semi)
        {
            const uint32_t kk = m->kinds[p];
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

static void twin_walk(Machine* m)
{
    m->node_count = 0;
    m->expr_count = 0;
    m->unit_count = 0;
    uint32_t event_cursor = 0;
    uint32_t depth = 1;
    uint32_t pos = m->begin + 1u;
    while (depth != 0 && pos < m->end)
    {
        const uint32_t k = m->kinds[pos];
        if (k == K_RBRACE) { depth -= 1u; pos += 1u; continue; }
        if (k == K_LBRACE) { depth += 1u; pos += 1u; continue; }
        if (k == K_SEMI || k == K_KW_ELSE || k == K_KW_DO) { pos += 1u; continue; }
        if (k == K_KW_CASE)
        {
            // To the `:` that ends the label's constant (a conditional's `:` is its own).
            uint32_t d = 0;
            uint32_t conditionals = 0;
            pos += 1u;
            for (;;)
            {
                const uint32_t kk = m->kinds[pos];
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
        if (k == K_IDENT && m->kinds[pos + 1u] == K_COLON) { pos += 2u; continue; }
        if (k == K_KW_ATTRIBUTE) { pos = statement_semi(m, pos) + 1u; continue; }
        if (k == K_KW_STATIC_ASSERT) { pos = statement_semi(m, pos) + 1u; continue; }
        if (k == K_KW_IF || k == K_KW_WHILE || k == K_KW_SWITCH)
        {
            const uint32_t unit = twin_unit(m, pos);
            const uint32_t end = twin_add_expr(m, pos + 2u, k == K_KW_SWITCH ? CTX_SWITCH : CTX_BRANCH, false, 0, unit);
            if (m->kinds[end] != K_RPAREN) { m->units[unit].refuse = R_SHAPE; pos = group_end(m, pos + 1u); }
            else { pos = end + 1u; }
            continue;
        }
        if (k == K_KW_FOR)
        {
            const uint32_t unit = twin_unit(m, pos);
            const uint32_t close = group_end(m, pos + 1u) - 1u;
            uint32_t p = pos + 2u;
            if (m->kinds[p] == K_SEMI) { p += 1u; }
            else if (is_declaration_start(m, p))
            {
                // (The declaration's unit is the for's own: its expressions are counted with the clauses'.)
                const uint32_t declared = m->unit_count;
                p = twin_declaration(m, p, &event_cursor);
                if (m->unit_count > declared)
                {
                    const Unit d = m->units[declared];
                    m->unit_count = declared;
                    for (uint32_t i = 0; i < d.count; i += 1) { m->exprs[d.first + i].unit = unit; }
                    m->units[unit].count += d.count;
                    if (d.refuse != 0 && m->units[unit].refuse == 0) { m->units[unit].refuse = d.refuse; }
                }
            }
            else
            {
                p = twin_add_expr(m, p, CTX_DISCARD, false, 0, unit);
                if (m->kinds[p] != K_SEMI) { m->units[unit].refuse = R_SHAPE; p = statement_semi(m, p); }
                p += 1u;
            }
            if (p < close && m->kinds[p] != K_SEMI)
            {
                p = twin_add_expr(m, p, CTX_BRANCH, false, 0, unit);
                if (m->kinds[p] != K_SEMI) { m->units[unit].refuse = R_SHAPE; p = statement_semi(m, p); }
            }
            p += 1u;
            if (p < close)
            {
                const uint32_t end = twin_add_expr(m, p, CTX_DISCARD, false, 0, unit);
                if (end != close) { m->units[unit].refuse = R_SHAPE; }
            }
            pos = close + 1u;
            continue;
        }
        if (k == K_KW_BREAK || k == K_KW_CONTINUE) { pos += 2u; continue; }
        if (k == K_KW_GOTO) { pos += 3u; continue; }
        if (k == K_KW_RETURN)
        {
            pos += 1u;
            if (m->kinds[pos] != K_SEMI)
            {
                const uint32_t unit = twin_unit(m, pos - 1u);
                const uint32_t end = twin_add_expr(m, pos, CTX_RETURN, false, m->ret_type, unit);
                if (m->kinds[end] != K_SEMI) { m->units[unit].refuse = R_SHAPE; pos = statement_semi(m, end); }
                else { pos = end; }
            }
            pos += 1u;
            continue;
        }
        if (is_declaration_start(m, pos)) { pos = twin_declaration(m, pos, &event_cursor); continue; }
        if (k == K_KW_ASM)
        {
            const uint32_t unit = twin_unit(m, pos);
            m->units[unit].refuse = R_SHAPE;
            pos = statement_semi(m, pos) + 1u;
            continue;
        }
        // `((void)(0));`, an assert's expansion without its condition, which the generator skips as it stands.
        if (k == K_LPAREN && m->kinds[pos + 1u] == K_LPAREN && m->kinds[pos + 2u] == K_KW_VOID && m->kinds[pos + 3u] == K_RPAREN && m->kinds[pos + 4u] == K_LPAREN &&
            m->kinds[pos + 5u] == K_INT_LIT && m->kinds[pos + 6u] == K_RPAREN && m->kinds[pos + 7u] == K_RPAREN && m->kinds[pos + 8u] == K_SEMI)
        {
            pos += 9u;
            continue;
        }
        {
            const uint32_t unit = twin_unit(m, pos);
            const uint32_t end = twin_add_expr(m, pos, CTX_DISCARD, false, 0, unit);
            if (m->kinds[end] != K_SEMI) { m->units[unit].refuse = R_SHAPE; pos = statement_semi(m, end); }
            else { pos = end; }
            pos += 1u;
        }
    }
}

#endif
