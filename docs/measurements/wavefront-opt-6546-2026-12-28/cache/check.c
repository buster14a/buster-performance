// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Geometry, replacement, masked and implicit accesses used in the two release assemblies.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "model.c"

static void reset(void)
{
    memset(first, 0, sizeof(first));
    memset(second, 0, sizeof(second));
    memset(wf_trace_stats, 0, sizeof(wf_trace_stats));
}

static void check_cache(void)
{
    Stat* const s = &wf_trace_stats[0];
    for (unsigned i = 0u; i < 12u; i += 1u)
    {
        line(s, i * 64u);
    }
    line(s, 0u);
    line(s, 12u * 64u);
    line(s, 0u);
    assert(s->l1 == 13u && s->l2 == 13u);
    line(s, 64u);
    assert(s->l1 == 14u && s->l2 == 13u);
    reset();
    for (unsigned i = 0u; i < 16u; i += 1u)
    {
        line(s, i * 1024u);
    }
    line(s, 0u);
    line(s, 16u * 1024u);
    line(s, 0u);
    assert(s->l2 == 17u);
    line(s, 1024u);
    assert(s->l2 == 18u);
}

static void check_mask(void)
{
    reset();
    Stat* const s = &wf_trace_stats[0];
    wf_trace_mask = UINT64_C(1) << 63;
    wf_trace_note(32u, (1u << 7) | 64u);
    assert(s->l1 == 1u && s->lines == 1u && first[1][0] == 2u);
    wf_trace_note(0u, (5u << 7) | (3u << 11) | 8u);
    assert(s->l1 == 1u && s->lines == 1u);
    wf_trace_mask = 1u;
    wf_trace_note(0u, (5u << 7) | (3u << 11) | 8u);
    assert(s->l1 == 2u && s->lines == 2u);
    wf_trace_mask = 0u;
    wf_trace_note(128u, (3u << 7) | 64u);
    assert(s->l1 == 2u && s->events == 4u);
    wf_trace_mask = 3u;
    wf_trace_note(128u + 63u, (3u << 7) | 64u);
    assert(s->l1 == 4u && s->lines == 5u);
    wf_trace_mask = (1u << 15);
    wf_trace_note(256u + 16u, (6u << 7) | 64u);
    assert(s->l1 == 5u && first[4][0] == 5u && first[5][0] == 0u);
}

static void check_indexed(void)
{
    reset();
    Stat* const s = &wf_trace_stats[0];
    wf_trace_mask = 13u;
    wf_trace_indices.small[0] = -16;
    wf_trace_indices.small[1] = 32;
    wf_trace_indices.small[2] = 15;
    wf_trace_indices.small[3] = -13;
    wf_trace_note(128u, (4u << 11) | (10u << 7) | 4u);
    assert(s->l1 == 3u && s->lines == 4u && first[4][0] == 0u);
    wf_trace_mask = 1u;
    wf_trace_indices.wide[0] = -8;
    wf_trace_note(64u, (8u << 11) | (11u << 7) | 4u);
    assert(s->l1 == 4u && first[0][0] == 1u);
    reset();
    wf_trace_di = 32u;
    wf_trace_si = 256u;
    wf_trace_reps = 97u;
    wf_trace_note(0u, (8u << 7) | 1u);
    assert(s->l1 == 5u);
    wf_trace_reps = 0u;
    wf_trace_note(512u, (7u << 7) | 4u);
    assert(s->l1 == 5u);
    wf_trace_reps = 17u;
    wf_trace_note(512u, (7u << 7) | 4u);
    assert(s->l1 == 7u);
}

int main(void)
{
    check_cache();
    check_mask();
    check_indexed();
    puts("PASS L1 and L2 replacement, split lines, vector masks, broadcast, expand, indices, repeated strings");
    return 0;
}
