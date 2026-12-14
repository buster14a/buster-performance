// The body machine's reading, a prototype on a recording (buster#3703's step 2).
//
//   machine check DUMP...        every body of each recording read by the reference path and by the vector passes, and
//                                their expressions, records and values compared with the recording's
//   machine time DUMP ROUNDS     the passes timed over the recording's bodies
#define _GNU_SOURCE
#include "body.h"
#include "check.h"
#include "sweep.h"
#include "twin.h"
#include "vec.h"
#include "sweep_fast.h"

static const char* const refuse_names[R_COUNT] = {
    "taken", "a shape the reader doesn't parse", "a type name past words and stars", "a builtin, va_*, _Generic or offsetof", "a flagged symbol",
    "a library call checked by name or attribute", "a type outside the tables", "a constant the generator looks at itself", "operands the tables question",
    "modifications -Wunsequenced would look at", "a token-shape check", "a limit of the prototype's", "a bit-field's own rules",
};

static void check_print(Check* c, const Machine* m, const char* what, uint32_t pos)
{
    if (c->printed < c->print_limit)
    {
        c->printed += 1u;
        fprintf(stderr, "%s at token %u:", what, pos);
        for (uint32_t p = pos > 4u ? pos - 4u : 0u; p < pos + 12u; p += 1) { fprintf(stderr, " %s%u", p == pos ? "[" : "", m->kinds[p]); if (p == pos) { fprintf(stderr, "]"); } }
        fprintf(stderr, "\n");
    }
}

// The reference path's reading of a body, kept to compare the vector passes' with.
typedef struct Kept Kept;
struct Kept
{
    Node* nodes;
    Expr* exprs;
    Unit* units;
    uint32_t node_count;
    uint32_t expr_count;
    uint32_t unit_count;
};

static void check_vector(Check* c, Machine* m, const Kept* kept)
{
    if (kept->expr_count != m->expr_count || kept->unit_count != m->unit_count)
    {
        c->vector_exprs_differ += 1u;
        check_print(c, m, "the vector walk's expressions or statements differ in number", m->begin);
        if (getenv("CHECK_LISTS") != NULL)
        {
            for (uint32_t e = 0; e < kept->expr_count || e < m->expr_count; e += 1)
            {
                const Expr* a = e < kept->expr_count ? kept->exprs + e : NULL;
                const Expr* x = e < m->expr_count ? m->exprs + e : NULL;
                if (a == NULL || x == NULL || a->start != x->start || a->end != x->end)
                {
                    fprintf(stderr, "  expression %u: reference [%u, %u) context %u, vector [%u, %u) context %u\n", e, a != NULL ? a->start : 0u, a != NULL ? a->end : 0u,
                            a != NULL ? a->context : 0u, x != NULL ? x->start : 0u, x != NULL ? x->end : 0u, x != NULL ? x->context : 0u);
                    const uint32_t from = (a != NULL ? a->start : x->start) - 12u;
                    for (uint32_t p = from; p < from + 40u; p += 1) { fprintf(stderr, " %u", m->kinds[p]); }
                    fprintf(stderr, "\n");
                    break;
                }
            }
        }
        return;
    }
    for (uint32_t u = 0; u < m->unit_count; u += 1)
    {
        if ((kept->units[u].refuse != 0) != (m->units[u].refuse != 0) || kept->units[u].count != m->units[u].count)
        {
            c->vector_units_differ += 1u;
            if (c->printed < c->print_limit) { fprintf(stderr, "refused %u, the reference's %u: ", m->units[u].refuse, kept->units[u].refuse); }
            check_print(c, m, "a statement's refusal differs between the paths", m->units[u].start);
        }
    }
    for (uint32_t e = 0; e < m->expr_count; e += 1)
    {
        const Expr* a = kept->exprs + e;
        const Expr* x = m->exprs + e;
        if (a->start != x->start || a->end != x->end || a->context != x->context || a->target != x->target || a->unit != x->unit)
        {
            c->vector_exprs_differ += 1u;
            check_print(c, m, "an expression differs between the paths", x->start);
            continue;
        }
        if (a->refuse != 0 || x->refuse != 0)
        {
            if ((a->refuse != 0) != (x->refuse != 0)) { c->vector_exprs_differ += 1u; check_print(c, m, "an expression's refusal differs between the paths", x->start); }
            continue;
        }
        if (a->count != x->count)
        {
            c->vector_nodes_differ += 1u;
            if (c->printed < c->print_limit) { fprintf(stderr, "records %u, the reference's %u: ", x->count, a->count); }
            check_print(c, m, "an expression's records differ in number between the paths", x->start);
            continue;
        }
        for (uint32_t i = 0; i < x->count; i += 1)
        {
            const Node* p = kept->nodes + a->first + i;
            const Node* q = m->nodes + x->first + i;
            c->vector_nodes += 1u;
            if (memcmp(p, q, sizeof(Node)) != 0)
            {
                c->vector_nodes_differ += 1u;
                if (c->printed < c->print_limit)
                {
                    fprintf(stderr, "record %u of %u: op %u/%u aux %u/%u left %u/%u left2 %u/%u argc %u/%u refuse %u/%u tok %u/%u type %08x/%08x vk %02x/%02x marks %02x/%02x top %u/%u lasting %02x/%02x place %u/%u imm %lld/%lld: ",
                            i, x->count, q->op, p->op, q->aux, p->aux, q->left, p->left, q->left2, p->left2, q->argc, p->argc, q->refuse, p->refuse, q->tok, p->tok, q->type, p->type,
                            q->vk, p->vk, q->marks, p->marks, q->top, p->top, q->lasting, p->lasting, q->place, p->place, (long long)q->imm, (long long)p->imm);
                }
                check_print(c, m, "a record differs between the paths (vector/reference)", x->start);
                break;
            }
        }
    }
}

// A body read by the reference path (and by the vector passes where V is given), and compared.
static void check_body(Check* c, Machine* m, Vec* v, Kept* kept, const Recording* r, const Body* b)
{
    for (uint32_t e = 0; e < b->pre_count; e += 1) { machine_apply(m, m->all_events + b->pre_first + e); }
    m->begin = b->begin;
    m->end = b->end;
    m->ret_type = b->ret_type;
    m->events = m->all_events + b->event_first;
    m->event_count = b->event_count;
    for (uint32_t e = 0; e < b->expr_count; e += 1)
    {
        const OracleExpr* oe = r->exprs + b->expr_first + e;
        c->oracle_tokens += oe->end - oe->start;
        for (uint32_t bit = 0; bit < 32u; bit += 1) { c->asked_total[bit] += (oe->asked >> bit) & 1u; }
    }
    if (b->end - b->begin + 8u > m->body_cap || b->end - b->begin + 8u > c->cap)
    {
        // A body past the prototype's arrays: its events are applied, and none of its expressions is taken.
        for (uint32_t e = 0; e < b->event_count; e += 1) { machine_apply(m, m->events + e); }
        c->refuse_units[R_LIMIT] += 1u;
        return;
    }
    check_body_begin(c, r, b);
    m->string_types = c->string_types;
    m->string_ends = c->string_ends;
    twin_facts(m);
    twin_walk(m);
    sweep_body(m);
    if (v != NULL)
    {
        memcpy(kept->nodes, m->nodes, (size_t)m->node_count * sizeof(Node));
        memcpy(kept->exprs, m->exprs, (size_t)m->expr_count * sizeof(Expr));
        memcpy(kept->units, m->units, (size_t)m->unit_count * sizeof(Unit));
        kept->node_count = m->node_count;
        kept->expr_count = m->expr_count;
        kept->unit_count = m->unit_count;
        // (Poisoned, so that a record the passes don't write shows.)
        memset(m->nodes, 0xa5, (size_t)(m->node_count + 64u < m->node_cap ? m->node_count + 64u : m->node_cap) * sizeof(Node));
        vec_body(m, v);
        c->vector_fallbacks += (v->flags & VEC_FALLBACK) != 0;
        sweep_body_fast(m, v);
        check_vector(c, m, kept);
    }

    for (uint32_t u = 0; u < m->unit_count; u += 1)
    {
        const Unit* unit = m->units + u;
        c->units += 1u;
        c->units_taken += unit->refuse == 0;
        c->refuse_units[unit->refuse] += 1u;
    }
    for (uint32_t e = 0; e < m->expr_count; e += 1)
    {
        const Expr* x = m->exprs + e;
        const Unit* unit = m->units + x->unit;
        const uint32_t oi = c->expr_at[x->start - b->begin];
        if (oi == 0)
        {
            c->exprs_extra += 1u;
            check_print(c, m, "an expression the generator didn't compile", x->start);
            continue;
        }
        c->expr_at[x->start - b->begin] = 0;
        const OracleExpr* oe = r->exprs + (oi - 1u);
        c->exprs_found += 1u;
        if (oe->end != x->end)
        {
            c->exprs_end_differs += 1u;
            check_print(c, m, "an expression's end differs", x->start);
            continue;
        }
        c->found_tokens += x->end - x->start;
        // The generator's flags: stop_at_comma | discard << 1 | branch << 2 (a do's `while` is a branch on true).
        const uint32_t flags = x->context == CTX_STORE ? 1u : x->context == CTX_DISCARD ? 2u : x->context == CTX_BRANCH ? 4u : 0u;
        if ((oe->flags & 7u) != flags) { c->exprs_flags_differ += 1u; check_print(c, m, "an expression's context differs", x->start); }
        if (unit->refuse != 0)
        {
            c->refuse_tokens[unit->refuse] += x->end - x->start;
            continue;
        }
        c->exprs_taken += 1u;
        c->taken_tokens += x->end - x->start;
        for (uint32_t bit = 0; bit < 32u; bit += 1) { c->asked_in_taken[bit] += (oe->asked >> bit) & 1u; }
        if ((x->context == CTX_STORE || x->context == CTX_RETURN) && oe->context != 0 && oe->context_type != x->target)
        {
            c->types_differ += 1u;
            check_print(c, m, "a store's or a return's target differs", x->start);
        }
        // Each record against the oracle's leaf or operator.
        uint32_t matched = 0;
        for (uint32_t i = 0; i < x->count; i += 1)
        {
            const Node* n = m->nodes + x->first + i;
            const uint32_t at = n->tok - b->begin;
            uint32_t key_at = 0;
            uint32_t key_op = 0;
            const Gen* g = NULL;
            if (n->op == N_IDENT)
            {
                g = c->leaf_at[at] != 0 ? r->gen + c->leaf_at[at] : NULL;
                c->leaves_checked += 1u;
                if (g == NULL || g->val.type != n->type) { c->leaves_differ += 1u; check_print(c, m, "a leaf differs", n->tok); }
            }
            else if (n->op == N_STR || n->op == N_SIZEOF_T || n->op == N_ALIGNOF_T)
            {
                g = c->value_at[at] != 0 ? r->gen + c->value_at[at] : NULL;
                c->leaves_checked += 1u;
                if (g == NULL || !type_same(r, g->val.type, n->type)) { c->leaves_differ += 1u; check_print(c, m, "a value differs", n->tok); }
            }
            else if (check_oracle_key(m, n, &key_at, &key_op))
            {
                const uint32_t gi = check_node_get(c, check_node_key(key_at, key_op));
                c->nodes_checked += 1u;
                if (gi == 0) { c->nodes_missing += 1u; check_print(c, m, "a record the generator has no operator for", n->tok); continue; }
                g = r->gen + gi;
                matched += 1u;
                if (!type_same(r, g->val.type, n->type))
                {
                    c->types_differ += 1u;
                    if (c->printed < c->print_limit) { fprintf(stderr, "type %08x, the generator's %08x, operator %u: ", n->type, g->val.type, n->op); }
                    check_print(c, m, "an operator's type differs", n->tok);
                }
            }
            if (g != NULL && n->op != N_COND && n->op != N_ARG)
            {
                // The value's kind where code is made (no placeholder): a constant and its value, an lvalue, the marks.
                const bool evaluated = g->tag != DG_NODE || (g->b & 0x0fu) == 0;
                if (evaluated && g->tag != DG_VALUE)
                {
                    const bool g_imm = g->val.kind == GV_IMM;
                    const bool n_imm = (n->vk & VK_IMM) != 0;
                    c->imm_checked += 1u;
                    if (g_imm != n_imm)
                    {
                        c->imm_kind_differ += 1u;
                        if (c->printed < c->print_limit) { fprintf(stderr, "constant %d, the generator's %d (kind %u), operator %u: ", n_imm, g_imm, g->val.kind, n->op); }
                        check_print(c, m, "a value's constancy differs", n->tok);
                    }
                    else if (g_imm && g->val.imm != n->imm)
                    {
                        c->imm_differ += 1u;
                        if (c->printed < c->print_limit) { fprintf(stderr, "value %lld, the generator's %lld, operator %u: ", (long long)n->imm, (long long)g->val.imm, n->op); }
                        check_print(c, m, "a constant's value differs", n->tok);
                    }
                    if ((g->val.is_lvalue != 0) != ((n->vk & VK_LVALUE) != 0)) { c->lvalue_differ += 1u; check_print(c, m, "a value's lvalue bit differs", n->tok); }
                    if (g->tag == DG_NODE)
                    {
                        const uint8_t compared = MARK_EFFECT | MARK_UNUSED_RESULT | MARK_NONLITERAL | MARK_SHIFTED;
                        if (((g->val.marks ^ n->marks) & compared) != 0)
                        {
                            c->marks_differ += 1u;
                            if (c->printed < c->print_limit) { fprintf(stderr, "marks %02x, the generator's %02x, operator %u: ", n->marks, g->val.marks, n->op); }
                            check_print(c, m, "a value's marks differ", n->tok);
                        }
                        // (The generator's record is the operator's value before a `)` after it clears its operator.)
                        if (g->val.op != n->top && (n->aux & AUX_PAREN) == 0)
                        {
                            c->top_differ += 1u;
                            if (c->printed < c->print_limit) { fprintf(stderr, "top %u, the generator's %u, operator %u: ", n->top, g->val.op, n->op); }
                            check_print(c, m, "a value's operator differs", n->tok);
                        }
                    }
                }
            }
        }
        // And each of the oracle's operators has its record.
        uint32_t oracle_nodes = 0;
        for (uint32_t i = oe->first; i <= oe->last; i += 1) { oracle_nodes += r->gen[i].tag == DG_NODE; }
        if (oracle_nodes != matched)
        {
            c->nodes_unmatched += oracle_nodes > matched ? oracle_nodes - matched : matched - oracle_nodes;
            check_print(c, m, "an expression's operators differ in number", x->start);
        }
        // The expression's value.
        if (oe->result != 0 && x->count != 0)
        {
            const Gen* g = r->gen + oe->result;
            const Node* root = m->nodes + x->first + x->count - 1u;
            c->results_checked += 1u;
            if (!type_same(r, g->val.type, root->type)) { c->results_differ += 1u; check_print(c, m, "an expression's type differs", x->start); }
        }
    }
    for (uint32_t e = 0; e < b->expr_count; e += 1)
    {
        const OracleExpr* oe = r->exprs + b->expr_first + e;
        if (c->expr_at[oe->start - b->begin] != 0)
        {
            c->exprs_missing += 1u;
            c->expr_at[oe->start - b->begin] = 0;
            // (An expression of a refused statement the walk didn't read is no error: counted with the shapes.)
        }
    }
}

static int run_check(int count, char** dirs, bool vector)
{
    Check total;
    memset(&total, 0, sizeof(total));
    uint64_t bodies = 0;
    uint32_t recordings = 0;
    for (int d = 0; d < count; d += 1)
    {
        Recording r;
        if (!recording_load(&r, dirs[d])) { fprintf(stderr, "%s: no recording of a finished compile\n", dirs[d]); continue; }
        recordings += 1u;
        Machine m;
        machine_init(&m, &r);
        machine_reset(&m);
        Check c;
        check_init(&c, m.body_cap);
        Vec v;
        Kept kept = { 0 };
        if (vector)
        {
            vec_tables();
            vec_init(&v, m.body_cap);
            kept.nodes = (Node*)malloc((size_t)m.node_cap * sizeof(Node));
            kept.exprs = (Expr*)malloc((size_t)m.expr_cap * sizeof(Expr));
            kept.units = (Unit*)malloc((size_t)m.unit_cap * sizeof(Unit));
        }
        for (uint32_t b = 0; b < r.body_count; b += 1) { check_body(&c, &m, vector ? &v : NULL, &kept, &r, r.bodies + b); }
        bodies += r.body_count;
        const uint64_t* from = (const uint64_t*)&c.oracle_tokens;
        uint64_t* to = (uint64_t*)&total.oracle_tokens;
        const size_t words = ((const char*)&c.printed - (const char*)&c.oracle_tokens) / 8u;
        for (size_t i = 0; i < words; i += 1) { to[i] += from[i]; }
        // (A recording's arrays are left to the process's end: a check is one run.)
    }
    const Check* c = &total;
    printf("recordings %u, bodies %llu\n", recordings, (unsigned long long)bodies);
    printf("expression tokens %llu: found with their ends %llu (%.2f%%), in statements taken %llu (%.2f%%)\n", (unsigned long long)c->oracle_tokens,
           (unsigned long long)c->found_tokens, 100.0 * (double)c->found_tokens / (double)c->oracle_tokens, (unsigned long long)c->taken_tokens,
           100.0 * (double)c->taken_tokens / (double)c->oracle_tokens);
    printf("expressions: found %llu, taken %llu; the generator's not found %llu; found and not the generator's %llu; ends differ %llu; contexts differ %llu\n",
           (unsigned long long)c->exprs_found, (unsigned long long)c->exprs_taken, (unsigned long long)c->exprs_missing, (unsigned long long)c->exprs_extra,
           (unsigned long long)c->exprs_end_differs, (unsigned long long)c->exprs_flags_differ);
    printf("statements %llu, taken %llu\n", (unsigned long long)c->units, (unsigned long long)c->units_taken);
    printf("in the taken: operators checked %llu, types differ %llu, without the generator's operator %llu, the generator's without a record %llu\n",
           (unsigned long long)c->nodes_checked, (unsigned long long)c->types_differ, (unsigned long long)c->nodes_missing, (unsigned long long)c->nodes_unmatched);
    printf("in the taken: leaves checked %llu, differ %llu; expressions' values checked %llu, types differ %llu\n", (unsigned long long)c->leaves_checked,
           (unsigned long long)c->leaves_differ, (unsigned long long)c->results_checked, (unsigned long long)c->results_differ);
    printf("in the taken, where code is made: values checked %llu; constancy differs %llu; a constant's value differs %llu; lvalue differs %llu; marks differ %llu; operator differs %llu\n",
           (unsigned long long)c->imm_checked, (unsigned long long)c->imm_kind_differ, (unsigned long long)c->imm_differ, (unsigned long long)c->lvalue_differ,
           (unsigned long long)c->marks_differ, (unsigned long long)c->top_differ);
    printf("refused, by the statement's first reason (statements, expression tokens, share of all expression tokens):\n");
    for (uint32_t i = 1; i < R_COUNT; i += 1)
    {
        if (c->refuse_units[i] != 0)
        {
            printf("  %-48s %7llu %8llu %6.2f%%\n", refuse_names[i], (unsigned long long)c->refuse_units[i], (unsigned long long)c->refuse_tokens[i],
                   100.0 * (double)c->refuse_tokens[i] / (double)c->oracle_tokens);
        }
    }
    printf("the generator's cold checks asked: in all expressions, in the taken\n");
    for (uint32_t bit = 0; bit < 32u; bit += 1)
    {
        if (c->asked_total[bit] != 0) { printf("  check %2u: %7llu %7llu\n", bit, (unsigned long long)c->asked_total[bit], (unsigned long long)c->asked_in_taken[bit]); }
    }
    if (vector)
    {
        printf("the vector passes against the reference path: %llu records compared, %llu expressions with a record that differs, %llu expressions that differ, %llu statements; %llu bodies sent to the reference path\n",
               (unsigned long long)c->vector_nodes, (unsigned long long)c->vector_nodes_differ, (unsigned long long)c->vector_exprs_differ,
               (unsigned long long)c->vector_units_differ, (unsigned long long)c->vector_fallbacks);
    }
    const bool same = c->types_differ == 0 && c->results_differ == 0 && c->leaves_differ == 0 && c->nodes_missing == 0 && c->nodes_unmatched == 0 &&
                      c->exprs_extra == 0 && c->exprs_end_differs == 0 && c->vector_nodes_differ == 0 && c->vector_exprs_differ == 0 && c->vector_units_differ == 0;
    printf("%s\n", same ? "SAME as the recording in every taken expression" : "DIFFERS from the recording");
    return same ? 0 : 1;
}

// --------------------------------------------------------------------------------------------------------------------
// The timing.

#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <x86intrin.h>

#define COUNTERS 3
static int counter_fds[COUNTERS] = { -1, -1, -1 };
static void counters_open(void)
{
    static const uint64_t configs[COUNTERS] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES };
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof(attr));
        attr.type = PERF_TYPE_HARDWARE;
        attr.size = sizeof(attr);
        attr.config = configs[i];
        attr.exclude_kernel = 1;
        attr.exclude_hv = 1;
        counter_fds[i] = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    }
}
static void counters_read(uint64_t* values)
{
    for (uint32_t i = 0; i < COUNTERS; i += 1)
    {
        values[i] = 0;
        if (counter_fds[i] >= 0 && read(counter_fds[i], &values[i], 8) != 8) { values[i] = 0; }
    }
}

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : (x > y ? 1 : 0);
}
static uint64_t median_u64(uint64_t* values, uint32_t count)
{
    qsort(values, count, 8, compare_u64);
    return values[count / 2u];
}

enum { PASS_INDEX, PASS_FACTS, PASS_WALK, PASS_ROLES, PASS_BOUNDS, PASS_EMIT, PASS_FIXUPS, PASS_SWEEP, PASS_COUNT };
static const char* const pass_names[2][PASS_COUNT] = {
    { "the index", "the names' facts", "the statements' walk", "the roles and the keys", "the operators' ends", "the records", "the reference parser's expressions", "the sweep" },
    { "the names' facts", "the statements and the records", "", "", "", "", "", "the sweep" },
};

// The strings' types by token of the unit: what the machine is given of a string literal (its array's type and the
// token after it), from the recording's values.
static void strings_given(const Recording* r, FType** out_types, uint32_t** out_ends)
{
    FType* types = (FType*)calloc((size_t)r->count + 64u, 4u);
    uint32_t* ends = (uint32_t*)calloc((size_t)r->count + 64u, 4u);
    for (uint32_t i = 0; i < r->gen_count; i += 1)
    {
        const Gen* g = r->gen + i;
        if (g->tag == DG_VALUE && g->a == 3u && g->pos < r->count) { types[g->pos] = g->val.type; ends[g->pos] = g->x; }
    }
    *out_types = types;
    *out_ends = ends;
}

// REFERENCE: the reference path (twin.h) in place of the vector passes; SPLIT: the passes' TSC ticks apart (a
// counter's read at each pass's end).
static int run_time(const char* dir, uint32_t rounds, bool split, bool reference, bool sizes)
{
    Recording r;
    if (!recording_load(&r, dir)) { fprintf(stderr, "%s: no recording of a finished compile\n", dir); return 2; }
    Machine m;
    machine_init(&m, &r);
    Vec v;
    vec_tables();
    vec_init(&v, m.body_cap);
    v.split = split;
    FType* string_types = NULL;
    uint32_t* string_ends = NULL;
    strings_given(&r, &string_types, &string_ends);
    counters_open();
    uint64_t* ticks = (uint64_t*)calloc(rounds, 8u);
    uint64_t* counts[COUNTERS];
    uint64_t* pass_ticks[PASS_COUNT];
    for (uint32_t i = 0; i < COUNTERS; i += 1) { counts[i] = (uint64_t*)calloc(rounds, 8u); }
    for (uint32_t i = 0; i < PASS_COUNT; i += 1) { pass_ticks[i] = (uint64_t*)calloc(rounds, 8u); }
    uint64_t taken_tokens = 0, taken_exprs = 0, exprs = 0, nodes = 0, units = 0, units_taken = 0, body_tokens = 0, skipped = 0;
    uint64_t size_ticks[8] = { 0 }, size_tokens[8] = { 0 }, size_bodies[8] = { 0 };
    // (A round more than asked, the last: untimed, for the counts.)
    for (uint32_t round = 0; round <= rounds; round += 1)
    {
        const bool counting = round == rounds;
        machine_reset(&m);
        taken_tokens = taken_exprs = exprs = nodes = units = units_taken = body_tokens = skipped = 0;
        memset(v.ticks, 0, sizeof(v.ticks));
        v.slow_exprs = v.slow_tokens = v.fallbacks = 0;
        uint64_t before[COUNTERS];
        uint64_t after[COUNTERS];
        uint64_t pass[PASS_COUNT] = { 0 };
        counters_read(before);
        const uint64_t t0 = __rdtsc();
        for (uint32_t bi = 0; bi < r.body_count; bi += 1)
        {
            const Body* b = r.bodies + bi;
            for (uint32_t e = 0; e < b->pre_count; e += 1) { machine_apply(&m, m.all_events + b->pre_first + e); }
            m.begin = b->begin;
            m.end = b->end;
            m.ret_type = b->ret_type;
            m.events = m.all_events + b->event_first;
            m.event_count = b->event_count;
            m.string_types = string_types + b->begin;
            m.string_ends = string_ends + b->begin;
            if (b->end - b->begin + 8u > m.body_cap)
            {
                for (uint32_t e = 0; e < b->event_count; e += 1) { machine_apply(&m, m.events + e); }
                skipped += 1u;
                continue;
            }
            const uint64_t body_t0 = sizes ? __rdtsc() : 0u;
            if (reference)
            {
                const uint64_t p0 = split ? __rdtsc() : 0u;
                twin_facts(&m);
                const uint64_t p1 = split ? __rdtsc() : 0u;
                twin_walk(&m);
                const uint64_t p2 = split ? __rdtsc() : 0u;
                sweep_body(&m);
                const uint64_t p3 = split ? __rdtsc() : 0u;
                pass[0] += p1 - p0;
                pass[1] += p2 - p1;
                pass[PASS_SWEEP] += p3 - p2;
            }
            else
            {
                vec_body(&m, &v);
                const uint64_t p2 = split ? __rdtsc() : 0u;
                sweep_body_fast(&m, &v);
                pass[PASS_SWEEP] += (split ? __rdtsc() : 0u) - p2;
            }
            if (sizes)
            {
                const uint32_t tokens = b->end - b->begin;
                const uint32_t bucket = tokens < 32u ? 0u : tokens < 64u ? 1u : tokens < 128u ? 2u : tokens < 256u ? 3u : tokens < 512u ? 4u : tokens < 1024u ? 5u : tokens < 4096u ? 6u : 7u;
                size_ticks[bucket] += __rdtsc() - body_t0;
                size_tokens[bucket] += tokens;
                size_bodies[bucket] += 1u;
            }
            if (!counting) { continue; }
            body_tokens += b->end - b->begin;
            nodes += m.node_count;
            exprs += m.expr_count;
            units += m.unit_count;
            for (uint32_t e = 0; e < m.expr_count; e += 1)
            {
                const uint32_t taken = (uint32_t)(m.units[m.exprs[e].unit].refuse == 0);
                taken_exprs += taken;
                taken_tokens += (m.exprs[e].end - m.exprs[e].start) * taken;
            }
            for (uint32_t u = 0; u < m.unit_count; u += 1) { units_taken += m.units[u].refuse == 0; }
        }
        const uint64_t t1 = __rdtsc();
        counters_read(after);
        if (counting) { break; }
        ticks[round] = t1 - t0;
        for (uint32_t i = 0; i < COUNTERS; i += 1) { counts[i][round] = after[i] - before[i]; }
        if (!reference) { for (uint32_t i = 0; i < PASS_SWEEP; i += 1) { pass[i] = v.ticks[i]; } }
        for (uint32_t i = 0; i < PASS_COUNT; i += 1) { pass_ticks[i][round] = pass[i]; }
    }
    printf("%s\n", reference ? "the reference path: a token at a time" : "the vector passes");
    if (!reference)
    {
        printf("read by the reference parser: %llu expressions (%llu tokens), %llu bodies whole\n", (unsigned long long)v.slow_exprs, (unsigned long long)v.slow_tokens,
               (unsigned long long)v.fallbacks);
    }
    printf("recording %s: %u bodies (%llu tokens; %llu past the prototype's arrays), %llu expression tokens in the generator's compile\n", dir, r.body_count,
           (unsigned long long)body_tokens, (unsigned long long)skipped, (unsigned long long)r.expr_tokens);
    printf("the machine: %llu expressions found, %llu records, %llu statements; taken: %llu statements, %llu expressions, %llu expression tokens (%.2f%%)\n",
           (unsigned long long)exprs, (unsigned long long)nodes, (unsigned long long)units, (unsigned long long)units_taken, (unsigned long long)taken_exprs,
           (unsigned long long)taken_tokens, 100.0 * (double)taken_tokens / (double)r.expr_tokens);
    const uint64_t tsc = median_u64(ticks, rounds);
    const uint64_t cycles = median_u64(counts[0], rounds);
    const uint64_t instructions = median_u64(counts[1], rounds);
    const uint64_t misses = median_u64(counts[2], rounds);
    printf("rounds %u, medians: %llu TSC ticks; %llu cycles, %llu instructions, %llu mispredicted branches\n", rounds, (unsigned long long)tsc,
           (unsigned long long)cycles, (unsigned long long)instructions, (unsigned long long)misses);
    const double unit_cycles = cycles != 0 ? (double)cycles : (double)tsc;
    printf("%s a taken expression token: %.2f; an expression token of the generator's: %.2f; a record: %.2f; a body token: %.2f\n", cycles != 0 ? "cycles" : "TSC ticks",
           unit_cycles / (double)taken_tokens, unit_cycles / (double)r.expr_tokens, unit_cycles / (double)nodes, unit_cycles / (double)body_tokens);
    if (cycles != 0)
    {
        printf("instructions a taken expression token: %.1f; mispredicted branches: %.3f; instructions a cycle: %.2f\n", (double)instructions / (double)taken_tokens,
               (double)misses / (double)taken_tokens, (double)instructions / (double)cycles);
    }
#ifdef SWEEP_STATS
    {
        uint64_t short_total = 0, full_total = 0;
        for (uint32_t op = 0; op < 256u; op += 1) { short_total += sweep_short[op]; full_total += sweep_full_count[op]; }
        printf("the sweep's operators, all rounds: %llu, of which %llu by the full rules (%.2f%%)\n", (unsigned long long)short_total, (unsigned long long)full_total,
               100.0 * (double)full_total / (double)short_total);
        for (uint32_t op = 0; op < 256u; op += 1)
        {
            if (sweep_short[op] + sweep_full_count[op] != 0) { printf("  operator %3u: all %8llu, full %8llu\n", op, (unsigned long long)sweep_short[op], (unsigned long long)sweep_full_count[op]); }
        }
    }
    printf("a level order's census (all rounds): bodies by their operators; operators; groups of one level and class; levels\n");
    for (uint32_t b = 0; b < 8u; b += 1)
    {
        printf("  %s%u operators: %6llu bodies, %8llu operators, %8llu groups (%.2f operators a group), %.1f levels a body\n", b == 7u ? "from " : "under ", b == 7u ? 512u : 8u << b,
               (unsigned long long)census_bodies[b], (unsigned long long)census_ops[b], (unsigned long long)census_groups[b],
               census_groups[b] != 0 ? (double)census_ops[b] / (double)census_groups[b] : 0.0, census_bodies[b] != 0 ? (double)census_levels[b] / (double)census_bodies[b] : 0.0);
    }
    printf("  operators by level:");
    for (uint32_t l = 1; l < 20u; l += 1) { printf(" %llu", (unsigned long long)census_level_hist[l]); }
    printf("\n");
#endif
    if (sizes)
    {
        static const char* const size_names[8] = { "under 32", "under 64", "under 128", "under 256", "under 512", "under 1024", "under 4096", "from 4096" };
        printf("by a body's tokens, all rounds: bodies a round, tokens a round, TSC ticks a round, ticks a body token, ticks a body\n");
        for (uint32_t i = 0; i < 8u; i += 1)
        {
            if (size_bodies[i] == 0) { continue; }
            printf("  %-10s %6llu %8llu %10llu %7.2f %9.0f\n", size_names[i], (unsigned long long)(size_bodies[i] / (rounds + 1u)), (unsigned long long)(size_tokens[i] / (rounds + 1u)),
                   (unsigned long long)(size_ticks[i] / (rounds + 1u)), (double)size_ticks[i] / (double)size_tokens[i], (double)size_ticks[i] / (double)size_bodies[i]);
        }
    }
    if (split)
    {
        for (uint32_t i = 0; i < PASS_COUNT; i += 1)
        {
            const uint64_t p = median_u64(pass_ticks[i], rounds);
            if (pass_names[reference][i][0] == 0) { continue; }
            printf("  %-36s %10llu TSC ticks, %5.1f%%, %.2f a taken expression token\n", pass_names[reference][i], (unsigned long long)p, 100.0 * (double)p / (double)tsc,
                   (double)p / (double)taken_tokens);
        }
    }
    return 0;
}

int main(int argc, char** argv)
{
    int status = 2;
    if (argc >= 3 && strcmp(argv[1], "check") == 0) { status = run_check(argc - 2, argv + 2, true); }
    else if (argc >= 3 && strcmp(argv[1], "check-reference") == 0) { status = run_check(argc - 2, argv + 2, false); }
    else if (argc >= 4 && strcmp(argv[1], "time") == 0)
    {
        bool split = false;
        bool reference = false;
        bool sizes = false;
        for (int i = 4; i < argc; i += 1)
        {
            split = split || strcmp(argv[i], "--split") == 0;
            reference = reference || strcmp(argv[i], "--reference") == 0;
            sizes = sizes || strcmp(argv[i], "--sizes") == 0;
        }
        status = run_time(argv[2], (uint32_t)atoi(argv[3]), split, reference, sizes);
    }
    else { fprintf(stderr, "usage: machine check DUMP... | machine check-reference DUMP... | machine time DUMP ROUNDS [--split] [--sizes] [--reference]\n"); }
    return status;
}
