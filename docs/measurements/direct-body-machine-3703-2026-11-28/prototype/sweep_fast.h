// The sweep as the vector passes' records take it. A body's operators are found by compares of its records' operator
// bytes, 64 a step, into bitmaps (an operator's record; one that modifies a variable; an `&`), and typed in one loop over
// the body, each by the short form of its rule where its operands are plain (a member of a record by its slot, a store
// or an argument whose conversion is none or trivial, a call by its prototype's row, an operator on integers or pointers
// with no constant to fold). An operator whose operands are anything else is typed by the full rule (sweep.h's
// sweep_node), which is the reference path's for every record: the two leave the same record, which `machine check`
// compares. The expressions' contexts are a second loop, over the expressions.
#ifndef BODY_SWEEP_FAST_H
#define BODY_SWEEP_FAST_H

#include "sweep.h"
#include "vec.h"

#ifdef SWEEP_STATS
static uint64_t sweep_short[256];
static uint64_t sweep_full_count[256];
#define SWEEP_COUNT(table, op) ((table)[op] += 1u)
#else
#define SWEEP_COUNT(table, op) ((void)0)
#endif

// A record's value: its type, and its second half in one store.
static inline void node_set(Node* n, FType type, uint32_t vk, uint32_t marks, uint32_t top, uint32_t lasting, uint32_t place)
{
    const uint64_t word = (uint64_t)vk | ((uint64_t)marks << 8) | ((uint64_t)top << 16) | ((uint64_t)lasting << 24) | ((uint64_t)place << 32);
    n->type = type;
    _mm_storeu_si128((__m128i*)(void*)&n->vk, _mm_cvtsi64_si128((long long)word));
}

static inline bool plain_int(FType t) { return (t & FT_SHAPE) == 0 && (t & FT_SCALAR_MASK) - T_BOOL <= T_U64 - T_BOOL; }

// A value condition_quiet takes with no table read: an integer's or a pointer's that is no constant, address or
// conditional of constants; a comparison's.
static inline bool condition_plain(const Node* v)
{
    const FType t = v->type;
    const bool typed = plain_int(t) || (t & FT_PTR_MASK) != 0;
    const bool flags = (v->vk & VK_FLAGS) != 0;
    const bool value = (v->vk & (VK_ADDR | VK_FUNC | VK_IMM)) == 0 && (v->marks & MARK_CONST_ARMS) == 0;
    return typed && (flags || value);
}

// The full rule, and the record's bit where it refuses.
__attribute__((noinline)) static void sweep_full(const Machine* m, Vec* v, Node* nodes, uint32_t i)
{
    sweep_node(m, nodes, i);
    if (nodes[i].refuse != 0) { v->refbits[i >> 6] |= UINT64_C(1) << (i & 63u); }
}

// member_find with the table in the caller's registers.
static inline const MemberSlot* member_slot(const MemberSlot* members, uint32_t mask, uint32_t cidx, uint32_t field)
{
    uint32_t slot = member_hash(cidx, field) & mask;
    const MemberSlot* found = NULL;
    for (;;)
    {
        const MemberSlot* s = members + slot;
        if (s->cidx == cidx && s->field == field) { found = s; break; }
        if (s->cidx == 0) { break; }
        slot = (slot + 1u) & mask;
    }
    return found;
}

#define SHAPE_BITS (FT_PTR_MASK | FT_KIND_MASK)
#define SHAPE_OF(kind, depth) (((uint32_t)(kind) << FT_KIND_SH) | ((uint32_t)(depth) << FT_PTR_SH))

#ifdef SWEEP_STATS
// The census of a level order: an operator's level is one more than its operands' highest; the records of one level and
// one class are independent of each other. Counted: the operators, and the groups (a level's records of one class).
static uint64_t census_ops[8];
static uint64_t census_groups[8];
static uint64_t census_levels[8];
static uint64_t census_bodies[8];
static uint64_t census_level_hist[64];
static uint8_t census_class(uint32_t op)
{
    uint8_t c = 15;
    if (op == N_ARROW) { c = 0; } else if (op == N_DOT) { c = 1; } else if (op == N_SUBSCRIPT) { c = 2; } else if (op == N_CALL) { c = 3; } else if (op == N_ARG) { c = 4; }
    else if (op == N_ASSIGN) { c = 5; } else if (op == N_POSTINC || op == N_POSTDEC || op == N_PREINC || op == N_PREDEC) { c = 6; } else if (op == N_BANG) { c = 7; }
    else if (op == N_DEREF) { c = 8; } else if (op == N_ADDR) { c = 9; } else if (op == N_COND) { c = 10; } else if (op == N_LAND || op == N_LOR) { c = 11; }
    else if (op >= N_LT && op <= N_NE) { c = 12; } else if (op == N_ADD || op == N_SUB || op == N_MUL || op == N_AND || op == N_OR || op == N_XOR) { c = 13; }
    else if (op == N_SHL || op == N_SHR) { c = 14; }
    return c;
}
static void sweep_census(const Machine* m, const Vec* v)
{
    static uint8_t level[70000];
    static uint8_t seen[64 * 16];
    const uint32_t records = v->records;
    uint32_t ops = 0, groups = 0, deepest = 0;
    memset(seen, 0, sizeof(seen));
    for (uint32_t i = 0; i < records; i += 1)
    {
        const Node* n = m->nodes + i;
        const uint32_t op = v->rop[i] & 0x7fu;
        level[i] = 0;
        if (op <= N_ALIGNOF_T || ((v->opbits[i >> 6] >> (i & 63u)) & 1u) == 0) { continue; }
        uint32_t l = level[i - 1u];
        if (n->left != 0 && level[i - n->left] > l) { l = level[i - n->left]; }
        if (n->left2 != 0 && level[i - n->left2] > l) { l = level[i - n->left2]; }
        l = l + 1u > 63u ? 63u : l + 1u;
        level[i] = (uint8_t)l;
        ops += 1u;
        deepest = l > deepest ? l : deepest;
        census_level_hist[l] += 1u;
        if (seen[l * 16u + census_class(op)] == 0) { seen[l * 16u + census_class(op)] = 1; groups += 1u; }
    }
    const uint32_t bucket = ops < 8u ? 0u : ops < 16u ? 1u : ops < 32u ? 2u : ops < 64u ? 3u : ops < 128u ? 4u : ops < 256u ? 5u : ops < 512u ? 6u : 7u;
    census_ops[bucket] += ops;
    census_groups[bucket] += groups;
    census_levels[bucket] += deepest;
    census_bodies[bucket] += 1u;
}
#endif

// The members' chains on names (`p->a.b->c`): each record is a member of the record before it, which is a leaf's or a
// member's of the same kind of chain, so the chains' records are a bitmap (the runs of member records that start after
// a leaf: an add's carry through each run) and are typed in one loop with no dispatch, before every other operator.
PASS_NOINLINE static void sweep_members(const Machine* m, Vec* v)
{
    const uint32_t* const data = m->data;
    Node* const nodes = m->nodes;
    const uint8_t* const rop = v->rop;
    const MemberSlot* const members = m->members;
    const uint32_t member_mask = m->member_mask;
    uint64_t* const opbits = v->opbits;
    const uint64_t* const membits = v->membits;
    const uint64_t* const leafbits = v->leafbits;
    const uint32_t words = (v->records + 63u) / 64u;
    unsigned char carry = 0;
    uint64_t leaf_before = 0;
    for (uint32_t w = 0; w < words; w += 1)
    {
        const uint64_t chain = membits[w];
        const uint64_t leaves = leafbits[w];
        const uint64_t starts = ((leaves << 1) | leaf_before) & chain;
        unsigned long long sum = 0;
        carry = _addcarry_u64(carry, chain, starts, &sum);
        uint64_t bits = ((uint64_t)sum ^ chain) & chain;
        leaf_before = leaves >> 63;
        opbits[w] &= ~bits;
        while (bits != 0)
        {
            const uint32_t i = w * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + i;
            const Node* r = n - 1;
            const FType t = r->type;
            const uint32_t arrow = (uint32_t)(rop[i] == N_ARROW);
            const uint32_t shape = (t & SHAPE_BITS) - (arrow << FT_PTR_SH);
            const MemberSlot* slot = member_slot(members, member_mask, t & FT_CIDX_MASK, data[n->tok + 1u]);
            bits &= bits - 1u;
            SWEEP_COUNT(sweep_short, rop[i]);
            if ((shape == SHAPE_OF(C_STRUCT, 0) || shape == SHAPE_OF(C_UNION, 0)) && slot != NULL)
            {
                // `->`: an lvalue. `.`: a member of an object is the object's kind of value, with its marks.
                const uint32_t offset = slot->offset;
                const uint32_t bitfield = (offset >> 24) & 1u;
                const uint32_t keep = arrow - 1u;
                const uint32_t paren = (uint32_t)((n->aux & AUX_PAREN) != 0) - 1u;
                const uint32_t vk = (arrow * VK_LVALUE) | (r->vk & (VK_LVALUE | VK_OBJECT) & keep) | bitfield * (VK_BITFIELD | VK_LVALUE);
                const uint32_t lasting = (r->lasting & (uint32_t)(uint8_t)~LAST_ENUMERATOR & keep) | ((offset >> 23) & LAST_UNALIGNED);
                node_set(n, slot->type, vk, r->marks & keep, r->top & keep & paren, lasting, offset);
            }
            else
            {
                SWEEP_COUNT(sweep_full_count, rop[i]);
                sweep_full(m, v, nodes, i);
            }
        }
    }
}

// A body's other operator records, in their order.
PASS_NOINLINE static void sweep_records(const Machine* m, Vec* v)
{
    const CType* const ct = m->ctypes;
    const uint32_t* const data = m->data;
    const uint8_t* const kinds = m->kinds;
    Node* const nodes = m->nodes;
    const uint8_t* const rop = v->rop;
    const MemberSlot* const members = m->members;
    const uint32_t member_mask = m->member_mask;
    const FType* const param_types = m->param_types;
    const uint64_t* const opbits = v->opbits;
    const uint32_t words = (v->records + 63u) / 64u;
    for (uint32_t w = 0; w < words; w += 1)
    {
        uint64_t bits = opbits[w];
        while (bits != 0)
        {
            const uint32_t i = w * 64u + (uint32_t)__builtin_ctzll(bits);
            Node* n = nodes + i;
            const Node* r = n - 1;
            const uint32_t op = rop[i];
            bits &= bits - 1u;
            SWEEP_COUNT(sweep_short, op);
            switch (op)
            {
                case N_ARROW:
                {
                    const FType t = r->type;
                    const uint32_t shape = t & SHAPE_BITS;
                    if (shape == SHAPE_OF(C_STRUCT, 1) || shape == SHAPE_OF(C_UNION, 1))
                    {
                        const MemberSlot* slot = member_slot(members, member_mask, t & FT_CIDX_MASK, data[n->tok + 1u]);
                        if (slot != NULL)
                        {
                            const uint32_t offset = slot->offset;
                            node_set(n, slot->type, VK_LVALUE | ((offset >> 21) & VK_BITFIELD), 0, 0, (offset >> 23) & LAST_UNALIGNED, offset);
                            continue;
                        }
                    }
                } break;
                case N_DOT:
                {
                    const FType t = r->type;
                    const uint32_t shape = t & SHAPE_BITS;
                    if (shape == SHAPE_OF(C_STRUCT, 0) || shape == SHAPE_OF(C_UNION, 0))
                    {
                        const MemberSlot* slot = member_slot(members, member_mask, t & FT_CIDX_MASK, data[n->tok + 1u]);
                        if (slot != NULL)
                        {
                            // A member of an object is the object's kind of value, with its marks.
                            const uint32_t offset = slot->offset;
                            const uint32_t bitfield = (offset >> 24) & 1u;
                            const uint32_t vk = (r->vk & (VK_LVALUE | VK_OBJECT)) | bitfield * (VK_BITFIELD | VK_LVALUE);
                            const uint32_t top = (n->aux & AUX_PAREN) != 0 ? 0u : r->top;
                            const uint32_t lasting = (r->lasting & (uint32_t)(uint8_t)~LAST_ENUMERATOR) | ((offset >> 23) & LAST_UNALIGNED);
                            node_set(n, slot->type, vk, r->marks, top, lasting, offset);
                            continue;
                        }
                    }
                } break;
                case N_SUBSCRIPT:
                {
                    const Node* base = n - n->left;
                    const FType base_t = base->type;
                    if (plain_int(r->type))
                    {
                        const bool array = ft_is_array(base_t);
                        const FType pointer = array ? ft_make_ptr(ct[base_t & FT_CIDX_MASK].inner) : base_t;
                        if (pointer != FT_NONE && (pointer & FT_PTR_MASK) != 0)
                        {
                            const FType elem = ft_deref(ct, pointer);
                            bool ok = !ft_incomplete(ct, elem) && !ft_is_void(elem);
                            uint32_t vk = VK_LVALUE;
                            if ((r->vk & VK_IMM) != 0 && array)
                            {
                                const CType* row = ct + (base_t & FT_CIDX_MASK);
                                ok = ok && !(row->complete != 0 && (uint64_t)r->imm >= (uint64_t)row->count);
                                vk |= base->vk & VK_OBJECT;
                            }
                            if (ok) { node_set(n, elem, vk, 0, 0, 0, 0); continue; }
                        }
                    }
                } break;
                case N_CALL:
                {
                    const Node* callee = n - n->left;
                    const FType ft = callee->type;
                    const uint32_t shape = ft & SHAPE_BITS;
                    if (shape == SHAPE_OF(C_FUNC, 0) || shape == SHAPE_OF(C_FUNC, 1))
                    {
                        const CType* fn = ct + (ft & FT_CIDX_MASK);
                        const FType ret_t = ft_unqual(fn->inner);
                        const uint32_t argc = n->argc;
                        const bool count_ok = fn->is_oldstyle != 0 ? argc == 0 : (fn->is_variadic != 0 ? argc >= fn->count : argc == fn->count);
                        if (count_ok && !ft_is_unsupported(ret_t) && (callee->marks & MARK_NONNULL) == 0 && !ft_is_record(ret_t))
                        {
                            node_set(n, ret_t, 0, (callee->marks & MARK_UNUSED_RESULT) | ((callee->marks & MARK_PURE) == 0 ? MARK_EFFECT : 0u), 0, 0, 0);
                            continue;
                        }
                    }
                } break;
                case N_ARG:
                {
                    const Node* callee = n - n->left;
                    const FType ft = callee->type;
                    const uint32_t shape = ft & SHAPE_BITS;
                    if (shape == SHAPE_OF(C_FUNC, 0) || shape == SHAPE_OF(C_FUNC, 1))
                    {
                        const CType* fn = ct + (ft & FT_CIDX_MASK);
                        const uint32_t index = n->argc;
                        bool ok = index != 255u;
                        if (index < fn->count)
                        {
                            const FType pt = ft_unqual(param_types[fn->start + index]);
                            ok = ok && !ft_is_unsupported(pt) && !ft_is_unsupported(r->type) && (conversion_plain(pt, r) || conversion_check(m, pt, r) == 0);
                        }
                        else { ok = ok && !ft_is_void(r->type) && !ft_is_unsupported(r->type) && !ft_is_i128(r->type); }
                        if (ok)
                        {
                            // The argument's value is its expression's: its type, and the record's second half.
                            n->type = r->type;
                            _mm_storeu_si128((__m128i*)(void*)&n->vk, _mm_loadu_si128((const __m128i*)(const void*)&r->vk));
                            continue;
                        }
                    }
                } break;
                case N_ASSIGN:
                {
                    const Node* lhs = n - n->left;
                    const FType lt = lhs->type;
                    if ((lhs->vk & (VK_LVALUE | VK_BITFIELD)) == VK_LVALUE && (lt & FT_CONST) == 0 && (lt & FT_SHAPE) != FT_COMPLEX && !ft_is_unsupported(lt) &&
                        !ft_is_unsupported(r->type) && !ft_is_i128(lt) && (conversion_plain(lt, r) || conversion_check(m, lt, r) == 0))
                    {
                        node_set(n, ft_unqual(lt), 0, MARK_EFFECT, (n->aux & AUX_PAREN) != 0 ? 0u : K_ASSIGN, 0, 0);
                        continue;
                    }
                } break;
                case N_POSTINC:
                case N_POSTDEC:
                case N_PREINC:
                case N_PREDEC:
                {
                    const FType t = ft_unqual(r->type);
                    if ((r->vk & (VK_LVALUE | VK_BITFIELD)) == VK_LVALUE && (r->type & FT_CONST) == 0)
                    {
                        bool ok = plain_int(t);
                        if (!ok && (t & FT_PTR_MASK) != 0) { ok = !ft_incomplete(ct, ft_deref(ct, t)); }
                        if (ok) { node_set(n, t, 0, MARK_EFFECT, 0, 0, 0); continue; }
                    }
                } break;
                case N_BANG:
                {
                    if (condition_plain(r))
                    {
                        node_set(n, T_I32, VK_FLAGS, (r->vk & VK_FLAGS) != 0 ? MARK_NONLITERAL : 0u, (n->aux & AUX_PAREN) != 0 ? 0u : K_BANG, 0, 0);
                        continue;
                    }
                } break;
                case N_DEREF:
                {
                    const FType pt = r->type;
                    if ((pt & FT_PTR_MASK) != 0 && (r->vk & VK_IMM) == 0)
                    {
                        const FType elem = ft_deref(ct, pt);
                        if (!ft_is_void(elem) && !ft_is_func(elem)) { node_set(n, elem, VK_LVALUE, 0, 0, 0, 0); continue; }
                    }
                } break;
                case N_ADDR:
                {
                    const FType pt = ft_make_ptr(r->type);
                    if ((r->vk & VK_BITFIELD) == 0 && (r->lasting & LAST_UNALIGNED) == 0 && (r->marks & MARK_REGISTER) == 0 && pt != FT_NONE)
                    {
                        const bool object = (r->vk & (VK_OBJECT | VK_FUNC)) != 0;
                        node_set(n, pt, object ? VK_ADDR : 0u, object ? MARK_NONLITERAL : 0u, 0, 0, 0);
                        continue;
                    }
                } break;
                case N_COND:
                {
                    if (condition_plain(r))
                    {
                        n->type = r->type;
                        _mm_storeu_si128((__m128i*)(void*)&n->vk, _mm_set_epi64x(r->imm, (long long)(uint64_t)r->vk));
                        continue;
                    }
                } break;
                case N_LAND:
                case N_LOR:
                {
                    const Node* lhs = n - n->left;
                    if (condition_plain(lhs) && condition_plain(r) && ((lhs->vk | r->vk) & VK_IMM) == 0)
                    {
                        node_set(n, T_I32, 0, r->marks & MARK_EFFECT, 0, 0, 0);
                        continue;
                    }
                } break;
                case N_ADD:
                case N_SUB:
                case N_MUL:
                case N_AND:
                case N_OR:
                case N_XOR:
                case N_SHL:
                case N_SHR:
                case N_LT:
                case N_LE:
                case N_GT:
                case N_GE:
                case N_EQ:
                case N_NE:
                {
                    const Node* lhs = n - n->left;
                    const uint32_t tok = kinds[n->tok];
                    const uint32_t lclass = precedence_class[lhs->top & 127u];
                    const uint32_t rclass = precedence_class[r->top & 127u];
                    const bool precedence = (((lclass | rclass) & precedence_any[tok & 127u]) | (lclass & precedence_left[tok & 127u])) != 0;
                    const bool literal_sum = op == N_ADD && (lhs->top == K_STR_LIT || lhs->top == K_CHAR_LIT || r->top == K_STR_LIT || r->top == K_CHAR_LIT);
                    const uint32_t vks = (uint32_t)lhs->vk | r->vk;
                    const bool l_imm = (lhs->vk & VK_IMM) != 0;
                    const bool r_imm = (r->vk & VK_IMM) != 0;
                    const FType lt = lhs->type;
                    const FType rt = r->type;
                    const uint32_t top = (n->aux & AUX_PAREN) != 0 ? 0u : tok;
                    const bool comparison = node_is_comparison(op);
                    const bool same_place = (lhs->vk & r->vk & VK_LVALUE) != 0 && lt == rt && ((lhs->vk ^ r->vk) & VK_OBJECT) == 0 && lhs->place == r->place;
                    if (precedence || literal_sum || (vks & (VK_BITFIELD | VK_FIMM | VK_ADDR | VK_FUNC)) != 0 || ((lhs->lasting | r->lasting) & LAST_STRING) != 0 || (l_imm && r_imm)) { break; }
                    if (plain_int(lt) && plain_int(rt))
                    {
                        if (comparison)
                        {
                            // A constant against a narrower operand's range.
                            static const int32_t range_lo[8] = { 0, 0, -128, 0, -32768, 0, 0, 0 };
                            static const int32_t range_hi[8] = { 0, 1, 127, 255, 32767, 65535, 0, 0 };
                            const Node* constant = l_imm ? lhs : r;
                            const Node* other = l_imm ? r : lhs;
                            const uint32_t kind = other->type & FT_SCALAR_MASK;
                            const bool flags = (other->vk & VK_FLAGS) != 0;
                            const bool narrow = flags || kind <= T_U16;
                            const int64_t lo = flags ? 0 : range_lo[kind & 7u];
                            const int64_t hi = flags ? 1 : range_hi[kind & 7u];
                            const bool out = (l_imm || r_imm) && narrow && (constant->imm < lo || constant->imm > hi);
                            if (!out && !same_place) { node_set(n, T_I32, VK_FLAGS, MARK_NONLITERAL, top, 0, 0); continue; }
                        }
                        else if (op == N_SHL || op == N_SHR)
                        {
                            const FType res_t = ft_promote(ct, lt);
                            const uint64_t width = (res_t & FT_SCALAR_MASK) >= T_I64 ? 64u : 32u;
                            if (!l_imm && !(r_imm && (uint64_t)r->imm >= width)) { node_set(n, res_t, 0, MARK_NONLITERAL, top, 0, 0); continue; }
                        }
                        else
                        {
                            node_set(n, ft_usual(ct, lt, rt), 0, MARK_NONLITERAL, top, 0, 0);
                            continue;
                        }
                    }
                    else if ((lt & FT_PTR_MASK) != 0)
                    {
                        if (comparison)
                        {
                            const bool equality = op == N_EQ || op == N_NE;
                            const bool null = equality && plain_int(rt) && r_imm && r->imm == 0 && (r->marks & MARK_NONLITERAL) == 0;
                            const bool sums = !equality && (lhs->top == K_PLUS || r->top == K_PLUS);
                            const bool pair = lt == rt && !l_imm && !r_imm && !same_place && !sums;
                            if (null || pair) { node_set(n, T_I32, VK_FLAGS, MARK_NONLITERAL, top, 0, 0); continue; }
                        }
                        else if ((op == N_ADD || op == N_SUB) && plain_int(rt))
                        {
                            if (!ft_incomplete(ct, ft_deref(ct, lt))) { node_set(n, ft_unqual(lt), 0, MARK_NONLITERAL, top, 0, 0); continue; }
                        }
                    }
                } break;
                default: break;
            }
            SWEEP_COUNT(sweep_full_count, op);
            sweep_full(m, v, nodes, i);
        }
    }
}

// The bits [FIRST, FIRST + COUNT) of a bitmap, COUNT 64 or fewer.
static inline uint64_t bits_range(const uint64_t* bits, uint32_t first, uint32_t count)
{
    const uint32_t word = first >> 6;
    const uint32_t shift = first & 63u;
    const uint64_t window = (bits[word] >> shift) | ((bits[word + 1u] << 1) << (63u - shift));
    return count >= 64u ? window : _bzhi_u64(window, count);
}

__attribute__((noinline)) static void track_scan(const Machine* m, const Node* nodes, uint32_t count, SweepTrack* track)
{
    for (uint32_t i = 0; i < count; i += 1) { track_node(m, track, nodes + i, i + 1u == count); }
}

// An expression's context: refused where one of its records is; the modifications' and an address's exact looks where
// its operators' bits say there may be something to see.
static inline void sweep_expr_context(Machine* m, const Vec* v, Expr* x)
{
    const Node* nodes = m->nodes + x->first;
    const uint32_t first = x->first;
    const uint32_t count = x->count;
    uint8_t why = 0;
    if (count == 0) { return; }
    if (count <= 64u)
    {
        const uint64_t refused = bits_range(v->refbits, first, count);
        const uint64_t mods = bits_range(v->modbits, first, count);
        if (refused != 0) { why = nodes[__builtin_ctzll(refused)].refuse; }
        else
        {
            // One modification that is the expression's last operator is quiet, whatever it modifies.
            const bool plain = mods == 0 || mods == UINT64_C(1) << (count - 1u);
            const bool addresses = x->context == CTX_RETURN && bits_range(v->addrbits, first, count) != 0;
            SweepTrack track = { 0 };
            if (!plain || addresses) { track_scan(m, nodes, count, &track); }
            if (!plain && sequence_questioned(m, x, &track)) { why = R_SEQUENCE; }
            if (why == 0) { why = context_check(m, x, nodes + count - 1u, track.address); }
        }
    }
    else
    {
        SweepTrack track = { 0 };
        for (uint32_t i = 0; i < count && why == 0; i += 1) { why = nodes[i].refuse; }
        track_scan(m, nodes, count, &track);
        why = sweep_context(m, x, nodes, why, &track);
    }
    x->refuse = why;
}

// A body's expressions: the vector passes' records by the short rules, the reference parser's by the full ones.
PASS_NOINLINE static void sweep_body_fast(Machine* m, Vec* v)
{
    if ((v->flags & VEC_FALLBACK) != 0) { sweep_body(m); return; }
    const uint32_t records = v->records;
    const uint32_t words = (records + 63u) / 64u;
    const __m512i low7 = _mm512_set1_epi8(0x7f);
    for (uint32_t w = 0; w < words; w += 1)
    {
        const __m512i ops = _mm512_loadu_si512(v->rop + (size_t)w * 64u);
        const __m512i code = _mm512_and_si512(ops, low7);
        const uint64_t valid = w + 1u < words || (records & 63u) == 0 ? ~UINT64_C(0) : _bzhi_u64(~UINT64_C(0), records & 63u);
        v->opbits[w] = _mm512_cmpgt_epu8_mask(ops, _mm512_set1_epi8((char)N_ALIGNOF_T)) & valid;
        v->modbits[w] = (_mm512_cmple_epu8_mask(_mm512_sub_epi8(code, _mm512_set1_epi8((char)N_POSTINC)), _mm512_set1_epi8(1)) |
                         _mm512_cmple_epu8_mask(_mm512_sub_epi8(code, _mm512_set1_epi8((char)N_PREINC)), _mm512_set1_epi8(1)) |
                         _mm512_cmple_epu8_mask(_mm512_sub_epi8(code, _mm512_set1_epi8((char)N_ASSIGN)), _mm512_set1_epi8((char)(N_SHR_ASSIGN - N_ASSIGN)))) & valid;
        v->addrbits[w] = _mm512_cmpeq_epi8_mask(code, _mm512_set1_epi8((char)N_ADDR)) & valid;
        v->membits[w] = _mm512_cmple_epu8_mask(_mm512_sub_epi8(ops, _mm512_set1_epi8((char)N_DOT)), _mm512_set1_epi8(1)) & valid;
        v->leafbits[w] = ~v->opbits[w] & valid;
        v->refbits[w] = 0;
    }
    v->opbits[words] = 0;
    v->modbits[words] = 0;
    v->addrbits[words] = 0;
    v->refbits[words] = 0;
    // (The records of an expression the reference parser read again are no one's.)
    for (uint32_t d = 0; d < v->dead_count; d += 1)
    {
        const uint32_t first = v->dead[d * 2u];
        const uint32_t end = first + v->dead[d * 2u + 1u];
        for (uint32_t i = first; i < end; i += 1)
        {
            v->opbits[i >> 6] &= ~(UINT64_C(1) << (i & 63u));
            v->membits[i >> 6] &= ~(UINT64_C(1) << (i & 63u));
        }
    }
    sweep_members(m, v);
#ifdef SWEEP_STATS
    sweep_census(m, v);
#endif
    sweep_records(m, v);
    for (uint32_t e = 0; e < m->expr_count; e += 1)
    {
        Expr* x = m->exprs + e;
        if (x->refuse == 0)
        {
            if (x->first < records) { sweep_expr_context(m, v, x); }
            else { sweep_expr(m, x); }
        }
        if (x->refuse != 0 && m->units[x->unit].refuse == 0) { m->units[x->unit].refuse = x->refuse; }
    }
}

#endif
