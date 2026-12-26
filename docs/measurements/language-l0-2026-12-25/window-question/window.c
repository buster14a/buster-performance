// A register experiment for the question in Buster #6435. See README.md for
// the input contract. No lexer, scalar parser, statement driver or emitter.
// Bits and bytes are in source order. Position zero is the low bit.

#include <immintrin.h>
#include <stdint.h>

#ifndef BUSTER_NEAREST
#define BUSTER_NEAREST 0
#endif

typedef __m512i Bytes;
typedef uint64_t Mask;

enum Kind
{
    Pad,
    Name,
    Literal,
    Open,
    Close,
    End,
    Expect,
    And,
    Or,
    Equal,
    Less,
    Add,
    Sub,
    BitOr,
    Mul,
    Div,
    BitAnd
};

enum Type
{
    U8,
    S8,
    U32,
    S32,
    Bool
};

typedef struct Input Input;
struct Input
{
    Bytes kind;
    Bytes index;
    Bytes key;
    Mask atoms;
    Mask ops;
    Mask ends;
};

typedef struct Tree Tree;
struct Tree
{
    Bytes left;
    Bytes right;
    Bytes parent;
};

typedef struct Output Output;
struct Output
{
    Tree tree;
    Bytes type;
    Mask syntax;
    Mask conflict;
    Mask illegal;
};

static Bytes lanes(void)
{
    return _mm512_set_epi64(0x3f3e3d3c3b3a3938, 0x3736353433323130, 0x2f2e2d2c2b2a2928, 0x2726252423222120,
                            0x1f1e1d1c1b1a1918, 0x1716151413121110, 0x0f0e0d0c0b0a0908, 0x0706050403020100);
}

static Bytes splat(uint8_t n)
{
    return _mm512_set1_epi8((char)n);
}

static Mask is(Bytes v, uint8_t n)
{
    return _mm512_cmpeq_epi8_mask(v, splat(n));
}

static Bytes at(Bytes v, Bytes indices)
{
    return _mm512_permutexvar_epi8(indices, v);
}

// A transfer is legal when both masks have the same population. Its kth
// source and kth destination pair up even if the two streams interleave.
static Bytes route(Bytes base, Mask dst, Bytes v, Mask src)
{
    return _mm512_mask_expand_epi8(base, dst, _mm512_maskz_compress_epi8(src, v));
}

// Each property is padded to 1, 2 or 4 readable pages of 64 bytes. All 256
// indices work. The caller checks the logical size separately.
static Bytes lookup(const uint8_t *table, unsigned size, Bytes index)
{
    Bytes a = _mm512_loadu_si512(table);
    Bytes value;
    if (size <= 64)
    {
        value = at(a, index);
    }
    else
    {
        value = _mm512_permutex2var_epi8(a, index, _mm512_loadu_si512(table + 64));
        if (size > 128)
        {
            Bytes b = _mm512_loadu_si512(table + 128);
            Bytes high = _mm512_permutex2var_epi8(b, index, _mm512_loadu_si512(table + 192));
            value = _mm512_mask_mov_epi8(value, _mm512_movepi8_mask(index), high);
        }
    }
    return value;
}

static Bytes prefix_step(Bytes v, unsigned distance)
{
    Bytes earlier = at(v, _mm512_sub_epi8(lanes(), splat(distance)));
    return _mm512_mask_add_epi8(v, UINT64_MAX << distance, v, earlier);
}

// A whole number of nonempty expressions, each ending in End or Expect.
// Grouping parentheses are transparent. Every valid window has depth <= 31.
// The first underflow or depth 32 sets the sign bit in the scaled prefix.
static Mask prepare(Input *in, const uint8_t *kind, const uint8_t *index, unsigned count)
{
    static const uint8_t binding[64] =
    {
        [And] = 1,
        [Or] = 1,
        [Equal] = 2,
        [Less] = 2,
        [Add] = 3,
        [Sub] = 3,
        [BitOr] = 3,
        [Mul] = 4,
        [Div] = 4,
        [BitAnd] = 4
    };
    Mask used = UINT64_MAX >> (64 - count);
    Bytes k = _mm512_maskz_loadu_epi8(used, kind);
    Bytes ix = _mm512_maskz_loadu_epi8(used, index);
    Mask atoms = is(k, Name) | is(k, Literal);
    Mask ends = is(k, End) | is(k, Expect);
    Mask open = is(k, Open);
    Mask close = is(k, Close);
    Mask ops = _mm512_cmpge_epu8_mask(k, splat(And)) & _mm512_cmple_epu8_mask(k, splat(BitAnd));
    Mask need_atom = 1 | ((ends | open | ops) << 1);
    Mask bad = used & ((need_atom ^ (atoms | open)) | ~(atoms | ends | open | close | ops));
    bad |= (UINT64_C(1) << (count - 1)) & ~ends;

    Bytes depth = _mm512_maskz_mov_epi8(open, splat(4));
    depth = _mm512_mask_mov_epi8(depth, close, splat(-4));
    depth = prefix_step(depth, 1);
    depth = prefix_step(depth, 2);
    depth = prefix_step(depth, 4);
    depth = prefix_step(depth, 8);
    depth = prefix_step(depth, 16);
    depth = prefix_step(depth, 32);
    bad |= _mm512_movepi8_mask(depth) | (ends & ~is(depth, 0));
    Bytes priority = at(_mm512_loadu_si512(binding), k);
    in->kind = k;
    in->index = ix;
    in->key = _mm512_maskz_add_epi8(ops, depth, priority);
    in->atoms = atoms;
    in->ops = ops;
    in->ends = ends;
    return bad;
}

// Each expression is an alternating list of live values and operators.
// A larger key binds tighter. A tied run can reduce its entire ready prefix.
// A stronger operator to its left blocks the WHOLE run. Subtraction borrows
// across non-head bits until the next unblocked head, including across holes.
static Mask ready_ops(const Input *in, Mask pending)
{
    Mask m = pending | in->ends;
    Mask tail = m & (m - 1);
    Bytes prev = _mm512_maskz_expand_epi8(tail, _mm512_maskz_compress_epi8(m, in->key));
    Bytes next = _mm512_maskz_expand_epi8(m, _mm512_maskz_compress_epi8(tail, in->key));
    Mask heads = m & _mm512_cmpneq_epi8_mask(prev, in->key);
    Mask blocked = pending & _mm512_cmpgt_epu8_mask(prev, in->key);
    Mask wait = blocked | (((heads ^ blocked) - blocked) & ~heads);
    return pending & ~wait & _mm512_cmpge_epu8_mask(in->key, next);
}

static Tree fold(const Input *in)
{
    Bytes id = lanes();
    Tree t =
    {
        .left = id,
        .right = id,
        .parent = id
    };
    Mask pending = in->ops;
    Mask live = pending | in->atoms;
    while (pending)
    {
        Mask ops = ready_ops(in, pending);
        Mask r = _pext_u64(ops, live);
        Mask right = _pdep_u64(r << 1, live);
        Mask first = (r >> 1) & ~(r << 1);
        Mask interior = r & (r >> 2);
        Mask left = _pdep_u64(first | interior, live);
        t.left = route(t.left, ops, id, left);
        t.right = route(t.right, ops, id, right);
        Bytes parents = _mm512_maskz_compress_epi8(ops, id);
        t.parent = _mm512_mask_expand_epi8(t.parent, left, parents);
        t.parent = _mm512_mask_expand_epi8(t.parent, right, parents);
        live &= ~(left | right);
        pending &= ~ops;
    }
    return t;
}

#include "nearest.c"

// Thread one preorder cycle per type equality component. A comparison's
// operands form their own joint cycle. A split has two independent inputs.
// A guard attaches just its right input to the result.
static Bytes successors(Tree t, Mask ops, Mask cmp, Mask split, Mask guard)
{
    Bytes id = lanes();
    Bytes p = t.parent;
    Mask from_right = _mm512_cmpgt_epu8_mask(id, p);
    Mask root = _mm512_cmpeq_epi8_mask(id, p);
    Mask at_cut = _mm512_movepi8_mask(at(_mm512_movm_epi8(cmp | split), p));
    if (split | guard)
    {
        root |= _mm512_movepi8_mask(at(_mm512_movm_epi8(split | guard), p));
    }
    Bytes after = _mm512_mask_blend_epi8(from_right, at(t.right, p), at(t.left, p));
    after = _mm512_mask_mov_epi8(after, root, id);
    Bytes top = _mm512_mask_mov_epi8(id, from_right & ~at_cut, p);
    // At most 31 binary edges. Jump up the spine of right children.
    for (unsigned i = 0; i < 5; ++i)
    {
        top = at(top, top);
    }
    Bytes first = _mm512_mask_mov_epi8(t.left, guard, t.right);
    return _mm512_mask_mov_epi8(at(after, top), ops & ~(cmp | split), first);
}

static Bytes witnesses(Bytes next, Mask concrete, Mask contexts)
{
    // Largest priority wins. Ties choose the leftmost source position.
    Bytes reversed = _mm512_xor_si512(lanes(), splat(63));
    Bytes w = _mm512_maskz_add_epi8(concrete, reversed, splat(64));
    w = _mm512_mask_add_epi8(w, contexts, reversed, splat(128));
    for (unsigned i = 0; i < 6; ++i)
    {
        w = _mm512_max_epu8(w, at(w, next));
        next = at(next, next);
    }
    return w;
}

// For the probe only, a literal's second byte is its nonnegative value.
// Other atoms name a type in the dictionary. Expect carries the required
// root type. The probes use integer +-*/, eager &, |, scalar <, ==, and/or.
static void type_window(Output *out, const Input *in, const uint8_t *names, unsigned size)
{
    Tree t = out->tree;
    Bytes k = in->kind;
    Mask cmp = is(k, Equal) | is(k, Less);
    Mask logic = is(k, And) | is(k, Or);
    Mask names_used = is(k, Name);
    Mask literal = is(k, Literal);
    Mask roots = (in->atoms | in->ops) & _mm512_cmpeq_epi8_mask(t.parent, lanes());
    Mask contexts = _pdep_u64(_pext_u64(is(k, Expect), in->ends), roots);
    Mask fixed = names_used | logic | cmp;
    Bytes known = _mm512_mask_mov_epi8(lookup(names, size, in->index), logic | cmp, splat(Bool));
    Bytes expected = route(known, roots, in->index, in->ends);
    Bytes source = _mm512_mask_mov_epi8(known, contexts, expected);
    Bytes next = successors(t, in->ops, cmp, 0, 0);
    Bytes w = witnesses(next, fixed, contexts);
    Bytes selected = at(source, _mm512_xor_si512(w, splat(63)));
    Bytes ty = _mm512_mask_mov_epi8(selected, is(w, 0), splat(S32));
    out->type = _mm512_maskz_mov_epi8(in->atoms | in->ops, ty);
    out->conflict = fixed & _mm512_cmpneq_epi8_mask(known, ty);

    // Check operator domains, literal fit, and the two grammar exceptions.
    Mask numeric = _mm512_cmple_epu8_mask(ty, splat(S32));
    Mask bitwise = is(k, BitAnd) | is(k, BitOr);
    Mask illegal = (in->ops & ~(logic | cmp | bitwise) & ~numeric) | (literal & ~numeric);
    illegal |= bitwise & ~(numeric | is(ty, Bool));
    illegal |= literal & is(ty, S8) & _mm512_movepi8_mask(in->index);
    illegal |= is(k, Less) & _mm512_cmpgt_epu8_mask(at(ty, t.left), splat(S32));
    if (size < 256)
    {
        illegal |= names_used & _mm512_cmpge_epu8_mask(in->index, splat(size));
    }
    out->illegal = illegal;
    Mask tied = _mm512_cmpeq_epi8_mask(in->key, at(in->key, t.left));
    Mask mixed = _mm512_cmpneq_epi8_mask(k, at(k, t.left));
    out->syntax |= tied & (cmp | (logic & mixed));
}

// Entry point. The caller owns a full Output, two count-byte slices, and
// the padded property described at lookup(). Only use the tree on success.
void window(Output *out, const uint8_t *kind, const uint8_t *index, unsigned count,
            const uint8_t *names, unsigned size)
{
    out->syntax = UINT64_MAX;
    if (count && count <= 64 && size <= 256)
    {
        Input in;
        out->syntax = prepare(&in, kind, index, count);
        if (!out->syntax)
        {
            out->tree = BUSTER_NEAREST ? nearest(&in, NULL) : fold(&in);
            type_window(out, &in, names, size);
        }
    }
}
