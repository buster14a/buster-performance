// The body machine's records and tables (buster#3703's step 2): a postfix record a leaf or operator of an expression,
// the names' facts by identifier, the members' slots, and what a body's passes share. A body's tokens are read from
// the recording's stream; its expressions' records are made by the reference path (twin.h, a token at a time, as the
// generator reads) or by the vector passes (vec.h), and typed by the sweep (sweep.h).
#ifndef BODY_BODY_H
#define BODY_BODY_H

#include "rec.h"
#include <immintrin.h>

// A record's operator.
enum
{
    N_NONE = 0,
    // Leaves.
    N_IDENT, N_INT, N_UINT, N_I64, N_U64, N_CHAR, N_F64, N_F32, N_STR, N_SIZEOF_T, N_ALIGNOF_T,
    // Postfix operators.
    N_DOT, N_ARROW, N_SUBSCRIPT, N_CALL, N_POSTINC, N_POSTDEC,
    N_ARG,          // a call's argument, after its records: its place among the arguments, and the callee
    // Prefix operators.
    N_PLUS1, N_MINUS1, N_TILDE, N_BANG, N_DEREF, N_ADDR, N_PREINC, N_PREDEC, N_CAST, N_SIZEOF_E, N_ALIGNOF_E,
    // Binary operators, by C's precedence.
    N_MUL, N_DIV, N_MOD, N_ADD, N_SUB, N_SHL, N_SHR, N_LT, N_LE, N_GT, N_GE, N_EQ, N_NE, N_AND, N_XOR, N_OR, N_LAND, N_LOR,
    // A conditional: its condition (at the `?`), then the operator over its two arms.
    N_COND, N_TERNARY,
    N_ASSIGN, N_ADD_ASSIGN, N_SUB_ASSIGN, N_MUL_ASSIGN, N_DIV_ASSIGN, N_MOD_ASSIGN, N_AND_ASSIGN, N_OR_ASSIGN, N_XOR_ASSIGN, N_SHL_ASSIGN, N_SHR_ASSIGN,
    N_COMMA,
    N_COUNT
};

// A value's kind, as the checks read it (the generator's FastValKind, without where the value stands).
#define VK_IMM      0x01u   // an integer constant: `imm`
#define VK_FIMM     0x02u   // a floating constant: `imm`'s bits
#define VK_LVALUE   0x04u
#define VK_BITFIELD 0x08u
#define VK_ADDR     0x10u   // an object's address: never null
#define VK_FUNC     0x20u   // a function by name
#define VK_FLAGS    0x40u   // a comparison's or a `!`'s value: 0 or 1
#define VK_OBJECT   0x80u   // an lvalue that is a named object's (a local's or a global's, a member or a constant element of one)

// What a value keeps in any parentheses (BUSTER_FVAL_LASTING_*).
#define LAST_FLOAT_CAST 0x01u
#define LAST_STRING 0x02u
#define LAST_UNALIGNED 0x04u
#define LAST_SIZEOF_POINTER 0x08u
#define LAST_ADDRESS 0x10u
// (The prototype's own, in the same byte: an enumerator, whose enum is in `place`; a value made where no code is.)
#define LAST_ENUMERATOR 0x40u
#define LAST_UNEVALUATED 0x80u

#define AUX_PAREN 0x01u       // the value stands in parentheses
#define AUX_UNEVALUATED 0x02u // in sizeof's operand
#define AUX_UNDER_ADDR 0x04u  // the operand of `&`
#define AUX_CALLED 0x08u      // a name with `(` after it

// Why a statement is refused: the first of its records' reasons.
enum
{
    R_NONE = 0,
    R_SHAPE,            // a statement or an expression the reader doesn't parse (a brace initializer, a compound literal, ...)
    R_TYPENAME,         // a type name past a specifier's words and `*`
    R_BUILTIN,          // a builtin's call, va_*, _Generic, offsetof
    R_FLAGGED,          // a symbol whose use takes the generator's cold path
    R_LIBCALL,          // a library call checked by its name, a nonnull or format function's
    R_TYPE,             // a type outside the tables: 128-bit, long double, a pointer four deep
    R_CONSTANT,         // a constant whose conversion, comparison or fold needs the generator's own look
    R_QUESTIONED,       // operands the full pipeline would question or refuse, by the tables
    R_SEQUENCE,         // modifications the -Wunsequenced check would look at
    R_SYNTAX,           // a token-shape check: precedence, parentheses, sizeof's operand
    R_LIMIT,            // a limit of the prototype's (a body's size, an expression's depth)
    R_BITFIELD,
    R_COUNT
};

// A name's fact as the machine's table holds it, 16 bytes: a leaf record's value half as it stands in the record
// (its type, value kind, marks and place), with the symbol's kind where the record's operator byte is. One load and
// one store make an identifier's leaf.
#define LEAF_KIND_MASK 0x07u
#define LEAF_COLD 0x80u     // a fact whose use is the generator's own: a flagged symbol, a builtin, no symbol, a wide enumerator
#define LEAF_CALLEE 0x40u   // a flagged function that is a callee alone: its marks are a callee's, and any other use is the generator's own
typedef struct LeafFact LeafFact;
struct LeafFact
{
    FType type;
    uint8_t vk;
    uint8_t marks;
    uint8_t kind;     // FK_* | LEAF_COLD; a record's `top` there is 0
    uint8_t lasting;
    uint32_t place;   // a local's frame offset; a global's or a function's symbol; an enumerator's enum
    int32_t value;    // an enumerator's value; else the symbol's misc bits, and a flagged one's use flags above them
};
_Static_assert(sizeof(LeafFact) == 16u, "a name's fact in the machine's table");

static LeafFact leaf_of_fact(Fact f)
{
    LeafFact l = { .type = f.type, .kind = f.kind, .place = f.place, .value = (int32_t)((uint32_t)f.misc | ((uint32_t)f.flags << 8)) };
    if (f.kind == FK_LOCAL)
    {
        l.vk = VK_LVALUE | VK_OBJECT;
        l.marks = (uint8_t)(f.flags == USE_REGISTER ? MARK_REGISTER : 0u);
        if ((f.flags & ~USE_REGISTER) != 0) { l.kind |= LEAF_COLD; }
    }
    else if (f.kind == FK_GLOBAL)
    {
        l.vk = VK_LVALUE | VK_OBJECT;
        if (f.flags != 0) { l.kind |= LEAF_COLD; }
    }
    else if (f.kind == FK_FUNC)
    {
        l.vk = VK_FUNC;
        l.marks = (uint8_t)(f.marks & (MARK_PURE | MARK_NONNULL));
        if (f.flags != 0 && (f.flags & (USE_UNSUPPORTED | USE_DEPRECATED | USE_FORMAT)) == 0)
        {
            // fast_cc_push_flagged_symbol: called, its call is checked by its name or its attributes.
            l.kind |= LEAF_CALLEE;
            l.marks = (uint8_t)((MARK_NONNULL * (uint32_t)((f.flags & USE_NONNULL) != 0)) | (f.marks & MARK_NONNULL) |
                                (MARK_UNUSED_RESULT * (uint32_t)((f.flags & USE_UNUSED_RESULT) != 0)) | (MARK_PURE * (uint32_t)((f.flags & USE_PURE) != 0)));
        }
        else if (f.flags != 0) { l.kind |= LEAF_COLD; l.marks = f.marks; }
    }
    else if (f.kind == FK_ENUM_CONST)
    {
        l.vk = VK_IMM;
        l.marks = MARK_NONLITERAL;
        l.lasting = LAST_ENUMERATOR;
        l.place = f.extra;
        l.value = (int32_t)f.place;
        if ((f.misc & 0x80u) != 0 || f.flags != 0) { l.kind |= LEAF_COLD; }
    }
    else if (f.kind == FK_TYPEDEF)
    {
        if (f.flags != 0) { l.kind |= LEAF_COLD; }
    }
    else
    {
        l.kind |= LEAF_COLD;
    }
    return l;
}

typedef struct MEvent MEvent;
struct MEvent
{
    uint32_t pos;
    uint32_t ident;
    uint32_t is_tag;
    uint32_t what;
    LeafFact leaf;    // a tag's: its complex type in `type`
};

typedef struct Node Node;
struct Node
{
    uint8_t op;
    uint8_t aux;
    uint16_t left;     // the distance back to the left operand's record: a binary operator's, a subscript's base, a call's or an argument's callee, a conditional's then arm
    uint16_t left2;    // a conditional's: the distance back to its condition's record
    uint8_t argc;      // a call's arguments; an argument's place among them
    uint8_t refuse;
    uint32_t tok;
    FType type;        // the value's type; a cast's target and sizeof(type)'s type until the sweep
    uint8_t vk;
    uint8_t marks;
    uint8_t top;       // the operator that made the value, outside parentheses: a binary operator's token, K_BANG, K_STR_LIT, K_CHAR_LIT, K_ASSIGN
    uint8_t lasting;
    uint32_t place;    // a leaf's place; an enumerator's enum; a member's offset
    int64_t imm;
};
_Static_assert(sizeof(Node) == 32u, "a record");

// An expression the statements' walk found, and a statement, the unit the machine takes or refuses.
enum { CTX_VALUE = 0, CTX_STORE = 1, CTX_DISCARD = 2, CTX_BRANCH = 3, CTX_RETURN = 4, CTX_SWITCH = 5 };
typedef struct Expr Expr;
struct Expr
{
    uint32_t start;
    uint32_t end;
    uint8_t context;
    uint8_t stop_at_comma;
    uint8_t refuse;
    uint8_t after_return;
    FType target;         // a store's or a return's type
    uint32_t unit;
    uint32_t first;       // its records
    uint32_t count;
};

typedef struct Unit Unit;
struct Unit
{
    uint32_t first;       // its expressions
    uint32_t count;
    uint32_t start;       // its first token
    uint8_t refuse;
};

// A member's slot: the record type and the name, and the member.
typedef struct MemberSlot MemberSlot;
struct MemberSlot
{
    uint32_t cidx;
    uint32_t field;
    FType type;
    uint32_t offset;      // the byte offset in the low 24 bits; bit 24: a bit-field; bit 25: below its type's alignment; bits 26..31: a bit-field's width
};
#define MEMBER_BITFIELD 0x01000000u
#define MEMBER_UNALIGNED 0x02000000u

typedef struct Machine Machine;
struct Machine
{
    const Recording* rec;
    const uint8_t* kinds;
    const uint32_t* data;
    const uint64_t* nums;
    const CType* ctypes;
    const FType* param_types;
    LeafFact* facts;      // by identifier
    LeafFact* facts_initial;
    MEvent* all_events;   // the recording's events, as the machine applies them
    uint32_t* tags;       // by identifier: the tag's complex type
    MemberSlot* members;
    uint32_t member_mask;
    int unsigned_char;
    // The body being read.
    uint32_t begin;
    uint32_t end;
    FType ret_type;
    LeafFact* tokfact;    // by token of the body: an identifier's fact where it stands
    uint64_t* typedef_bits; // by token of the body, a bit each: an identifier that names a typedef
    Node* nodes;
    uint32_t node_count;
    uint32_t node_cap;
    Expr* exprs;
    uint32_t expr_count;
    uint32_t expr_cap;
    Unit* units;
    uint32_t unit_count;
    uint32_t unit_cap;
    const MEvent* events; // the body's events, by position
    uint32_t event_count;
    // The strings' types, given: by token (the checker fills it from the recording).
    const FType* string_types;
    const uint32_t* string_ends;
    uint32_t body_cap;
};

static inline uint32_t member_hash(uint32_t cidx, uint32_t field)
{
    const uint64_t key = ((uint64_t)cidx << 32) | field;
    return (uint32_t)((key * UINT64_C(0x9e3779b97f4a7c15)) >> 40);
}

static void machine_init(Machine* m, const Recording* r)
{
    memset(m, 0, sizeof(*m));
    m->rec = r;
    m->kinds = r->kinds;
    m->data = r->data;
    m->nums = r->nums;
    m->ctypes = r->ctypes;
    m->param_types = r->param_types;
    m->unsigned_char = r->unsigned_char;
    const uint32_t idents = r->ident_count + 2u;
    m->facts = (LeafFact*)aligned_alloc(64, ((size_t)idents * sizeof(LeafFact) + 4159u) & ~(size_t)63u);
    m->facts_initial = (LeafFact*)aligned_alloc(64, ((size_t)idents * sizeof(LeafFact) + 4159u) & ~(size_t)63u);
    for (uint32_t i = 0; i < idents; i += 1) { m->facts_initial[i] = leaf_of_fact(r->builtin_facts[i]); }
    m->all_events = (MEvent*)aligned_alloc(64, (((size_t)r->event_count + 1u) * sizeof(MEvent) + 63u) & ~(size_t)63u);
    for (uint32_t i = 0; i < r->event_count; i += 1)
    {
        const Event* e = r->events + i;
        m->all_events[i] = (MEvent){ .pos = e->pos, .ident = e->ident, .is_tag = e->is_tag, .what = e->what,
                                     .leaf = e->is_tag ? (LeafFact){ .type = e->fact.type } : leaf_of_fact(e->fact) };
    }
    m->tags = (uint32_t*)aligned_alloc(64, ((size_t)idents * 4u + 4159u) & ~(size_t)63u);
    // The members' slots: the generator's rows, by a hash of the record's type and the member's name.
    uint32_t slots = 1024u;
    while (slots < r->member_count * 3u) { slots *= 2u; }
    m->member_mask = slots - 1u;
    m->members = (MemberSlot*)aligned_alloc(64, (size_t)slots * sizeof(MemberSlot));
    memset(m->members, 0, (size_t)slots * sizeof(MemberSlot));
    for (uint32_t c = 1; c < r->ctype_count; c += 1)
    {
        const CType* ct = r->ctypes + c;
        if ((ct->kind == C_STRUCT || ct->kind == C_UNION) && ct->count != 0 && ct->start + ct->count <= r->member_count)
        {
            for (uint32_t i = 0; i < ct->count; i += 1)
            {
                const MemberInfo* mi = r->member_info + ct->start + i;
                const uint32_t field = r->member_ids[ct->start + i];
                uint32_t slot = member_hash(c, field) & m->member_mask;
                // (The first of a name's members is the one the generator's scan finds.)
                while (m->members[slot].cidx != 0 && !(m->members[slot].cidx == c && m->members[slot].field == field)) { slot = (slot + 1u) & m->member_mask; }
                if (m->members[slot].cidx == 0)
                {
                    m->members[slot] = (MemberSlot){ .cidx = c, .field = field, .type = mi->type,
                                                     .offset = (mi->byte_offset & 0xffffffu) | (mi->bit_width != 0 ? MEMBER_BITFIELD | ((uint32_t)mi->bit_width << 26) : 0u) |
                                                               (mi->bit_width == 0 && mi->bit_signed > 1u ? MEMBER_UNALIGNED : 0u) };
                }
            }
        }
    }
    m->body_cap = 1u << 16;
    m->tokfact = (LeafFact*)aligned_alloc(64, (size_t)m->body_cap * sizeof(LeafFact));
    m->typedef_bits = (uint64_t*)aligned_alloc(64, (size_t)m->body_cap / 8u + 64u);
    m->node_cap = m->body_cap;
    m->nodes = (Node*)aligned_alloc(64, (size_t)m->node_cap * sizeof(Node));
    m->expr_cap = m->body_cap / 2u;
    m->exprs = (Expr*)aligned_alloc(64, (size_t)m->expr_cap * sizeof(Expr));
    m->unit_cap = m->body_cap / 2u;
    m->units = (Unit*)aligned_alloc(64, (size_t)m->unit_cap * sizeof(Unit));
}

// The names' facts and the tags as they stand before the unit's first declaration.
static void machine_reset(Machine* m)
{
    const uint32_t idents = m->rec->ident_count + 2u;
    memcpy(m->facts, m->facts_initial, (size_t)idents * sizeof(LeafFact));
    memset(m->tags, 0, (size_t)idents * 4u);
}

static inline void machine_apply(Machine* m, const MEvent* e)
{
    if (e->is_tag) { m->tags[e->ident] = e->leaf.type; }
    else { m->facts[e->ident] = e->leaf; }
}

static inline const MemberSlot* member_find(const Machine* m, uint32_t cidx, uint32_t field)
{
    uint32_t slot = member_hash(cidx, field) & m->member_mask;
    const MemberSlot* found = NULL;
    for (;;)
    {
        const MemberSlot* s = m->members + slot;
        if (s->cidx == cidx && s->field == field) { found = s; break; }
        if (s->cidx == 0) { break; }
        slot = (slot + 1u) & m->member_mask;
    }
    return found;
}

// A type's class for the tables: a scalar's kind (0..15), 16 a pointer, 17 a struct, 18 a union, 19 an enum, 20 an
// array, 21 a function.
enum { CL_PTR = 16, CL_STRUCT = 17, CL_UNION = 18, CL_ENUM = 19, CL_ARRAY = 20, CL_FUNC = 21, CL_COUNT = 22 };
static inline uint32_t type_class(FType t)
{
    const uint32_t kind = (t >> FT_KIND_SH) & 7u;
    uint32_t cls = t & 15u;
    if ((t & FT_PTR_MASK) != 0 || (ft_is_complex(t) && kind == C_PTR)) { cls = CL_PTR; }
    else if (ft_is_complex(t)) { cls = 16u + kind; }
    return cls;
}

#endif
