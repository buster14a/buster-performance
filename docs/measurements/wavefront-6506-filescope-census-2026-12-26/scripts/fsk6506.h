// Temporary 9700X FILE_SCOPE census header for issue #6506 (never committed to buster).
#include <linux/perf_event.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <x86intrin.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

enum Fsk6506Bucket
{
    FB_PHRASE_PROTO_UNREF = 0,
    FB_PHRASE_PROTO_REF,
    FB_PHRASE_TYPEDEF,
    FB_PHRASE_REJECT,
    FB_PHRASE_LISTED_OVH,
    FB_LISTED_INLINE_UNREF,
    FB_LISTED_INLINE_REF,
    FB_LISTED_PROTO_UNREF,
    FB_LISTED_PROTO_REF,
    FB_LISTED_EXT_OBJ_UNREF,
    FB_LISTED_EXT_OBJ_REF,
    FB_LISTED_REJECT,
    FB_TD_STRUCT_FAST,
    FB_LOWER_PROTO_LAZY_UNREF,
    FB_LOWER_PROTO_LAZY_REF,
    FB_LOWER_PROTO_EAGER_UNREF,
    FB_LOWER_PROTO_EAGER_REF,
    FB_LOWER_INLINE_UNREF,
    FB_LOWER_INLINE_REF,
    FB_FN_DEF_HDR_UNREF,
    FB_FN_DEF_HDR_REF,
    FB_STRUCT_LAZY_UNREF,
    FB_STRUCT_LAZY_MAT,
    FB_STRUCT_EAGER,
    FB_TD_STRUCT_LAZY_UNREF,
    FB_TD_STRUCT_LAZY_MAT,
    FB_TD_STRUCT_EAGER,
    FB_ENUM_DEF,
    FB_TD_ENUM_DEF,
    FB_TD_OTHER,
    FB_OBJ_EXTERN_UNREF,
    FB_OBJ_EXTERN_REF,
    FB_OBJ_DEF_STATIC_UNREF,
    FB_OBJ_DEF_STATIC_REF,
    FB_OBJ_DEF_EXTERN,
    FB_STREAM_INIT_STATIC_UNREF,
    FB_STREAM_INIT_STATIC_REF,
    FB_STREAM_INIT_EXTERN,
    FB_MISC_REQ,
    FB_TILE_OVERHEAD,
    FB_COUNT
};

static const char* const fsk_bucket_name[FB_COUNT] = {
    [FB_PHRASE_PROTO_UNREF]       = "phrase_proto_unref",
    [FB_PHRASE_PROTO_REF]         = "phrase_proto_ref",
    [FB_PHRASE_TYPEDEF]           = "phrase_typedef_req",
    [FB_PHRASE_REJECT]            = "phrase_reject_ovh",
    [FB_PHRASE_LISTED_OVH]        = "phrase_listed_ovh",
    [FB_LISTED_INLINE_UNREF]      = "listed_inline_unref",
    [FB_LISTED_INLINE_REF]        = "listed_inline_ref",
    [FB_LISTED_PROTO_UNREF]       = "listed_proto_unref",
    [FB_LISTED_PROTO_REF]         = "listed_proto_ref",
    [FB_LISTED_EXT_OBJ_UNREF]     = "listed_ext_obj_unref",
    [FB_LISTED_EXT_OBJ_REF]       = "listed_ext_obj_ref",
    [FB_LISTED_REJECT]            = "listed_reject_ovh",
    [FB_TD_STRUCT_FAST]           = "td_struct_fast_req",
    [FB_LOWER_PROTO_LAZY_UNREF]   = "lower_proto_lazy_unref",
    [FB_LOWER_PROTO_LAZY_REF]     = "lower_proto_lazy_ref",
    [FB_LOWER_PROTO_EAGER_UNREF]  = "lower_proto_eager_unref",
    [FB_LOWER_PROTO_EAGER_REF]    = "lower_proto_eager_ref",
    [FB_LOWER_INLINE_UNREF]       = "lower_inline_unref",
    [FB_LOWER_INLINE_REF]         = "lower_inline_ref",
    [FB_FN_DEF_HDR_UNREF]         = "fn_def_hdr_unref",
    [FB_FN_DEF_HDR_REF]           = "fn_def_hdr_ref",
    [FB_STRUCT_LAZY_UNREF]        = "struct_lazy_unref",
    [FB_STRUCT_LAZY_MAT]          = "struct_lazy_mat",
    [FB_STRUCT_EAGER]             = "struct_eager",
    [FB_TD_STRUCT_LAZY_UNREF]     = "td_struct_lazy_unref",
    [FB_TD_STRUCT_LAZY_MAT]       = "td_struct_lazy_mat",
    [FB_TD_STRUCT_EAGER]          = "td_struct_eager",
    [FB_ENUM_DEF]                 = "enum_def_req",
    [FB_TD_ENUM_DEF]              = "td_enum_def_req",
    [FB_TD_OTHER]                 = "td_other_req",
    [FB_OBJ_EXTERN_UNREF]         = "obj_extern_unref",
    [FB_OBJ_EXTERN_REF]           = "obj_extern_ref",
    [FB_OBJ_DEF_STATIC_UNREF]     = "obj_def_static_unref",
    [FB_OBJ_DEF_STATIC_REF]       = "obj_def_static_ref",
    [FB_OBJ_DEF_EXTERN]           = "obj_def_extern_req",
    [FB_STREAM_INIT_STATIC_UNREF] = "stream_init_static_unref",
    [FB_STREAM_INIT_STATIC_REF]   = "stream_init_static_ref",
    [FB_STREAM_INIT_EXTERN]       = "stream_init_extern_req",
    [FB_MISC_REQ]                 = "misc_req",
    [FB_TILE_OVERHEAD]            = "tile_overhead",
};

enum FskRawKind
{
    FR_PHRASE_PROTO = 1,
    FR_PHRASE_TYPEDEF,
    FR_PHRASE_REJECT,
    FR_PHRASE_LISTED_OVH,
    FR_LISTED_INLINE,
    FR_LISTED_PROTO,
    FR_LISTED_EXT_OBJ,
    FR_LISTED_REJECT,
    FR_TD_STRUCT_FAST,
    FR_LOWER_PROTO_LAZY,
    FR_LOWER_PROTO_EAGER,
    FR_LOWER_INLINE,
    FR_FN_DEF_HDR,
    FR_STRUCT_DEF,
    FR_TD_STRUCT_DEF,
    FR_ENUM_DEF,
    FR_TD_ENUM_DEF,
    FR_TD_OTHER,
    FR_OBJ_DECL,
    FR_STREAM_INIT,
    FR_MISC_REQ,
    FR_TILE_OVERHEAD,
};

typedef struct FskEvent
{
    uint32_t kind;
    uint32_t name_id;
    uint32_t aux0; // pidx or inl_idx or sid_lo
    uint32_t aux1; // flags or sid_hi
    uint32_t toks;
    uint32_t pad;
    uint64_t insns;
    uint64_t cyc;
    uint64_t bmiss;
} FskEvent;

static struct perf_event_mmap_page* fsk_pc[3];
static uint64_t fsk_ovh[3];
static uint64_t fsk_start_all[3];
static uint64_t fsk_b_n[FB_COUNT];
static uint64_t fsk_b_toks[FB_COUNT];
static uint64_t fsk_b_v[FB_COUNT][3];
static uint64_t fsk_fs_total[3];
static uint64_t fsk_sub_inl_store_n;
static uint64_t fsk_sub_inl_store[3];
static uint64_t fsk_sub_listed_attr_n;
static uint64_t fsk_units;
static uint64_t fsk_proto_mat_total;
static uint64_t fsk_struct_mat_total;

static FskEvent* fsk_evs;
static uint32_t fsk_ev_n;
static uint32_t fsk_ev_cap;

static uint32_t* fsk_proto_mat_gen;
static uint32_t fsk_proto_mat_cap;
static uint32_t* fsk_struct_mat_gen;
static uint32_t fsk_struct_mat_cap;
static uint32_t* fsk_ai_used_gen;
static uint32_t fsk_ai_used_cap;
static uint32_t fsk_unit_gen = 1u;

// Active timers
static uint64_t fsk_tile_t0[3];
static uint64_t fsk_tile_excl[3];
static uint32_t fsk_tile_active;

static uint64_t fsk_excl_t0[3];
static uint32_t fsk_excl_depth;

static uint64_t fsk_item_t0[3];
static uint64_t fsk_item_excl[3];
static uint32_t fsk_item_active;
static uint32_t fsk_item_kind;
static uint32_t fsk_item_id;
static uint32_t fsk_item_aux0;
static uint32_t fsk_item_aux1;
static uint32_t fsk_item_p0;
static uint32_t fsk_last_struct_sid;

static uint64_t fsk_pr_t0[3];
static uint64_t fsk_pr_listed_sub[3];
static uint32_t fsk_pr_ev_start;

static uint64_t fsk_li_t0[3];
static uint32_t fsk_li_kind;
static uint32_t fsk_li_id;
static uint32_t fsk_li_aux0;
static uint32_t fsk_li_p0;

static uint64_t fsk_si_t0[3];

static inline __attribute__((always_inline)) uint64_t fsk_rd(uint32_t i)
{
    struct perf_event_mmap_page* const pc = fsk_pc[i];
    uint32_t seq;
    uint64_t c;
    do
    {
        seq = pc->lock;
        __asm__ volatile("" ::: "memory");
        const uint32_t ix = pc->index;
        c = (uint64_t)pc->offset;
        int64_t v = (int64_t)__rdpmc((int)ix - 1);
        v <<= 64 - pc->pmc_width;
        v >>= 64 - pc->pmc_width;
        c += (uint64_t)v;
        __asm__ volatile("" ::: "memory");
    }
    while (pc->lock != seq);
    return c;
}

static __attribute__((noinline)) void fsk_init(void)
{
    static const uint64_t cfg[3] = { PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_BRANCH_MISSES };
    for (uint32_t i = 0u; i < 3u; i += 1u)
    {
        struct perf_event_attr a;
        memset(&a, 0, sizeof(a));
        a.type = PERF_TYPE_HARDWARE;
        a.size = sizeof(a);
        a.config = cfg[i];
        a.exclude_kernel = 1;
        a.exclude_hv = 1;
        a.pinned = 1;
        const int fd = (int)syscall(SYS_perf_event_open, &a, 0, -1, -1, 0);
        if (fd < 0)
        {
            fprintf(stderr, "fsk6506: perf_event_open failed\n");
            _exit(9);
        }
        fsk_pc[i] = (struct perf_event_mmap_page*)mmap(NULL, 4096u, PROT_READ, MAP_SHARED, fd, 0);
    }
    uint64_t best[3] = { ~UINT64_C(0), ~UINT64_C(0), ~UINT64_C(0) };
    for (int r = 0; r < 200; r += 1)
    {
        uint64_t a[3], b[3];
        for (uint32_t i = 0u; i < 3u; i += 1u) a[i] = fsk_rd(i);
        for (uint32_t i = 0u; i < 3u; i += 1u) b[i] = fsk_rd(i);
        for (uint32_t i = 0u; i < 3u; i += 1u)
        {
            if (b[i] - a[i] < best[i]) best[i] = b[i] - a[i];
        }
    }
    for (uint32_t i = 0u; i < 3u; i += 1u)
    {
        fsk_ovh[i] = best[i];
        fsk_start_all[i] = fsk_rd(i);
    }
}

static __attribute__((noinline)) void fsk_push_ev(uint32_t kind, uint32_t id, uint32_t aux0, uint32_t aux1, uint32_t toks,
                                                  uint64_t insns, uint64_t cyc, uint64_t bmiss)
{
    if (fsk_ev_n >= fsk_ev_cap)
    {
        const uint32_t ncap = fsk_ev_cap == 0u ? 16384u : fsk_ev_cap * 2u;
        fsk_evs = (FskEvent*)realloc(fsk_evs, (size_t)ncap * sizeof(FskEvent));
        fsk_ev_cap = ncap;
    }
    fsk_evs[fsk_ev_n++] = (FskEvent){
        .kind = kind,
        .name_id = id,
        .aux0 = aux0,
        .aux1 = aux1,
        .toks = toks,
        .insns = insns,
        .cyc = cyc,
        .bmiss = bmiss,
    };
}

static __attribute__((noinline)) void fsk_note_proto_mat(uint32_t id)
{
    fsk_proto_mat_total += 1u;
    if (id >= fsk_proto_mat_cap)
    {
        const uint32_t ncap = (id + 1024u) & ~1023u;
        uint32_t* const p = (uint32_t*)realloc(fsk_proto_mat_gen, (size_t)ncap * sizeof(uint32_t));
        memset(p + fsk_proto_mat_cap, 0, (size_t)(ncap - fsk_proto_mat_cap) * sizeof(uint32_t));
        fsk_proto_mat_gen = p;
        fsk_proto_mat_cap = ncap;
    }
    fsk_proto_mat_gen[id] = fsk_unit_gen;
}

static __attribute__((noinline)) void fsk_note_struct_mat(uint32_t sid)
{
    fsk_struct_mat_total += 1u;
    if (sid >= fsk_struct_mat_cap)
    {
        const uint32_t ncap = (sid + 1024u) & ~1023u;
        uint32_t* const p = (uint32_t*)realloc(fsk_struct_mat_gen, (size_t)ncap * sizeof(uint32_t));
        memset(p + fsk_struct_mat_cap, 0, (size_t)(ncap - fsk_struct_mat_cap) * sizeof(uint32_t));
        fsk_struct_mat_gen = p;
        fsk_struct_mat_cap = ncap;
    }
    fsk_struct_mat_gen[sid] = fsk_unit_gen;
}

static __attribute__((noinline)) void fsk_note_ai_used(uint32_t id)
{
    if (id >= fsk_ai_used_cap)
    {
        const uint32_t ncap = (id + 1024u) & ~1023u;
        uint32_t* const p = (uint32_t*)realloc(fsk_ai_used_gen, (size_t)ncap * sizeof(uint32_t));
        memset(p + fsk_ai_used_cap, 0, (size_t)(ncap - fsk_ai_used_cap) * sizeof(uint32_t));
        fsk_ai_used_gen = p;
        fsk_ai_used_cap = ncap;
    }
    fsk_ai_used_gen[id] = fsk_unit_gen;
}

static __attribute__((noinline)) void fsk_note_struct_def(uint32_t sid)
{
    fsk_last_struct_sid = sid;
}

static __attribute__((noinline)) void fsk_excl_in(void)
{
    if (fsk_pc[0] != NULL && fsk_excl_depth++ == 0u)
    {
        for (uint32_t i = 0u; i < 3u; i += 1u) fsk_excl_t0[i] = fsk_rd(i);
    }
}

static __attribute__((noinline)) void fsk_excl_out(void)
{
    if (fsk_pc[0] != NULL && --fsk_excl_depth == 0u)
    {
        uint64_t c[3];
        for (uint32_t i = 0u; i < 3u; i += 1u) c[i] = fsk_rd(i);
        for (uint32_t i = 0u; i < 3u; i += 1u)
        {
            const uint64_t d = c[i] - fsk_excl_t0[i];
            if (fsk_tile_active) fsk_tile_excl[i] += d;
            if (fsk_item_active) fsk_item_excl[i] += d;
        }
    }
}

static __attribute__((noinline)) void fsk_tile_enter(void)
{
    if (__builtin_expect(fsk_pc[0] == NULL, 0)) fsk_init();
    fsk_tile_active = 1u;
    fsk_tile_excl[0] = fsk_tile_excl[1] = fsk_tile_excl[2] = 0u;
    for (uint32_t i = 0u; i < 3u; i += 1u) fsk_tile_t0[i] = fsk_rd(i);
}

static __attribute__((noinline)) void fsk_tile_leave(void)
{
    if (fsk_tile_active)
    {
        uint64_t c[3];
        for (uint32_t i = 0u; i < 3u; i += 1u) c[i] = fsk_rd(i);
        for (uint32_t i = 0u; i < 3u; i += 1u)
        {
            const int64_t d = (int64_t)(c[i] - fsk_tile_t0[i] - fsk_tile_excl[i] - fsk_ovh[i]);
            fsk_fs_total[i] += d > 0 ? (uint64_t)d : 0u;
        }
        fsk_tile_active = 0u;
    }
}

static __attribute__((noinline)) void fsk_stream_in(void)
{
    if (__builtin_expect(fsk_pc[0] == NULL, 0)) fsk_init();
    for (uint32_t i = 0u; i < 3u; i += 1u) fsk_si_t0[i] = fsk_rd(i);
}

static __attribute__((noinline)) void fsk_stream_out(uint32_t name_id, uint32_t is_static, uint32_t toks)
{
    uint64_t c[3], d[3];
    for (uint32_t i = 0u; i < 3u; i += 1u) c[i] = fsk_rd(i);
    for (uint32_t i = 0u; i < 3u; i += 1u)
    {
        const int64_t v = (int64_t)(c[i] - fsk_si_t0[i] - fsk_ovh[i]);
        d[i] = v > 0 ? (uint64_t)v : 0u;
    }
    fsk_push_ev(FR_STREAM_INIT, name_id, 0u, is_static, toks, d[0], d[1], d[2]);
}

static __attribute__((noinline)) void fsk_item_close(uint32_t p, uint32_t struct_count_now)
{
    if (fsk_item_active)
    {
        uint64_t c[3], d[3];
        for (uint32_t i = 0u; i < 3u; i += 1u) c[i] = fsk_rd(i);
        for (uint32_t i = 0u; i < 3u; i += 1u)
        {
            const int64_t v = (int64_t)(c[i] - fsk_item_t0[i] - fsk_item_excl[i] - fsk_ovh[i]);
            d[i] = v > 0 ? (uint64_t)v : 0u;
        }
        uint32_t aux0 = fsk_item_aux0;
        uint32_t aux1 = fsk_item_aux1;
        if (fsk_item_kind == FR_STRUCT_DEF || fsk_item_kind == FR_TD_STRUCT_DEF)
        {
            if (struct_count_now > aux0)
            {
                aux1 = struct_count_now;
            }
            else if (fsk_last_struct_sid != 0u)
            {
                aux0 = fsk_last_struct_sid - 1u;
                aux1 = fsk_last_struct_sid;
            }
        }
        const uint32_t toks = p >= fsk_item_p0 ? (p - fsk_item_p0) : 0u;
        fsk_push_ev(fsk_item_kind, fsk_item_id, aux0, aux1, toks, d[0], d[1], d[2]);
        fsk_item_active = 0u;
    }
}

static __attribute__((noinline)) void fsk_item_open(uint32_t p, uint32_t struct_count_now)
{
    if (__builtin_expect(fsk_pc[0] == NULL, 0)) fsk_init();
    if (fsk_item_active) fsk_item_close(p, struct_count_now);
    fsk_item_active = 1u;
    fsk_item_kind = FR_MISC_REQ;
    fsk_item_id = 0u;
    fsk_item_aux0 = struct_count_now;
    fsk_item_aux1 = 0u;
    fsk_item_p0 = p;
    fsk_last_struct_sid = 0u;
    fsk_item_excl[0] = fsk_item_excl[1] = fsk_item_excl[2] = 0u;
    for (uint32_t i = 0u; i < 3u; i += 1u) fsk_item_t0[i] = fsk_rd(i);
}

static __attribute__((noinline)) void fsk_pr_enter(void)
{
    if (__builtin_expect(fsk_pc[0] == NULL, 0)) fsk_init();
    fsk_pr_ev_start = fsk_ev_n;
    fsk_pr_listed_sub[0] = fsk_pr_listed_sub[1] = fsk_pr_listed_sub[2] = 0u;
    for (uint32_t i = 0u; i < 3u; i += 1u) fsk_pr_t0[i] = fsk_rd(i);
}

static __attribute__((noinline)) void fsk_pr_leave(uint32_t p_start, uint32_t p_end)
{
    uint64_t c[3], rem[3];
    for (uint32_t i = 0u; i < 3u; i += 1u) c[i] = fsk_rd(i);
    for (uint32_t i = 0u; i < 3u; i += 1u)
    {
        const int64_t v = (int64_t)(c[i] - fsk_pr_t0[i] - fsk_pr_listed_sub[i] - fsk_ovh[i]);
        rem[i] = v > 0 ? (uint64_t)v : 0u;
    }
    uint32_t fast_n = 0u;
    for (uint32_t i = fsk_pr_ev_start; i < fsk_ev_n; i += 1u)
    {
        if (fsk_evs[i].kind == FR_PHRASE_PROTO || fsk_evs[i].kind == FR_PHRASE_TYPEDEF)
        {
            fast_n += 1u;
        }
    }
    if (fast_n == 0u)
    {
        const uint32_t rk = (p_end > p_start) ? FR_PHRASE_LISTED_OVH : FR_PHRASE_REJECT;
        fsk_push_ev(rk, 0u, 0u, 0u, p_end >= p_start ? (p_end - p_start) : 0u, rem[0], rem[1], rem[2]);
    }
    else
    {
        // Distribute fast-loop cycles across the branchless fast-path items in this run (preserving exact total).
        uint64_t acc[3] = { 0u, 0u, 0u };
        uint32_t seen = 0u;
        for (uint32_t i = fsk_pr_ev_start; i < fsk_ev_n; i += 1u)
        {
            if (fsk_evs[i].kind == FR_PHRASE_PROTO || fsk_evs[i].kind == FR_PHRASE_TYPEDEF)
            {
                seen += 1u;
                uint64_t s[3];
                for (uint32_t k = 0u; k < 3u; k += 1u)
                {
                    s[k] = (seen == fast_n) ? (rem[k] - acc[k]) : (rem[k] / fast_n);
                    acc[k] += s[k];
                }
                fsk_evs[i].insns = s[0];
                fsk_evs[i].cyc = s[1];
                fsk_evs[i].bmiss = s[2];
            }
        }
    }
}

static __attribute__((noinline)) void fsk_listed_enter(uint32_t p)
{
    fsk_li_kind = FR_LISTED_REJECT;
    fsk_li_id = 0u;
    fsk_li_aux0 = 0u;
    fsk_li_p0 = p;
    for (uint32_t i = 0u; i < 3u; i += 1u) fsk_li_t0[i] = fsk_rd(i);
}

static __attribute__((noinline)) void fsk_listed_leave(uint32_t next)
{
    uint64_t c[3], d[3];
    for (uint32_t i = 0u; i < 3u; i += 1u) c[i] = fsk_rd(i);
    for (uint32_t i = 0u; i < 3u; i += 1u)
    {
        const uint64_t raw = c[i] - fsk_li_t0[i];
        fsk_pr_listed_sub[i] += raw;
        const int64_t v = (int64_t)(raw - fsk_ovh[i]);
        d[i] = v > 0 ? (uint64_t)v : 0u;
    }
    const uint32_t toks = (next > fsk_li_p0) ? (next - fsk_li_p0) : 0u;
    fsk_push_ev(fsk_li_kind, fsk_li_id, fsk_li_aux0, 0u, toks, d[0], d[1], d[2]);
}

// Count wf_inl_store_body calls/tokens without nested rdpmc (avoids inflating listed_inline_unref cycles).
static inline void fsk_sub_inl_note(uint32_t body_toks)
{
    fsk_sub_inl_store_n += 1u;
    fsk_sub_inl_store[0] += body_toks;
}

static uint32_t fsk_classify_slow(const uint8_t* k, uint32_t p)
{
    uint32_t q = p;
    bool td = false;
    while (k[q] == WF_TOK_KW_TYPEDEF || k[q] == WF_TOK_KW_CONST || k[q] == WF_TOK_KW_VOLATILE ||
           k[q] == WF_TOK_KW_EXTENSION || k[q] == WF_TOK_KW_STATIC || k[q] == WF_TOK_KW_EXTERN)
    {
        td = td || (k[q] == WF_TOK_KW_TYPEDEF);
        q += 1u;
    }
    const uint8_t a = k[q];
    bool body = false;
    if (a == WF_TOK_KW_STRUCT || a == WF_TOK_KW_UNION || a == WF_TOK_KW_ENUM)
    {
        uint32_t w = q + 1u;
        while (k[w] == WF_TOK_KW_ATTRIBUTE)
        {
            uint32_t d = 0u;
            w += 1u;
            do
            {
                d += k[w] == WF_TOK_LPAREN ? 1u : 0u;
                d -= k[w] == WF_TOK_RPAREN ? 1u : 0u;
                w += 1u;
            }
            while (d != 0u);
        }
        if (k[w] == WF_TOK_IDENT) w += 1u;
        body = (k[w] == WF_TOK_LBRACE);
    }
    if (td)
    {
        return body ? (a == WF_TOK_KW_ENUM ? FR_TD_ENUM_DEF : FR_TD_STRUCT_DEF) : FR_TD_OTHER;
    }
    if (body)
    {
        return a == WF_TOK_KW_ENUM ? FR_ENUM_DEF : FR_STRUCT_DEF;
    }
    return FR_MISC_REQ;
}

static inline void fsk_add_bucket(uint32_t b, const FskEvent* e)
{
    fsk_b_n[b] += 1u;
    fsk_b_toks[b] += e->toks;
    fsk_b_v[b][0] += e->insns;
    fsk_b_v[b][1] += e->cyc;
    fsk_b_v[b][2] += e->bmiss;
}

// Resolve every recorded file-scope event at TU end (right after wf_emit_referenced_inlines_cold, before wf_build_elf).
static __attribute__((noinline)) void fsk_unit_resolve(const WfEngine* eng)
{
    if (fsk_pc[0] == NULL) return;
    fsk_units += 1u;
    const uint32_t scnt = eng->sym_count;
    uint8_t* const sym_ref = (uint8_t*)malloc(scnt + 1u);
    memset(sym_ref, 0, scnt + 1u);
    for (uint32_t i = 0u; i < eng->reloc_count; i += 1u)
    {
        const uint32_t s = eng->relocs[i].sym_idx;
        if (s < scnt) sym_ref[s] = 1u;
    }
    for (uint32_t i = 0u; i < eng->data_reloc_count; i += 1u)
    {
        const uint32_t s = eng->data_relocs[i].sym_idx;
        if (s < scnt) sym_ref[s] = 1u;
    }
    for (uint32_t i = 0u; i < eng->init_other.reloc_count; i += 1u)
    {
        const uint32_t s = eng->init_other.relocs[i].sym_idx;
        if (s < scnt) sym_ref[s] = 1u;
    }
    for (uint32_t i = 0u; i < eng->tls_reloc_count; i += 1u)
    {
        const uint32_t s = eng->tls_relocs[i].sym_idx;
        if (s < scnt) sym_ref[s] = 1u;
    }
    for (uint32_t i = 0u; i < eng->sym_alias_count; i += 1u)
    {
        const uint32_t tid = eng->sym_aliases[i].target_id;
        if (tid < eng->ident_cap)
        {
            const uint32_t s = eng->ident_sym_idx[tid];
            if (s < scnt) sym_ref[s] = 1u;
        }
    }
    for (uint32_t i = 0u; i < eng->keep_fn_count && i < 32u; i += 1u)
    {
        const uint32_t tid = eng->keep_fn_ids[i];
        if (tid < eng->ident_cap)
        {
            const uint32_t s = eng->ident_sym_idx[tid];
            if (s < scnt) sym_ref[s] = 1u;
        }
    }

    const uint32_t icap = eng->ident_cap;
    const WfDeferredInline* const defs = (const WfDeferredInline*)eng->inl_defs;
    for (uint32_t i = 0u; i < fsk_ev_n; i += 1u)
    {
        const FskEvent* const e = &fsk_evs[i];
        const uint32_t id = e->name_id;
        const uint32_t sym = (id != 0u && id < icap) ? eng->ident_sym_idx[id] : 0u;
        const bool pmat = (id != 0u && id < fsk_proto_mat_cap && fsk_proto_mat_gen[id] == fsk_unit_gen);
        const bool aiu = (id != 0u && id < fsk_ai_used_cap && fsk_ai_used_gen[id] == fsk_unit_gen);
        const bool rref = (sym != 0u && sym < scnt && sym_ref[sym] != 0u);
        switch (e->kind)
        {
            case FR_PHRASE_PROTO:
                fsk_add_bucket((sym != 0u || aiu || pmat) ? FB_PHRASE_PROTO_REF : FB_PHRASE_PROTO_UNREF, e);
                break;
            case FR_PHRASE_TYPEDEF:
                fsk_add_bucket(FB_PHRASE_TYPEDEF, e);
                break;
            case FR_PHRASE_REJECT:
                fsk_add_bucket(FB_PHRASE_REJECT, e);
                break;
            case FR_PHRASE_LISTED_OVH:
                fsk_add_bucket(FB_PHRASE_LISTED_OVH, e);
                break;
            case FR_LISTED_INLINE:
            {
                const bool used = (defs != NULL && e->aux0 < eng->inl_def_count && defs[e->aux0].emitted) || aiu;
                fsk_add_bucket(used ? FB_LISTED_INLINE_REF : FB_LISTED_INLINE_UNREF, e);
                break;
            }
            case FR_LISTED_PROTO:
                fsk_add_bucket((sym != 0u || aiu || pmat) ? FB_LISTED_PROTO_REF : FB_LISTED_PROTO_UNREF, e);
                break;
            case FR_LISTED_EXT_OBJ:
                fsk_add_bucket(rref ? FB_LISTED_EXT_OBJ_REF : FB_LISTED_EXT_OBJ_UNREF, e);
                break;
            case FR_LISTED_REJECT:
                fsk_add_bucket(FB_LISTED_REJECT, e);
                break;
            case FR_TD_STRUCT_FAST:
                fsk_add_bucket(FB_TD_STRUCT_FAST, e);
                break;
            case FR_LOWER_PROTO_LAZY:
                fsk_add_bucket((sym != 0u || aiu || pmat) ? FB_LOWER_PROTO_LAZY_REF : FB_LOWER_PROTO_LAZY_UNREF, e);
                break;
            case FR_LOWER_PROTO_EAGER:
                fsk_add_bucket((sym != 0u || aiu || pmat) ? FB_LOWER_PROTO_EAGER_REF : FB_LOWER_PROTO_EAGER_UNREF, e);
                break;
            case FR_LOWER_INLINE:
            {
                const bool used = (defs != NULL && e->aux0 < eng->inl_def_count && defs[e->aux0].emitted) || aiu;
                fsk_add_bucket(used ? FB_LOWER_INLINE_REF : FB_LOWER_INLINE_UNREF, e);
                break;
            }
            case FR_FN_DEF_HDR:
            {
                const bool is_static = (e->aux1 & 1u) != 0u;
                const bool emitted = (sym != 0u && sym < scnt && eng->syms[sym].shndx != 0u) || aiu;
                fsk_add_bucket((!is_static || emitted) ? FB_FN_DEF_HDR_REF : FB_FN_DEF_HDR_UNREF, e);
                break;
            }
            case FR_STRUCT_DEF:
            case FR_TD_STRUCT_DEF:
            {
                const uint32_t s0 = e->aux0 + 1u;
                const uint32_t s1 = e->aux1 <= eng->struct_count ? e->aux1 : eng->struct_count;
                bool any_lazy_still = false;
                bool any_lazy_mat = false;
                for (uint32_t sid = s0; sid <= s1; sid += 1u)
                {
                    if (eng->structs[sid].has_lazy) any_lazy_still = true;
                    else if (sid < fsk_struct_mat_cap && fsk_struct_mat_gen[sid] == fsk_unit_gen) any_lazy_mat = true;
                }
                if (e->kind == FR_STRUCT_DEF)
                {
                    fsk_add_bucket(any_lazy_still ? FB_STRUCT_LAZY_UNREF : (any_lazy_mat ? FB_STRUCT_LAZY_MAT : FB_STRUCT_EAGER), e);
                }
                else
                {
                    fsk_add_bucket(any_lazy_still ? FB_TD_STRUCT_LAZY_UNREF : (any_lazy_mat ? FB_TD_STRUCT_LAZY_MAT : FB_TD_STRUCT_EAGER), e);
                }
                break;
            }
            case FR_ENUM_DEF:
                fsk_add_bucket(FB_ENUM_DEF, e);
                break;
            case FR_TD_ENUM_DEF:
                fsk_add_bucket(FB_TD_ENUM_DEF, e);
                break;
            case FR_TD_OTHER:
                fsk_add_bucket(FB_TD_OTHER, e);
                break;
            case FR_OBJ_DECL:
            {
                const bool is_extern_decl = (sym == 0u) || (sym < scnt && eng->syms[sym].shndx == SHN_UNDEF);
                const bool is_static = (sym != 0u && sym < scnt && eng->syms[sym].bind == STB_LOCAL) || ((e->aux1 & 1u) != 0u);
                if (is_extern_decl && (e->aux1 & 2u) != 0u)
                {
                    fsk_add_bucket(rref ? FB_OBJ_EXTERN_REF : FB_OBJ_EXTERN_UNREF, e);
                }
                else if (is_static)
                {
                    fsk_add_bucket(rref ? FB_OBJ_DEF_STATIC_REF : FB_OBJ_DEF_STATIC_UNREF, e);
                }
                else
                {
                    fsk_add_bucket(FB_OBJ_DEF_EXTERN, e);
                }
                break;
            }
            case FR_STREAM_INIT:
            {
                const bool is_static = (e->aux1 & 1u) != 0u || (sym != 0u && sym < scnt && eng->syms[sym].bind == STB_LOCAL);
                if (is_static)
                {
                    fsk_add_bucket(rref ? FB_STREAM_INIT_STATIC_REF : FB_STREAM_INIT_STATIC_UNREF, e);
                }
                else
                {
                    fsk_add_bucket(FB_STREAM_INIT_EXTERN, e);
                }
                break;
            }
            case FR_TILE_OVERHEAD:
                fsk_add_bucket(FB_TILE_OVERHEAD, e);
                break;
            default:
                fsk_add_bucket(FB_MISC_REQ, e);
                break;
        }
    }
    free(sym_ref);
    fsk_ev_n = 0u;
    fsk_unit_gen += 1u;
}

static __attribute__((noinline)) void fsk_report(const WfEngine* eng)
{
    (void)eng;
    if (fsk_pc[0] == NULL) return;
    uint64_t all[3];
    for (uint32_t i = 0u; i < 3u; i += 1u) all[i] = fsk_rd(i) - fsk_start_all[i];
    uint64_t sum[3] = { 0u, 0u, 0u };
    for (uint32_t b = 0u; b < FB_COUNT; b += 1u)
    {
        if (fsk_b_n[b] != 0u)
        {
            fprintf(stderr, "FS6506\t%s\t%lu\t%lu\t%lu\t%lu\t%lu\n",
                    fsk_bucket_name[b],
                    (unsigned long)fsk_b_n[b],
                    (unsigned long)fsk_b_toks[b],
                    (unsigned long)fsk_b_v[b][0],
                    (unsigned long)fsk_b_v[b][1],
                    (unsigned long)fsk_b_v[b][2]);
            for (uint32_t k = 0u; k < 3u; k += 1u) sum[k] += fsk_b_v[b][k];
        }
    }
    fprintf(stderr, "FS6506_SUB\tinl_store_in_listed\t%lu\t0\t%lu\t%lu\t%lu\n",
            (unsigned long)fsk_sub_inl_store_n,
            (unsigned long)fsk_sub_inl_store[0],
            (unsigned long)fsk_sub_inl_store[1],
            (unsigned long)fsk_sub_inl_store[2]);
    fprintf(stderr, "FS6506_META\tSUM_BUCKETS\t%lu\t0\t%lu\t%lu\t%lu\n",
            (unsigned long)fsk_units, (unsigned long)sum[0], (unsigned long)sum[1], (unsigned long)sum[2]);
    fprintf(stderr, "FS6506_META\tFS_TOTAL\t%lu\t0\t%lu\t%lu\t%lu\n",
            (unsigned long)fsk_units, (unsigned long)fsk_fs_total[0], (unsigned long)fsk_fs_total[1], (unsigned long)fsk_fs_total[2]);
    fprintf(stderr, "FS6506_META\tALL_USER\t%lu\t0\t%lu\t%lu\t%lu\n",
            (unsigned long)fsk_units, (unsigned long)all[0], (unsigned long)all[1], (unsigned long)all[2]);
    fprintf(stderr, "FS6506_META\tMAT_COUNTS\t%lu\t%lu\t0\t0\t0\n",
            (unsigned long)fsk_proto_mat_total, (unsigned long)fsk_struct_mat_total);
}
