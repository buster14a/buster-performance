// Alternate operand kernel, included by window.c.
// Start with the immediate neighbours. Each candidate skips a range it
// dominates, retaining the best visited child on the appropriate side.
// The last end marker doubles as the fence before position zero.
static Tree nearest(const Input *in, unsigned *iterations)
{
    Bytes id = lanes();
    Bytes key = _mm512_mask_mov_epi8(in->key, in->atoms, splat(255));
    Mask nodes = in->ops | in->atoms;
    Mask m = nodes | in->ends;
    Mask tail = m & (m - 1);
    Bytes end = splat(63 - __builtin_clzll(in->ends));
    Bytes l = _mm512_mask_expand_epi8(end, tail, _mm512_maskz_compress_epi8(m, id));
    Bytes r = _mm512_maskz_expand_epi8(m, _mm512_maskz_compress_epi8(tail, id));
    Bytes left = l;
    Bytes right = r;
    Mask skip_l = nodes;
    Mask skip_r = nodes;
    while (skip_l | skip_r)
    {
        if (iterations)
        {
            ++*iterations;
        }
        Bytes kl = at(key, l);
        Bytes kr = at(key, r);
        // Earlier operators of equal binding are tighter (left association).
        skip_l = nodes & _mm512_cmpge_epu8_mask(kl, key);
        skip_r = nodes & _mm512_cmpgt_epu8_mask(kr, key);
        Mask take_l = skip_l & _mm512_cmplt_epu8_mask(kl, at(key, left));
        Mask take_r = skip_r & _mm512_cmple_epu8_mask(kr, at(key, right));
        left = _mm512_mask_mov_epi8(left, take_l, l);
        right = _mm512_mask_mov_epi8(right, take_r, r);
        l = _mm512_mask_permutexvar_epi8(l, skip_l, l, l);
        r = _mm512_mask_permutexvar_epi8(r, skip_r, r, r);
    }
    Bytes kl = at(key, l);
    Bytes kr = at(key, r);
    Mask has_parent = nodes & ~is(_mm512_or_si512(kl, kr), 0);
    Bytes parent = _mm512_mask_blend_epi8(_mm512_cmpge_epu8_mask(kl, kr), r, l);
    Tree result =
    {
        .left = _mm512_mask_mov_epi8(id, in->ops, left),
        .right = _mm512_mask_mov_epi8(id, in->ops, right),
        .parent = _mm512_mask_mov_epi8(id, has_parent, parent)
    };
    return result;
}
