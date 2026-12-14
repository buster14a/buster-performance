// The check: a body's expressions, records and values as the machine made them against the recording's.
#ifndef BODY_CHECK_H
#define BODY_CHECK_H

#include "body.h"

typedef struct Check Check;
struct Check
{
    // A body's oracle, by token: the expression that starts there (+ 1), the leaf, and the operators' records by a hash
    // of their token and operator.
    uint32_t* expr_at;
    uint32_t* leaf_at;
    uint32_t* value_at;
    FType* string_types;
    uint32_t* string_ends;
    uint32_t* node_keys;
    uint32_t* node_values;
    uint32_t node_mask;
    uint32_t cap;
    // The counts.
    uint64_t oracle_tokens;
    uint64_t found_tokens;        // tokens of the oracle's expressions the walk found with their ends
    uint64_t taken_tokens;        // ... in statements the machine takes
    uint64_t exprs_found;
    uint64_t exprs_missing;       // the oracle's, not found
    uint64_t exprs_extra;         // the walk's, not the oracle's
    uint64_t exprs_end_differs;
    uint64_t exprs_flags_differ;
    uint64_t exprs_taken;
    uint64_t units;
    uint64_t units_taken;
    uint64_t nodes_checked;
    uint64_t nodes_missing;       // a record the oracle has no operator for
    uint64_t nodes_unmatched;     // an oracle's operator no record stands for
    uint64_t types_differ;
    uint64_t leaves_checked;
    uint64_t leaves_differ;
    uint64_t results_checked;
    uint64_t results_differ;
    uint64_t imm_checked;
    uint64_t imm_differ;
    uint64_t imm_kind_differ;
    uint64_t lvalue_differ;
    uint64_t marks_differ;
    uint64_t top_differ;
    uint64_t conv_checked;
    uint64_t conv_differ;
    uint64_t vector_nodes;
    uint64_t vector_nodes_differ;
    uint64_t vector_exprs_differ;
    uint64_t vector_units_differ;
    uint64_t vector_fallbacks;
    uint64_t refuse_tokens[R_COUNT];
    uint64_t refuse_units[R_COUNT];
    uint64_t asked_in_taken[32];
    uint64_t asked_total[32];
    uint32_t printed;
    uint32_t print_limit;
};

static void check_init(Check* c, uint32_t cap)
{
    memset(c, 0, sizeof(*c));
    c->cap = cap;
    c->expr_at = (uint32_t*)calloc(cap, 4u);
    c->leaf_at = (uint32_t*)calloc(cap, 4u);
    c->value_at = (uint32_t*)calloc(cap, 4u);
    c->string_types = (FType*)calloc(cap, 4u);
    c->string_ends = (uint32_t*)calloc(cap, 4u);
    c->node_mask = cap * 4u - 1u;
    c->node_keys = (uint32_t*)calloc((size_t)cap * 4u, 4u);
    c->node_values = (uint32_t*)calloc((size_t)cap * 4u, 4u);
    c->print_limit = 40u;
}

static inline uint32_t check_node_key(uint32_t at, uint32_t op) { return (at << 8) | (op & 0xffu); }

static void check_node_put(Check* c, uint32_t key, uint32_t value)
{
    uint32_t slot = (key * UINT32_C(0x9e3779b1)) & c->node_mask;
    while (c->node_keys[slot] != 0 && c->node_keys[slot] != key + 1u) { slot = (slot + 1u) & c->node_mask; }
    c->node_keys[slot] = key + 1u;
    c->node_values[slot] = value;
}

static uint32_t check_node_get(const Check* c, uint32_t key)
{
    uint32_t slot = (key * UINT32_C(0x9e3779b1)) & c->node_mask;
    uint32_t value = 0;
    while (c->node_keys[slot] != 0)
    {
        if (c->node_keys[slot] == key + 1u) { value = c->node_values[slot]; break; }
        slot = (slot + 1u) & c->node_mask;
    }
    return value;
}

// A body's oracle laid out by token; the strings' types are what the machine is given of them.
static void check_body_begin(Check* c, const Recording* r, const Body* b)
{
    const uint32_t tokens = b->end - b->begin + 2u;
    memset(c->expr_at, 0, (size_t)tokens * 4u);
    memset(c->leaf_at, 0, (size_t)tokens * 4u);
    memset(c->value_at, 0, (size_t)tokens * 4u);
    memset(c->string_types, 0, (size_t)tokens * 4u);
    memset(c->node_keys, 0, ((size_t)c->node_mask + 1u) * 4u);
    for (uint32_t i = b->gen_first; i <= b->gen_last; i += 1)
    {
        const Gen* g = r->gen + i;
        const uint32_t at = g->pos - b->begin;
        if (at >= tokens) { continue; }
        if (g->tag == DG_LEAF) { c->leaf_at[at] = i; }
        else if (g->tag == DG_VALUE)
        {
            c->value_at[at] = i;
            if (g->a == 3u) { c->string_types[at] = g->val.type; c->string_ends[at] = g->x; }
        }
        else if (g->tag == DG_NODE) { check_node_put(c, check_node_key(at, g->a), i); }
    }
    for (uint32_t e = 0; e < b->expr_count; e += 1)
    {
        const OracleExpr* oe = r->exprs + b->expr_first + e;
        c->expr_at[oe->start - b->begin] = b->expr_first + e + 1u;
    }
}

// The oracle's operator a record stands for: its key's token (relative to the body) and operator; false for a record
// that has none (a leaf, a conditional's condition).
static bool check_oracle_key(const Machine* m, const Node* n, uint32_t* out_at, uint32_t* out_op)
{
    static const uint8_t unary[N_COUNT] = {
        [N_PLUS1] = FEOP_UNARY_PLUS, [N_MINUS1] = FEOP_UNARY_MINUS, [N_TILDE] = FEOP_UNARY_TILDE, [N_BANG] = FEOP_UNARY_BANG, [N_DEREF] = FEOP_DEREF,
        [N_ADDR] = FEOP_ADDR, [N_PREINC] = FEOP_PRE_INC, [N_PREDEC] = FEOP_PRE_DEC,
    };
    uint32_t at = n->tok - m->begin;
    uint32_t op = 0;
    bool has = true;
    if (n->op == N_DOT || n->op == N_ARROW || n->op == N_POSTINC || n->op == N_POSTDEC) { op = FEOP_TOK_BASE + m->kinds[n->tok]; }
    else if (n->op == N_SUBSCRIPT) { op = FEOP_SUBSCRIPT; }
    else if (n->op == N_CALL) { op = FEOP_CALL; }
    else if (n->op >= N_PLUS1 && n->op <= N_PREDEC) { op = unary[n->op]; }
    else if (n->op == N_CAST)
    {
        uint32_t p = n->tok;
        while (m->kinds[p] != K_RPAREN) { p += 1u; }
        at = p + 1u - m->begin;
        op = FEOP_CAST;
    }
    else if (n->op == N_SIZEOF_E) { at += 1u; op = FEOP_SIZEOF_UNARY; }
    else if (n->op == N_ARG) { has = false; }
    else if (n->op == N_TERNARY) { op = FEOP_TERNARY_C; }
    else if ((n->op >= N_MUL && n->op <= N_LOR) || (n->op >= N_ASSIGN && n->op <= N_COMMA)) { op = FEOP_TOK_BASE + m->kinds[n->tok]; }
    else { has = false; }
    *out_at = at;
    *out_op = op;
    return has;
}

#endif
