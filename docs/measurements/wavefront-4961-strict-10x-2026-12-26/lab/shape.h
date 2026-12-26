// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// All nine columns share the ordinal range of this particular expanded
// tile. A separate lazy tile always retains the maximum layout.
static inline void place_shape(WfTile* t, uint32_t count)
{
    const uint32_t words = (((count + 63u) >> 6) + 15u) & ~7u;
    const uint32_t depth = (count + 127u) & ~63u;
    uint64_t* const b = t->shape;
    t->semi_mask = b;
    t->rbrace_b0_mask = b + words;
    t->top_end_mask = b + 2u * words;
    t->amp_mask = b + 3u * words;
    t->comma_mask = b + 4u * words;
    t->rparen_mask = b + 5u * words;
    t->rparen_p0_mask = b + 6u * words;
    t->brace_depth = (uint8_t*)(b + 7u * words);
    t->paren_depth = t->brace_depth + depth;
#if BUSTER_SHAPE_CHECK
    if (count > BUSTER_WF_TILE_MAX || (uintptr_t)t->paren_depth + depth > (uintptr_t)b + sizeof(t->shape))
    {
        __builtin_trap();
    }
    const uint32_t end = (count + 63u) >> 6;
    for (uint32_t j = 0u; j < 7u; ++j)
    {
        for (uint32_t i = end + 1u; i < words; ++i)
        {
            b[j * words + i] = UINT64_C(0x349a68a7f182c94d);
        }
    }
    for (uint32_t i = depth - 64u; i < depth; ++i)
    {
        t->brace_depth[i] = 170u;
        t->paren_depth[i] = 85u;
    }
#endif
}

#if BUSTER_SHAPE_CHECK
static void check_shape(const WfTile* t)
{
    const uint32_t end = (t->count + 63u) >> 6;
    const uint32_t words = (end + 15u) & ~7u;
    const uint32_t depth = (t->count + 127u) & ~63u;
    for (uint32_t j = 0u; j < 7u; ++j)
    {
        if (t->shape[j * words + end] != UINT64_MAX)
        {
            __builtin_trap();
        }
        for (uint32_t i = end + 1u; i < words; ++i)
        {
            if (t->shape[j * words + i] != UINT64_C(0x349a68a7f182c94d))
            {
                __builtin_trap();
            }
        }
    }
    for (uint32_t i = depth - 64u; i < depth; ++i)
    {
        if (t->brace_depth[i] != 170u || t->paren_depth[i] != 85u)
        {
            __builtin_trap();
        }
    }
}
#endif
