// A second input contract for a worked example in README.md. A future
// grammar and binder supply roles and property rows. This assumes the
// roles, arity, grouping, and fixity are valid. It checks type edges only.
// It is outside the instruction count for window().

enum Role
{
    Field = BitAnd + 1,
    Index,
    Call,
    Cast,
    Comma,
    If,
    Guard,
    Choice
};

enum Fact
{
    Concrete = 1,
    NeedsLeft = 2,
    NeedsRight = 4
};

typedef struct Facts Facts;
struct Facts
{
    uint8_t flags[64];
    uint8_t result[64];
    uint8_t left[64];
    uint8_t right[64];
};

// The fixture uses +, postfix operations, arguments and a conditional
// occupying an entire argument. Commas occur only at nonzero depth.
static Input classify_roles(Bytes k, Bytes x)
{
    static const uint8_t level[64] =
    {
        [Choice] = 1,
        [Guard] = 2,
        [Add] = 5,
        [Field] = 7,
        [Index] = 7,
        [Call] = 7,
        [Cast] = 7
    };
    Mask opener = is(k, Open) | is(k, Index) | is(k, Call) | is(k, Cast);
    Mask closer = is(k, Guard) | is(k, Close);
    Bytes inc = _mm512_maskz_mov_epi8(opener, splat(8));
    Bytes depth = _mm512_mask_mov_epi8(inc, closer, splat(-8));
    for (unsigned d = 1; d < 64; d *= 2)
    {
        depth = prefix_step(depth, d);
    }
    Bytes outer = _mm512_sub_epi8(depth, inc);
    Bytes binding = at(_mm512_loadu_si512(level), k);
    Mask ops = ~is(binding, 0) | is(k, Comma);
    Input in =
    {
        .kind = k,
        .index = x,
        .key = _mm512_maskz_add_epi8(ops, outer, binding),
        .atoms = is(k, Name) | is(k, Literal),
        .ops = ops,
        .ends = is(k, End)
    };
    return in;
}

static Bytes role_types(const Input *in, Tree t, const Facts *f, Mask *conflict)
{
    Bytes k = in->kind;
    Bytes ix = in->index;
    Mask split = is(k, Field) | is(k, Index) | is(k, Call) | is(k, Cast) | is(k, Comma);
    Bytes next = successors(t, in->ops, 0, split, is(k, Guard));

    // Each child reads its own edge constraint from the parent's row.
    Bytes flags = lookup(f->flags, 64, ix);
    Bytes known = lookup(f->result, 64, ix);
    Mask fixed = _mm512_test_epi8_mask(flags, splat(Concrete));
    Mask left = _mm512_cmplt_epu8_mask(lanes(), t.parent);
    Mask right = _mm512_cmpgt_epu8_mask(lanes(), t.parent);
    Bytes need = _mm512_maskz_mov_epi8(left, splat(NeedsLeft));
    need = _mm512_mask_mov_epi8(need, right, splat(NeedsRight));
    Mask contexts = _mm512_test_epi8_mask(need, at(flags, t.parent));
    Bytes owner = at(ix, t.parent);
    Bytes expected = _mm512_mask_blend_epi8(right, lookup(f->left, 64, owner), lookup(f->right, 64, owner));
    Bytes source = _mm512_mask_mov_epi8(known, contexts, expected);
    Bytes w = witnesses(next, fixed, contexts);
    Bytes ty = at(source, _mm512_xor_si512(w, splat(63)));
    ty = _mm512_mask_mov_epi8(ty, is(w, 0), splat(S32));
    Mask numeric = _mm512_cmple_epu8_mask(ty, splat(S32));
    *conflict = fixed & _mm512_cmpneq_epi8_mask(known, ty);
    *conflict |= contexts & _mm512_cmpneq_epi8_mask(expected, ty);
    *conflict |= (is(k, Add) | is(k, Literal)) & ~numeric;
    *conflict |= is(k, Cast) & _mm512_cmpgt_epu8_mask(at(ty, t.right), splat(S32));
    return _mm512_maskz_mov_epi8(in->atoms | in->ops, ty);
}
