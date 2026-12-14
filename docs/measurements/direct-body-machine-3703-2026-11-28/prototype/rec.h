// The recording (buster#3703's step 2): c_direct's own compile of a unit, dumped by the instrumented harness
// (-DBUSTER_DIRECT_DUMP): the token stream, the generator's tables at the unit's end, and gen.bin, a 64-byte record for
// each body, binding, expression, leaf and operator in the order the generator made them. What the body machine is
// given comes from here (a body's tokens, each name's fact where it is bound, the types' tables), and so does what its
// answers are checked against (each expression's range and value, each operator's value).
#ifndef BODY_REC_H
#define BODY_REC_H

#include "ftype.h"
#include "kinds.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum
{
    DG_BODY_BEGIN = 1, DG_BODY_END = 2, DG_BIND = 3, DG_UNBIND = 4, DG_SYMSET = 5, DG_EXPR_BEGIN = 6, DG_EXPR_RESULT = 7, DG_EXPR_END = 8,
    DG_LEAF = 9, DG_VALUE = 10, DG_NODE = 11, DG_ARG = 12, DG_CTX = 13, DG_REWRITE = 14, DG_TAGBIND = 15,
};

// The generator's value (FastVal), as gen.bin holds one.
typedef struct GenVal GenVal;
struct GenVal
{
    FType type;
    uint8_t kind;
    uint8_t reg;
    uint8_t is_lvalue;
    uint8_t is_func_sym;
    int64_t imm;
    uint32_t sym_idx;
    uint8_t bf_off;
    uint8_t bf_width;
    uint8_t bf_unit;
    uint8_t bf_signed;
    uint8_t marks;
    uint8_t op;
    uint8_t lasting;
    uint8_t seq_start;
    uint32_t seq_ident;
};
_Static_assert(sizeof(GenVal) == 32u, "the generator's value");

// FastValKind.
enum
{
    GV_VOID = 0, GV_IMM = 1, GV_FIMM = 2, GV_REG = 3, GV_XMM = 4, GV_LOCAL = 5, GV_GLOBAL = 6, GV_INDIRECT = 7, GV_SPILL = 8, GV_SPILL_ADDR = 9,
    GV_FLAGS = 10, GV_BITFIELD = 11, GV_BUILTIN = 12, GV_LOCAL_ADDR = 13, GV_GLOBAL_ADDR = 14,
};

typedef struct Gen Gen;
struct Gen
{
    uint8_t tag;
    uint8_t a;
    uint8_t b;
    uint8_t c;
    uint32_t pos;
    uint32_t x;
    uint32_t y;
    GenVal val;
    uint32_t e[4];
};
_Static_assert(sizeof(Gen) == 64u, "a recording's record");

// The generator's operator codes (FastExprOpKind), as a node's `a` has them; a token's operator is 64 + its kind.
enum
{
    FEOP_LPAREN = 1, FEOP_SUBSCRIPT = 2, FEOP_CALL = 3, FEOP_GENERIC_CTRL = 4, FEOP_GENERIC_SEL = 5, FEOP_VA_START = 6, FEOP_VA_ARG = 7,
    FEOP_VA_END = 8, FEOP_VA_COPY = 9, FEOP_COMPOUND_LIT = 10, FEOP_TERNARY_Q = 11, FEOP_UNARY_PLUS = 20, FEOP_UNARY_MINUS = 21,
    FEOP_UNARY_TILDE = 22, FEOP_UNARY_BANG = 23, FEOP_DEREF = 24, FEOP_ADDR = 25, FEOP_PRE_INC = 26, FEOP_PRE_DEC = 27, FEOP_CAST = 28,
    FEOP_SIZEOF_UNARY = 29, FEOP_ALIGNOF_UNARY = 30, FEOP_TERNARY_C = 36, FEOP_TOK_BASE = 64,
};

// A name's fact: what an expression needs of the symbol an identifier names, 16 bytes.
enum { FK_NONE = 0, FK_TYPEDEF = 1, FK_ENUM_CONST = 2, FK_LOCAL = 3, FK_GLOBAL = 4, FK_FUNC = 5, FK_BUILTIN = 6 };
// A symbol's use flags and push marks (BUSTER_FSYM_*, BUSTER_FVAL_MARK_*).
#define USE_UNSUPPORTED 0x01u
#define USE_DEPRECATED 0x02u
#define USE_FORMAT 0x04u
#define USE_NONNULL 0x08u
#define USE_UNUSED_RESULT 0x10u
#define USE_REGISTER 0x20u
#define USE_PURE 0x40u
#define USE_ALIGNED 0x80u
#define MARK_REGISTER 0x01u
#define MARK_NONNULL 0x02u
#define MARK_UNUSED_RESULT 0x04u
#define MARK_EFFECT 0x08u
#define MARK_PURE 0x10u
#define MARK_NONLITERAL 0x20u
#define MARK_CONST_ARMS 0x40u
#define MARK_SHIFTED 0x80u
// A fact's misc: a parameter declared an array, the variable's fold class (2 bits), a noreturn function, the storage.
#define MISC_ARRAY_PARAM 0x01u
#define MISC_FOLD_SH 1u
#define MISC_NORETURN 0x08u
#define MISC_STORAGE_SH 4u

typedef struct Fact Fact;
struct Fact
{
    FType type;
    uint8_t kind;
    uint8_t flags;    // use flags
    uint8_t marks;    // the marks a use by name gives its value
    uint8_t misc;
    uint32_t place;   // a local's frame offset; a global's or a function's symbol; an enumerator's value
    uint32_t extra;   // an enumerator's enum; else 0
};
_Static_assert(sizeof(Fact) == 16u, "a name's fact");

// A change of a name's fact, or of a tag's type (is_tag), at a token: a binding, a local's place once its initializer
// is read, the end of a scope.
typedef struct Event Event;
struct Event
{
    uint32_t pos;
    uint32_t ident;
    uint32_t sym;
    uint8_t is_tag;
    uint8_t what;     // DG_BIND, DG_SYMSET, DG_UNBIND, DG_TAGBIND; 0 a correction the loader made from a use
    Fact fact;        // a tag's: its complex type in `type`
};

typedef struct OracleExpr OracleExpr;
struct OracleExpr
{
    uint32_t start;
    uint32_t end;
    uint8_t flags;        // stop_at_comma | discard << 1 | branch << 2 | branch_on_true << 3
    uint8_t dead;
    uint8_t bailed;
    uint8_t context;      // 0 none, 1 a store's target, 2 a return's, 3 a switch's
    FType context_type;
    uint32_t first;       // its records in gen: (first, last)
    uint32_t last;
    uint32_t result;      // its DG_EXPR_RESULT record, or 0
    uint32_t asked;       // the cold checks asked in it
};

typedef struct Body Body;
struct Body
{
    uint32_t begin;       // its `{`
    uint32_t end;         // past its `}`
    uint32_t sym;
    FType fn_type;
    FType ret_type;
    uint8_t mode;         // 0 compiled where defined, 1 checked there, 2 deferred to the unit's end
    uint8_t bailed;
    uint32_t pre_first;   // the file scope's events since the body before, applied before it
    uint32_t pre_count;
    uint32_t event_first; // its own, by position
    uint32_t event_count;
    uint32_t expr_first;
    uint32_t expr_count;
    uint32_t gen_first;
    uint32_t gen_last;
};

typedef struct Recording Recording;
struct Recording
{
    uint8_t* kinds;       // 256 bytes of zero before and after
    uint32_t* data;
    uint32_t count;
    uint64_t* nums;
    uint32_t num_count;
    Gen* gen;
    uint32_t gen_count;
    CType* ctypes;
    uint32_t ctype_count;
    uint32_t* member_ids;
    MemberInfo* member_info;
    uint32_t member_count;
    FType* param_types;
    uint32_t param_type_count;
    uint32_t ident_count;
    int unsigned_char;
    int ok;
    Body* bodies;
    uint32_t body_count;
    OracleExpr* exprs;
    uint32_t expr_count;
    Event* events;        // each body's pre events, then its own
    uint32_t event_count;
    Fact* builtin_facts;  // by identifier: the builtins' facts (and none for the others), a name's fact without a symbol
    uint32_t* tag_initial;
    // The loader's counts.
    uint32_t leaves;
    uint32_t leaf_fixes_marks;
    uint32_t leaf_fixes_other;
    uint32_t leaf_binding_mismatch;
    uint64_t expr_tokens;
    char dir[1024];
};

static void* rec_read(const char* dir, const char* name, size_t* size, size_t pad_before, size_t pad_after, int required)
{
    char path[1280];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    const int fd = open(path, O_RDONLY);
    struct stat st;
    void* result = NULL;
    *size = 0;
    if (fd < 0 || fstat(fd, &st) != 0)
    {
        if (required) { fprintf(stderr, "recording: can't read %s\n", path); exit(2); }
    }
    else
    {
        uint8_t* bytes = (uint8_t*)calloc(pad_before + (size_t)st.st_size + pad_after + 64u, 1);
        if (read(fd, bytes + pad_before, (size_t)st.st_size) != st.st_size) { fprintf(stderr, "recording: short read of %s\n", path); exit(2); }
        *size = (size_t)st.st_size;
        result = bytes + pad_before;
    }
    if (fd >= 0) { close(fd); }
    return result;
}

static inline bool fact_same(Fact a, Fact b) { return memcmp(&a, &b, sizeof(a)) == 0; }

static Fact fact_of_bind(const Gen* g)
{
    Fact f = { .type = g->e[0], .kind = g->a, .flags = g->c };
    if (g->a == FK_LOCAL) { f.place = g->e[1]; }
    else if (g->a == FK_GLOBAL || g->a == FK_FUNC) { f.place = g->y; }
    else if (g->a == FK_ENUM_CONST) { f.place = g->e[2]; f.extra = g->e[3]; f.marks = MARK_NONLITERAL; }
    return f;
}

static Fact fact_of_leaf(const Gen* g)
{
    const uint32_t kind = g->a & 7u;
    Fact f = { .type = g->val.type, .kind = (uint8_t)kind, .flags = g->b, .marks = g->c };
    const uint32_t packed = g->e[0];
    f.misc = (uint8_t)((packed & 1u) | (((packed >> 8) & 3u) << MISC_FOLD_SH) | (((packed >> 16) & 1u) != 0 ? MISC_NORETURN : 0u) | (((packed >> 24) & 7u) << MISC_STORAGE_SH));
    if (kind == FK_LOCAL) { f.place = g->e[1]; }
    else if (kind == FK_GLOBAL || kind == FK_FUNC) { f.place = g->x; }
    else if (kind == FK_ENUM_CONST)
    {
        f.place = (uint32_t)(uint64_t)g->val.imm;
        f.extra = g->e[3];
        // (An enumerator past an int's range: its value isn't the fact's 32 bits.)
        if (g->val.imm != (int64_t)(int32_t)(uint32_t)(uint64_t)g->val.imm) { f.misc |= 0x80u; }
    }
    return f;
}

static int event_by_pos(const void* a, const void* b)
{
    const Event* x = (const Event*)a;
    const Event* y = (const Event*)b;
    // (A stable order: the events' own places in the array break ties.)
    return x->pos != y->pos ? (x->pos < y->pos ? -1 : 1) : (x < y ? -1 : (x > y ? 1 : 0));
}

static bool recording_load(Recording* r, const char* dir)
{
    memset(r, 0, sizeof(*r));
    snprintf(r->dir, sizeof(r->dir), "%s", dir);
    size_t size = 0;
    r->kinds = (uint8_t*)rec_read(dir, "kinds.bin", &size, 256, 256, 1);
    r->count = (uint32_t)size;
    r->data = (uint32_t*)rec_read(dir, "data.bin", &size, 1024, 1024, 1);
    r->nums = (uint64_t*)rec_read(dir, "nums.bin", &size, 0, 64, 1);
    r->num_count = (uint32_t)(size / 8u);
    r->gen = (Gen*)rec_read(dir, "gen.bin", &size, 0, 64, 1);
    r->gen_count = (uint32_t)(size / sizeof(Gen));
    r->ctypes = (CType*)rec_read(dir, "ctypes.bin", &size, 0, 64, 1);
    r->ctype_count = (uint32_t)(size / sizeof(CType));
    r->member_ids = (uint32_t*)rec_read(dir, "member_ids.bin", &size, 0, 64, 1);
    r->member_info = (MemberInfo*)rec_read(dir, "member_info.bin", &size, 0, 64, 1);
    r->member_count = (uint32_t)(size / sizeof(MemberInfo));
    r->param_types = (FType*)rec_read(dir, "param_types.bin", &size, 0, 64, 1);
    r->param_type_count = (uint32_t)(size / 4u);
    {
        char* text = (char*)rec_read(dir, "gen.txt", &size, 0, 1, 1);
        const char* p = strstr(text, "idents ");
        r->ident_count = p != NULL ? (uint32_t)strtoul(p + 7, NULL, 10) : 0u;
        p = strstr(text, "unsigned-char ");
        r->unsigned_char = p != NULL ? atoi(p + 14) : 0;
        p = strstr(text, "ok ");
        r->ok = p != NULL ? atoi(p + 3) : 0;
    }
    const uint32_t idents = r->ident_count + 2u;

    // The bodies, the expressions and the events, in one pass over gen: the names' facts are replayed as the generator
    // bound them, and each use's fact is compared with the replay's.
    uint32_t bodies = 0, exprs = 0, events = 0;
    uint32_t max_sym = 0;
    for (uint32_t i = 0; i < r->gen_count; i += 1)
    {
        const Gen* g = r->gen + i;
        bodies += g->tag == DG_BODY_BEGIN;
        exprs += g->tag == DG_EXPR_BEGIN;
        events += g->tag == DG_BIND || g->tag == DG_UNBIND || g->tag == DG_SYMSET || g->tag == DG_TAGBIND || g->tag == DG_LEAF;
        if ((g->tag == DG_BIND || g->tag == DG_SYMSET) && g->y > max_sym) { max_sym = g->y; }
        if (g->tag == DG_UNBIND && g->a == 0 && g->y > max_sym) { max_sym = g->y; }
        if (g->tag == DG_LEAF && (g->a & 0x40u) == 0 && g->x > max_sym) { max_sym = g->x; }
    }
    r->bodies = (Body*)calloc(bodies + 1u, sizeof(Body));
    r->exprs = (OracleExpr*)calloc(exprs + 1u, sizeof(OracleExpr));
    r->events = (Event*)calloc(events + 16u, sizeof(Event));
    r->builtin_facts = (Fact*)calloc(idents, sizeof(Fact));
    r->tag_initial = (uint32_t*)calloc(idents, 4u);
    Fact* current = (Fact*)calloc(idents, sizeof(Fact));
    uint32_t* current_sym = (uint32_t*)calloc(idents, 4u);
    uint32_t* current_event = (uint32_t*)calloc(idents, 4u);   // the event that last set the name's fact, + 1
    Fact* sym_fact = (Fact*)calloc(max_sym + 2u, sizeof(Fact));
    uint32_t* sym_event = (uint32_t*)calloc(max_sym + 2u, 4u);
    for (uint32_t i = 0; i < r->gen_count; i += 1)
    {
        const Gen* g = r->gen + i;
        if (g->tag == DG_LEAF && (g->a & 0x40u) != 0 && g->x < idents)
        {
            r->builtin_facts[g->x] = (Fact){ .type = T_I32, .kind = FK_BUILTIN, .place = g->x };
        }
    }
    memcpy(current, r->builtin_facts, (size_t)idents * sizeof(Fact));

    Body* body = NULL;            // the body being compiled, or NULL at the file scope
    OracleExpr* expr = NULL;
    uint32_t region_first = 0;    // the first event since the last body's end
    for (uint32_t i = 0; i < r->gen_count; i += 1)
    {
        const Gen* g = r->gen + i;
        switch (g->tag)
        {
            case DG_BODY_BEGIN:
            {
                body = r->bodies + r->body_count;
                *body = (Body){ .begin = g->pos, .sym = g->x, .fn_type = g->y, .mode = g->a, .pre_first = region_first, .pre_count = r->event_count - region_first,
                                .event_first = r->event_count, .expr_first = r->expr_count, .gen_first = i };
                const CType* fn = r->ctypes + (g->y & FT_CIDX_MASK);
                body->ret_type = ft_unqual(fn->inner);
            } break;
            case DG_BODY_END:
            {
                body->end = g->pos;
                body->bailed = g->a;
                body->event_count = r->event_count - body->event_first;
                body->expr_count = r->expr_count - body->expr_first;
                body->gen_last = i;
                qsort(r->events + body->event_first, body->event_count, sizeof(Event), event_by_pos);
                // (The events' places changed: the names' last events are found again when a use corrects one.)
                r->body_count += 1u;
                region_first = r->event_count;
                body = NULL;
            } break;
            case DG_BIND:
            {
                const Fact f = fact_of_bind(g);
                if (g->x < idents)
                {
                    sym_fact[g->y] = f;
                    current[g->x] = f;
                    current_sym[g->x] = g->y;
                    r->events[r->event_count] = (Event){ .pos = g->pos, .ident = g->x, .sym = g->y, .what = DG_BIND, .fact = f };
                    sym_event[g->y] = r->event_count + 1u;
                    current_event[g->x] = r->event_count + 1u;
                    r->event_count += 1u;
                }
            } break;
            case DG_SYMSET:
            {
                Fact f = sym_fact[g->y];
                f.type = g->e[0];
                f.place = g->e[1];
                f.misc = (uint8_t)((f.misc & ~(3u << MISC_FOLD_SH)) | ((g->e[2] & 3u) << MISC_FOLD_SH));
                sym_fact[g->y] = f;
                if (g->x < idents && current_sym[g->x] == g->y)
                {
                    current[g->x] = f;
                    r->events[r->event_count] = (Event){ .pos = g->pos, .ident = g->x, .sym = g->y, .what = DG_SYMSET, .fact = f };
                    sym_event[g->y] = r->event_count + 1u;
                    current_event[g->x] = r->event_count + 1u;
                    r->event_count += 1u;
                }
            } break;
            case DG_UNBIND:
            {
                if (g->x < idents)
                {
                    if (g->a != 0)
                    {
                        r->events[r->event_count++] = (Event){ .pos = g->pos, .ident = g->x, .is_tag = 1u, .what = DG_UNBIND, .fact = { .type = g->y } };
                    }
                    else
                    {
                        const Fact f = g->y != 0 ? sym_fact[g->y] : r->builtin_facts[g->x];
                        current[g->x] = f;
                        current_sym[g->x] = g->y;
                        r->events[r->event_count] = (Event){ .pos = g->pos, .ident = g->x, .sym = g->y, .what = DG_UNBIND, .fact = f };
                        current_event[g->x] = r->event_count + 1u;
                        r->event_count += 1u;
                    }
                }
            } break;
            case DG_TAGBIND:
            {
                if (g->x < idents)
                {
                    r->events[r->event_count++] = (Event){ .pos = g->pos, .ident = g->x, .is_tag = 1u, .what = DG_TAGBIND, .fact = { .type = g->y } };
                }
            } break;
            case DG_LEAF:
            {
                r->leaves += 1u;
                if ((g->a & 0x40u) == 0)
                {
                    const uint32_t ident = r->data[g->pos];
                    const Fact want = fact_of_leaf(g);
                    if (ident < idents && !fact_same(current[ident], want))
                    {
                        const Fact have = current[ident];
                        if (current_sym[ident] != g->x) { r->leaf_binding_mismatch += 1u; }
                        const bool lazy = have.type == want.type && have.kind == want.kind && have.place == want.place && have.extra == want.extra && have.flags == want.flags;
                        r->leaf_fixes_marks += lazy;
                        r->leaf_fixes_other += !lazy;
                        if (!lazy && getenv("REC_FIXES") != NULL)
                        {
                            fprintf(stderr, "fix at %u ident %u sym %u kind %u->%u type %08x->%08x place %u->%u extra %u->%u flags %02x->%02x marks %02x->%02x misc %02x->%02x in-body %d\n", g->pos, ident, g->x,
                                    have.kind, want.kind, have.type, want.type, have.place, want.place, have.extra, want.extra, have.flags, want.flags, have.marks, want.marks, have.misc, want.misc, body != NULL);
                        }
                        // What a use shows of a symbol that its binding didn't say: the marks asked at its first use, and
                        // what the declarations since have changed. The fact is the use's from the body's start on (a
                        // correction the file scope's row would have made where it changed the symbol).
                        sym_fact[g->x] = want;
                        current[ident] = want;
                        current_sym[ident] = g->x;
                        r->events[r->event_count++] = (Event){ .pos = body != NULL ? body->begin : g->pos, .ident = ident, .sym = g->x, .what = 0, .fact = want };
                    }
                }
            } break;
            case DG_EXPR_BEGIN:
            {
                expr = r->exprs + r->expr_count;
                *expr = (OracleExpr){ .start = g->pos, .flags = g->a, .dead = g->b, .first = i };
            } break;
            case DG_EXPR_RESULT:
            {
                if (expr != NULL) { expr->result = i; expr->asked |= g->x; }
            } break;
            case DG_NODE:
            {
                if (expr != NULL) { expr->asked |= g->x; }
            } break;
            case DG_EXPR_END:
            {
                expr->end = g->pos;
                expr->bailed = g->a;
                expr->last = i;
                expr->asked |= g->x;
                if (i + 1u < r->gen_count && r->gen[i + 1u].tag == DG_CTX && r->gen[i + 1u].a >= 1u && r->gen[i + 1u].a <= 3u)
                {
                    expr->context = r->gen[i + 1u].a;
                    expr->context_type = r->gen[i + 1u].x;
                }
                r->expr_tokens += expr->end - expr->start;
                r->expr_count += 1u;
                expr = NULL;
            } break;
            default: break;
        }
    }
    free(current);
    free(current_sym);
    free(current_event);
    free(sym_fact);
    free(sym_event);
    return r->ok != 0;
}

// Whether two types are one: the same bits, or two rows of the same content (a string literal's array is a row of its
// own each time the generator reads one).
static bool type_same(const Recording* r, FType a, FType b)
{
    bool same = a == b;
    if (!same && ((a ^ b) & ~FT_CIDX_MASK) == 0 && ft_is_complex(a) && (a & FT_CIDX_MASK) < r->ctype_count && (b & FT_CIDX_MASK) < r->ctype_count)
    {
        const CType* x = r->ctypes + (a & FT_CIDX_MASK);
        const CType* y = r->ctypes + (b & FT_CIDX_MASK);
        same = x->kind == C_ARRAY && y->kind == C_ARRAY && x->count == y->count && x->size == y->size && x->inner == y->inner;
    }
    return same;
}

#endif
