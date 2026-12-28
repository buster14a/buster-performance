// #5520. Backwards, physical-demand-driven lowering. Included only from the private experiment tree.
#pragma once

#ifndef BUSTER_JOINT_ROWS
#define BUSTER_JOINT_ROWS 32u
#endif
_Static_assert(BUSTER_JOINT_ROWS > 0u && BUSTER_JOINT_ROWS <= 256u, "window size");

#define BUSTER_JOINT_GPR ((uint32_t)BUSTER_WF_B2_GPR_ALLOC_MASK)
#define BUSTER_JOINT_XMM UINT32_C(0xffff0000)
#define BUSTER_JOINT_CALL (BUSTER_JOINT_XMM | BUSTER_WF_B2_GPR_CALLER_MASK)
#define BUSTER_JOINT_NONE UINT32_MAX
#define BUSTER_JOINT_NO_REG BUSTER_WF_B2_REG_NONE
#define BUSTER_JOINT_BASE BUSTER_WF_B2_PHYS_REG_COUNT
#define BUSTER_JOINT_SLOTS 1024u
#define BUSTER_JOINT_ARG_SLOT UINT8_C(0x20) // private until the final frame size is known
#define BUSTER_JOINT_MEM (BUSTER_WF_PMOP_F_HAS_MEM | BUSTER_WF_PMOP_F_MEM_FRAME)

#ifdef BUSTER_JOINT_STATS
static struct
{
    uint64_t regions, cuts, rows, joins, back, placed, edges, moved, bound, evicted, preserved;
    uint64_t swaps, lea, destructive, slot, crushed, tied, declined, direct, redirects, binaries, alternatives, turns;
} joint_stats;
#define BUSTER_JOINT_COUNT(field, n) (joint_stats.field += (n))
#else
#define BUSTER_JOINT_COUNT(field, n) ((void)0)
#endif

typedef struct JointSource JointSource;
struct JointSource
{
    uint32_t val;
    uint32_t loc;
};

typedef struct Joint Joint;
struct Joint
{
    const WfOptSoAFunc* sf;
    WfOptB2FuncOut* out;
    WfB2SoaCtx* ctx;
    WfOptIrArena* arena;

    // Exactly one place per non-rematerializable value needed at this point. Above a split the
    // obligation is a different place. owner and stamp are defined only for the occupied lanes.
    uint32_t* need;
    uint32_t* hint;
    // A value keeps its slot until the backward walk reaches its definition. Every reload and store of
    // the value then names one place, and nothing else may use the slot in between.
    uint32_t* lease;
    uint64_t leased[BUSTER_JOINT_SLOTS / 64u];
    uint32_t occupied;
    uint32_t touched;
    uint32_t owner[32];
    uint32_t stamp[32];
    uint32_t row;
    uint64_t taken[BUSTER_JOINT_SLOTS / 64u];
    WfB2Slots slots;

    // Blocks agree on the live-in list, then on physical places. Backedges are patched last.
    JointSource* sources;
    uint32_t* source_off;
    uint32_t* home;
    uint8_t* written;
    uint32_t next_temp;

    uint64_t* remain;
    uint64_t* bars;
    uint32_t frame;
    bool shared_dispatch;
    bool bmi2;
    bool arg_slot;

    // Prepending physical operations only. The optional certificate records decisions, never drives them.
    uint32_t p;
    uint32_t v;
    bool record;
    bool failed;
};

#ifdef BUSTER_JOINT_DEBUG
#define BUSTER_JOINT_FAIL(j) do { fprintf(stderr, "joint error at %d, fn %u row %u\n", __LINE__, (j)->out->func_idx, (j)->row); (j)->failed = true; } while (0)
#else
#define BUSTER_JOINT_FAIL(j) ((j)->failed = true)
#endif

static inline uint32_t joint_bit(uint32_t r)
{
    return r < 32u ? UINT32_C(1) << r : 0u;
}

static inline bool joint_slot(uint32_t loc)
{
    return loc >= BUSTER_JOINT_BASE && loc != BUSTER_JOINT_NONE;
}

static inline uint32_t joint_class(const Joint* j, uint32_t v)
{
    return wf_b2_type_rclass(j->sf->ty[v]) == WF_B2_RC_XMM ? BUSTER_JOINT_XMM : BUSTER_JOINT_GPR;
}

static inline uint32_t joint_hint(const Joint* j, uint32_t v, uint32_t want)
{
#ifdef BUSTER_JOINT_LOCAL
    (void)j;
    (void)v;
    const uint32_t hint = want;
#else
    const uint32_t hint = j->hint[v] == BUSTER_JOINT_NONE ? want : j->hint[v];
#endif
    return hint;
}

static inline uint32_t joint_first(uint32_t available, uint32_t wanted)
{
    const uint32_t preferred = available & joint_bit(wanted);
    const uint32_t cheap = available & (uint32_t)BUSTER_WF_B2_GPR_CALLER_MASK;
    return (uint32_t)__builtin_ctz(preferred != 0u ? preferred : cheap != 0u ? cheap : available);
}

static inline void joint_prepend(Joint* j, WfOptPhysMop pm, WfOptPhysCert pc)
{
    if (__builtin_expect(j->p != 0u, 1))
    {
        j->p -= 1u;
        j->out->pmops[j->p] = pm;
        if (j->record)
        {
            j->out->pcerts[j->p] = pc;
        }
    }
    else
    {
        BUSTER_JOINT_FAIL(j);
    }
}

static inline uint32_t joint_witness(Joint* j, WfOptMop m)
{
    if (j->record)
    {
        if (j->v != 0u)
        {
            j->v -= 1u;
            j->out->vmops[j->v] = m;
        }
        else
        {
            BUSTER_JOINT_FAIL(j);
        }
    }
    return j->v;
}

static inline WfOptPhysMop joint_move(const Joint* j, uint32_t dst, uint32_t src, uint8_t width)
{
    const bool load = joint_slot(src);
    const bool store = joint_slot(dst);
    const uint8_t none = BUSTER_JOINT_NO_REG;
    const uint16_t slot = (uint16_t)((load ? src : dst) - BUSTER_JOINT_BASE);
    const WfOptPhysMop pm = {
        load ? WF_MOP2_RELOAD_LOAD : store ? WF_MOP2_SPILL_STORE : WF_MOP2_MOV_RR, width, 0u,
        load || store ? BUSTER_JOINT_MEM : 0u, store ? none : (uint8_t)dst, load ? none : (uint8_t)src, none, none,
        load || store ? wf_b2_slot_disp(&j->slots, slot) : 0, 0
    };
    return pm;
}

static inline WfOptPhysCert joint_move_cert(uint32_t dst, uint32_t src)
{
    const uint32_t loc = joint_slot(src) ? src : dst;
    return wf_b2_cert_move(joint_slot(loc) ? (uint16_t)(loc - BUSTER_JOINT_BASE) : BUSTER_WF_B2_SLOT_NONE);
}

static inline void joint_after(Joint* j, uint32_t dst, uint32_t src, uint32_t v)
{
    joint_prepend(j, joint_move(j, dst, src, wf_b2_type_width(j->sf->ty[v])), joint_move_cert(dst, src));
}

static inline void joint_bind(Joint* j, uint32_t v, uint32_t r)
{
    j->owner[r] = v;
    j->stamp[r] = j->row;
    j->occupied |= joint_bit(r);
    j->touched |= joint_bit(r);
    j->need[v] = r;
}

static inline void joint_release(Joint* j, uint32_t loc)
{
    if (loc < 32u)
    {
        j->occupied &= ~joint_bit(loc);
    }
    else if (joint_slot(loc))
    {
        const uint32_t s = loc - BUSTER_JOINT_BASE;
        j->taken[s >> 6] &= ~(UINT64_C(1) << (s & 63u));
    }
}

static inline void joint_end_lease(Joint* j, uint32_t v)
{
#ifdef BUSTER_JOINT_LOCAL
    (void)j;
    (void)v;
#else
    const uint32_t s = j->lease[v] - BUSTER_JOINT_BASE;
    if (s < BUSTER_JOINT_SLOTS)
    {
        j->leased[s >> 6] &= ~(UINT64_C(1) << (s & 63u));
        j->lease[v] = BUSTER_JOINT_NONE;
    }
#endif
}

static uint32_t joint_space(Joint* j, uint32_t v, uint32_t want)
{
#ifndef BUSTER_JOINT_LOCAL
    const uint32_t lease = j->lease[v];
    want = lease != BUSTER_JOINT_NONE ? lease : want;
#else
    const uint32_t lease = BUSTER_JOINT_NONE;
#endif
    uint32_t slot = want - BUSTER_JOINT_BASE;
    if (slot >= BUSTER_JOINT_SLOTS || ((j->taken[slot >> 6] >> (slot & 63u)) & 1u) != 0u ||
        (lease == BUSTER_JOINT_NONE && ((j->leased[slot >> 6] >> (slot & 63u)) & 1u) != 0u))
    {
        uint32_t w = 0u;
        while (w < BUSTER_JOINT_SLOTS / 64u && (j->taken[w] | j->leased[w]) == UINT64_MAX)
        {
            w += 1u;
        }
        if (w == BUSTER_JOINT_SLOTS / 64u)
        {
            BUSTER_JOINT_FAIL(j);
            slot = 0u;
        }
        else
        {
            slot = (w << 6) + (uint32_t)__builtin_ctzll(~(j->taken[w] | j->leased[w]));
        }
    }
    j->taken[slot >> 6] |= UINT64_C(1) << (slot & 63u);
    j->slots.scratch = slot < j->slots.scratch ? j->slots.scratch : (uint16_t)(slot + 1u);
    j->need[v] = slot + BUSTER_JOINT_BASE;
#ifndef BUSTER_JOINT_LOCAL
    j->lease[v] = j->need[v];
    j->leased[slot >> 6] |= UINT64_C(1) << (slot & 63u);
#endif
    return j->need[v];
}

// Crossing a clobber backwards: restore r in the suffix, request that source from the prefix.
// A new slot can't contain a stale copy. Its one outstanding obligation must reach a store or an edge.
static void joint_split(Joint* j, uint32_t r, uint32_t safe)
{
    const uint32_t v = j->owner[r];
    const uint32_t available = safe & joint_class(j, v) & ~j->occupied;
    joint_release(j, r);
    if (available)
    {
        joint_bind(j, v, joint_first(available, joint_hint(j, v, BUSTER_JOINT_NONE)));
        BUSTER_JOINT_COUNT(preserved, 1u);
    }
    else
    {
        (void)joint_space(j, v, joint_hint(j, v, BUSTER_JOINT_NONE));
        BUSTER_JOINT_COUNT(evicted, 1u);
    }
    joint_after(j, r, j->need[v], v);
}

static BUSTER_B2_NOINLINE uint32_t joint_farthest(Joint* j, uint32_t legal)
{
    uint32_t r = 0u;
    if (legal != 0u)
    {
        // Pick the most distant demand in the suffix among the unpinned lanes in this bank.
        const uint32_t bank = (legal & 0xffffu) != 0u ? 0u : 16u;
        const __mmask16 lanes = (__mmask16)(legal >> bank);
        const __m512i stamp = _mm512_loadu_si512(j->stamp + bank);
        const uint32_t far = _mm512_mask_reduce_max_epu32(lanes, stamp);
        const uint32_t cold = _mm512_mask_cmpeq_epi32_mask(lanes, stamp, _mm512_set1_epi32((int)far));
        r = bank + (uint32_t)__builtin_ctz(cold);
    }
    else
    {
        BUSTER_JOINT_FAIL(j);
    }
    return r;
}

static inline uint32_t joint_take(Joint* j, uint32_t legal, uint32_t want)
{
    const uint32_t free = legal & ~j->occupied;
    const uint32_t r = free != 0u ? joint_first(free, want) : joint_farthest(j, legal);
    if (!free && legal)
    {
        joint_split(j, r, 0u);
    }
    j->touched |= joint_bit(r);
    return r;
}

#include <contracts.h>
#include <lower.h>
#include <regions.h>
