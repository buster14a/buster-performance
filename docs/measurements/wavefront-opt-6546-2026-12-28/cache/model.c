// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Data-only subset of the cache model in buster/src/buster/tools/dev/memtrace_pin.cpp.
// Link into a disposable instrumented driver. No libc initialization or vector registers.
#include <stdbool.h>
#include <stdint.h>

typedef struct Stat Stat;
struct Stat
{
    uint64_t events;
    uint64_t lines;
    uint64_t l1;
    uint64_t l2;
};

Stat wf_trace_stats[4096];
uint64_t wf_trace_di;
uint64_t wf_trace_si;
uint64_t wf_trace_mask;
uint64_t wf_trace_reps;
union
{
    int32_t small[16];
    int64_t wide[8];
} wf_trace_indices;

static uint64_t first[64][12];
static uint64_t second[1024][16];

// Way zero is the most recent. Both caches start empty.
static inline bool hit(uint64_t* set, unsigned ways, uint64_t key)
{
    const uint64_t tag = key + 1u;
    bool found = set[0] == tag;
    if (!found)
    {
        unsigned dst = 1u;
        while (dst < ways && set[dst] != tag)
        {
            dst += 1u;
        }
        found = dst != ways;
        if (!found)
        {
            dst -= 1u;
        }
        for (unsigned i = dst; i != 0u; i -= 1u)
        {
            set[i] = set[i - 1u];
        }
        set[0] = tag;
    }
    return found;
}

static inline void line(Stat* s, uint64_t tag)
{
    s->lines += 1u;
    if (!hit(first[tag & 63u], 12u, tag))
    {
        s->l1 += 1u;
        if (!hit(second[tag & 1023u], 16u, tag))
        {
            s->l2 += 1u;
        }
    }
}

static inline void span(Stat* s, uint64_t a, uint64_t n)
{
    if (n != 0u)
    {
        const uint64_t end = (a + n - 1u) >> 6;
        for (uint64_t i = a >> 6; i <= end; i += 1u)
        {
            line(s, i);
        }
    }
}

void wf_trace_note(uint64_t address, uint32_t description)
{
    const unsigned width = description & 127u;
    const unsigned mode = (description >> 7) & 15u;
    const unsigned scale = (description >> 11) & 15u;
    Stat* const s = &wf_trace_stats[description >> 16];
    s->events += 1u;
    if (mode == 0u)
    {
        // A read-modify-write's immediately repeated access cannot cause another fill.
        span(s, address, width);
    }
    else if (mode <= 4u)
    {
        const unsigned size = 1u << (mode - 1u);
        for (unsigned i = 0u; i < width / size; i += 1u)
        {
            if ((wf_trace_mask >> i & 1u) != 0u)
            {
                span(s, address + i * size, size);
            }
        }
    }
    else if (mode == 5u)
    {
        const unsigned lanes = 1u << scale;
        if ((wf_trace_mask & (UINT64_MAX >> (64u - lanes))) != 0u)
        {
            span(s, address, width);
        }
    }
    else if (mode == 6u)
    {
        const unsigned mask = (1u << (width / 4u)) - 1u;
        span(s, address, (unsigned)__builtin_popcount((unsigned)wf_trace_mask & mask) * 4u);
    }
    else if (mode == 7u)
    {
        span(s, address, width * wf_trace_reps);
    }
    else if (mode == 8u)
    {
        // Both lines remain live until one side crosses a line boundary.
        uint64_t done = 0u;
        while (done < wf_trace_reps)
        {
            const uint64_t from = wf_trace_si + done;
            const uint64_t to = wf_trace_di + done;
            line(s, from >> 6);
            line(s, to >> 6);
            const uint64_t a = 64u - (from & 63u);
            const uint64_t b = 64u - (to & 63u);
            done += a < b ? a : b;
        }
    }
    else
    {
        const bool wide_index = mode >= 11u;
        const unsigned size = (mode & 1u) != 0u ? 4u : 8u;
        for (unsigned i = 0u; i < width; i += 1u)
        {
            if ((wf_trace_mask >> i & 1u) != 0u)
            {
                const int64_t index = wide_index ? wf_trace_indices.wide[i] : wf_trace_indices.small[i];
                span(s, address + (uint64_t)index * scale, size);
            }
        }
    }
}
