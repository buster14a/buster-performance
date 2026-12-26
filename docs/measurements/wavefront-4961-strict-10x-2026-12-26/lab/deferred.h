// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Use the original ordinals. The dependency table contains 0 (none),
// 0xffffffff (overflow), or (start << 8) | count with 1 <= count <= 255.
// A nonzero word ending in a zero byte cannot describe a dependency list.
// A compact definition therefore needs no additional directory, allocation
// or tag lookup on simple expansion. Version and identifier membership
// still change at the directive, even if nobody requests the full record.

#ifndef BUSTER_DEFER_COUNT
#define BUSTER_DEFER_COUNT 0
#endif
#define BUSTER_DEFER_MARK UINT32_C(0x80000000)

static inline __attribute__((always_inline)) bool deferred(uint32_t state)
{
    return (state & UINT32_C(0x800000ff)) == BUSTER_DEFER_MARK;
}

BUSTER_WF_PRESERVE_COLD_OZ __attribute__((noinline))
static void restore_definition(const WfEngine* e, uint32_t mid, uint32_t state)
{
    WfMacro* const m = e->macros + mid;
    const uint32_t id = e->macro_ident_id[mid];
    const uint32_t kind = (state >> 8) & 3u;
    const uint32_t value = e->mac_fast[mid].tok_data;
#if BUSTER_DEFER_COUNT
    work.inflated += 1u;
    work.inflated_lazy += kind == BUSTER_WF_DEF_KIND_LAZY;
#endif
    if (kind == BUSTER_WF_DEF_KIND_LAZY)
    {
        *m = (WfMacro){ .ident_id = id, .mac_kind = WF_MAC_LAZY,
                        .tok_start = value, .tok_count = (state >> 10) & 0x1fffffu };
        e->mac_fast[mid].tok_data = 0u;
    }
    else
    {
        const bool constant = kind == BUSTER_WF_DEF_KIND_INT;
        *m = (WfMacro){ .ident_id = id,
                        .mac_kind = constant ? WF_MAC_SINGLE : WF_MAC_EMPTY,
                        .single_kind = constant ? WF_TOK_INT : 0u,
                        .flags = BUSTER_WF_MAC_ALWAYS_PLAIN | (constant ? BUSTER_WF_MAC_HAS_INT : 0u),
                        .single_data = value, .single_len = constant ? 4u : 0u,
                        .const_int_val = (int32_t)value };
    }
    e->macro_pdep[mid] = 0u;
}

static inline __attribute__((always_inline)) WfMacro* full_definition(const WfEngine* e, uint32_t mid)
{
    const uint32_t state = e->macro_pdep[mid];
    if (BUSTER_UNLIKELY(deferred(state)))
    {
        restore_definition(e, mid, state);
    }
    return e->macros + mid;
}

static inline __attribute__((always_inline)) bool definition_carries_line(const WfEngine* e, uint32_t mid)
{
    return !deferred(e->macro_pdep[mid]) && (e->macros[mid].flags & BUSTER_WF_MAC_HAS_LINE) != 0u;
}
