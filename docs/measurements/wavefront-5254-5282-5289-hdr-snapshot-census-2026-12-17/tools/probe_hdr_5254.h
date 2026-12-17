// Disposable measurement-only probe for buster14a/buster #5254, #5282, #5289 census.
// Never committed to buster14a/buster; lives in ~/buster-fast-bench/census-5254-5282-5289/.
#ifndef BUSTER_PROBE_HDR_5254_H
#define BUSTER_PROBE_HDR_5254_H

#include <linux/perf_event.h>
#include <sys/ioctl.h>

enum WfHdrOrig
{
    WF_ORIG_MAIN = 0u,
    WF_ORIG_HDR  = 1u,
    WF_ORIG_INCC = 2u,
};

enum WfXStg
{
    WF_XSTG_INIT       = 0u,
    WF_XSTG_READ       = 1u,
    WF_XSTG_INCIO_HDR  = 2u,
    WF_XSTG_INCIO_INCC = 3u,
    WF_XSTG_LEX_MAIN   = 4u,
    WF_XSTG_LEX_HDR    = 5u,
    WF_XSTG_LEX_INCC   = 6u,
    WF_XSTG_INT_MAIN   = 7u,
    WF_XSTG_INT_HDR    = 8u,
    WF_XSTG_INT_INCC   = 9u,
    WF_XSTG_PP_MAIN    = 10u,
    WF_XSTG_PP_HDR     = 11u,
    WF_XSTG_PP_INCC    = 12u,
    WF_XSTG_ST_MAIN    = 13u,
    WF_XSTG_ST_HDR     = 14u,
    WF_XSTG_ST_INCC    = 15u,
    WF_XSTG_ST_TMP     = 16u,
    WF_XSTG_FS_MAIN    = 17u,
    WF_XSTG_FS_HDR     = 18u,
    WF_XSTG_FS_INCC    = 19u,
    WF_XSTG_FB_MAIN    = 20u,
    WF_XSTG_FB_HDR     = 21u,
    WF_XSTG_FB_INCC    = 22u,
    WF_XSTG_ENC_MAIN   = 23u,
    WF_XSTG_ENC_HDR    = 24u,
    WF_XSTG_ENC_INCC   = 25u,
    WF_XSTG_ELF_WRITE  = 26u,
    WF_XSTG_OTHER      = 27u,
    WF_XSTG_COUNT      = 28u,
};

static const char* const g_wf_xstg_names[WF_XSTG_COUNT] = {
    "INIT", "READ", "INCIO_HDR", "INCIO_INCC",
    "LEX_MAIN", "LEX_HDR", "LEX_INCC",
    "INT_MAIN", "INT_HDR", "INT_INCC",
    "PP_MAIN", "PP_HDR", "PP_INCC",
    "ST_MAIN", "ST_HDR", "ST_INCC", "ST_TMP",
    "FS_MAIN", "FS_HDR", "FS_INCC",
    "FB_MAIN", "FB_HDR", "FB_INCC",
    "ENC_MAIN", "ENC_HDR", "ENC_INCC",
    "ELF_WRITE", "OTHER",
};

typedef struct WfHdrSnap WfHdrSnap;
struct WfHdrSnap
{
    bool captured;
    // Frontend / ident / T1 / macro / PP
    uint32_t ident_count;
    uint32_t ident_delta;
    uint32_t str_pool_used;
    uint64_t ident_spell_bytes;      // sum(ident_str_len[1..N] + 1)
    uint64_t ident_spell_src_bytes;  // subset with BUSTER_WF_IDENT_SRC_BIT
    uint64_t src_arena_hdr_bytes;    // sum of unique .h src bytes loaded so far
    uint32_t t1s_live;
    uint32_t t1s_occ_sets;
    uint64_t t1s_cap_bytes;
    uint32_t t1m_live;
    uint32_t t1m_occ_sets;
    uint64_t t1m_cap_bytes;
    uint32_t t1l_live;
    uint64_t t1l_cap_bytes;
    uint32_t l2_live;
    uint32_t l2_occ_sets;
    uint64_t l2_cap_bytes;
    uint32_t macro_count;
    uint32_t macro_delta;
    uint32_t pp_tok_used;
    uint32_t pp_param_used;
    uint32_t pp_hs_used;
    uint32_t pp_flat_dep_used;
    uint32_t pp_plan_dep_used;
    uint32_t pp_tmpl_used;
    uint32_t pp_bc_used;
    uint32_t mac_fast_id_live;
    uint32_t defined_bloom_nz;
    uint32_t i64_count;
    uint32_t f64_count;
    uint32_t hdr_cache_count;
    uint64_t hdr_exp_toks;
    // Backend / FILE_SCOPE decl & type tables
    uint32_t binds_live;
    uint32_t tag_struct_live;
    uint32_t ty_extra_live;
    uint32_t ident_sym_live;
    uint32_t sym_count;
    uint32_t struct_count;
    uint32_t struct_field_count;
    uint32_t members_live_slots;
    uint32_t members_occ_sets;
    uint64_t members_cap_bytes;
    uint32_t arr_count;
    uint32_t fn_sig_count;
    uint32_t fn_sig_ext_used;
    uint32_t lazy_proto_count;
    uint32_t lazy_struct_live;
    uint32_t lazy_tok_used;
    uint32_t inl_def_count;
    uint32_t inl_param_used;
    uint32_t inl_tok_used;
};

typedef struct WfHdrProbe WfHdrProbe;
struct WfHdrProbe
{
    bool perf_on;
    bool audit_on;
    bool warm_mode;
    const char* perf_out_path;
    const char* audit_out_path;
    const char* hdrlist_out_path;
    const char* unit_label;

    // 4-event hardware/software PMU group
    int fds[4];
    uint32_t num_events;
    uint32_t cur_stg;
    uint64_t prev_val[4];
    uint64_t prev_en;
    uint64_t prev_rn;
    uint64_t stg_val[WF_XSTG_COUNT][4];
    uint64_t stg_en[WF_XSTG_COUNT];
    uint64_t stg_rn[WF_XSTG_COUNT];
    uint64_t transitions;
    uint64_t t_start_ns;
    uint64_t t_end_ns;

    // Origin tracking arrays (kept outside WfEngine to preserve exact WfEngine layout)
    uint8_t tile_origin[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD];
    uint8_t defer_origin[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD];
    uint8_t qfn_origin[BUSTER_WF_MAX_QFN];
    uint8_t inl_origin[65536u];
    uint8_t cur_fe_origin;
    uint8_t cur_fs_origin;
    uint8_t cur_fn_origin;
    uint8_t stream_init_origin;
    uint8_t last_spill_origin;

    // Audit counters
    bool saw_any_hdr;
    bool saw_any_hdr_tok;
    bool saw_non_hdr_fe;
    bool saw_non_hdr_fs;
    bool saw_first_fn;
    uint64_t inc_visits[3];
    uint64_t raw_lex_bytes[3];
    uint64_t pre_pp_toks[3];
    uint64_t exp_toks[3];
    uint64_t exp_toks_hdr_pre;
    uint64_t exp_toks_hdr_late;
    uint64_t fs_items[3];
    uint64_t fn_defs[3];
    uint64_t fn_emitted[3];
    uint64_t struct_pure_tiles;
    uint64_t struct_mixed_tiles;
    uint64_t mixed_lex_chunks; // invariant check: must stay 0

    // Snapshots
    WfHdrSnap snap_fe_pre;
    WfHdrSnap snap_fs_pre;
    WfHdrSnap snap_first_fn;
    WfHdrSnap snap_end;
};

static WfHdrProbe g_wf_hdr_probe;

static inline bool wf_hdr_path_is_c(const uint8_t* p, uint32_t len)
{
    return len >= 2u && p[len - 2u] == '.' && (p[len - 1u] == 'c' || p[len - 1u] == 'C');
}

static inline uint8_t wf_hdr_cur_origin(const WfEngine* eng)
{
    uint8_t orig = WF_ORIG_MAIN;
    if (eng->inc_depth > 0u)
    {
        const WfIncFrame* const fr = &eng->inc_stack[eng->inc_depth];
        const uint8_t* const p = eng->src_arena + fr->file_path_off;
        orig = wf_hdr_path_is_c(p, fr->file_path_len) ? WF_ORIG_INCC : WF_ORIG_HDR;
    }
    return orig;
}

static inline uint8_t wf_hdr_guess_inc_origin(const WfEngine* eng, uint64_t q, uint64_t next)
{
    const uint8_t* const src = eng->src;
    uint64_t p = q;
    while (p < next && (src[p] == ' ' || src[p] == '\t'))
    {
        p += 1u;
    }
    uint8_t orig = WF_ORIG_HDR;
    if (p < next && (src[p] == '"' || src[p] == '<'))
    {
        const uint8_t close_ch = src[p] == '<' ? '>' : '"';
        p += 1u;
        const uint64_t s = p;
        while (p < next && src[p] != close_ch && src[p] != '\n')
        {
            p += 1u;
        }
        if (wf_hdr_path_is_c(src + s, (uint32_t)(p - s)))
        {
            orig = WF_ORIG_INCC;
        }
    }
    return orig;
}

static inline uint64_t wf_hdr_raw_clock_ns(void)
{
    struct timespec ts;
    (void)syscall(SYS_clock_gettime, CLOCK_MONOTONIC_RAW, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

BUSTER_WF_COLD
static bool wf_xperf_open_cold(bool cold_mode)
{
    WfHdrProbe* const hp = &g_wf_hdr_probe;
    struct perf_event_attr a[4];
    memset(a, 0, sizeof(a));
    for (uint32_t i = 0u; i < 4u; i += 1u)
    {
        a[i].size = sizeof(a[0]);
        a[i].disabled = (i == 0u) ? 1u : 0u;
        a[i].exclude_hv = 1u;
        a[i].read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING | PERF_FORMAT_GROUP;
    }
    if (cold_mode)
    {
        a[0].type = PERF_TYPE_HARDWARE; a[0].config = PERF_COUNT_HW_CPU_CYCLES; a[0].exclude_kernel = 1u;
        a[1].type = PERF_TYPE_HARDWARE; a[1].config = PERF_COUNT_HW_CPU_CYCLES; a[1].exclude_user = 1u;
        a[2].type = PERF_TYPE_HARDWARE; a[2].config = PERF_COUNT_HW_INSTRUCTIONS; a[2].exclude_kernel = 1u;
        a[3].type = PERF_TYPE_SOFTWARE; a[3].config = PERF_COUNT_SW_PAGE_FAULTS_MIN;
    }
    else
    {
        a[0].type = PERF_TYPE_HARDWARE; a[0].config = PERF_COUNT_HW_CPU_CYCLES; a[0].exclude_kernel = 1u;
        a[1].type = PERF_TYPE_HARDWARE; a[1].config = PERF_COUNT_HW_INSTRUCTIONS; a[1].exclude_kernel = 1u;
        a[2].type = PERF_TYPE_HARDWARE; a[2].config = PERF_COUNT_HW_BRANCH_INSTRUCTIONS; a[2].exclude_kernel = 1u;
        a[3].type = PERF_TYPE_HARDWARE; a[3].config = PERF_COUNT_HW_BRANCH_MISSES; a[3].exclude_kernel = 1u;
    }
    hp->num_events = 4u;
    hp->cur_stg = WF_XSTG_COUNT;
    hp->transitions = 0u;
    memset(hp->stg_val, 0, sizeof(hp->stg_val));
    memset(hp->stg_en, 0, sizeof(hp->stg_en));
    memset(hp->stg_rn, 0, sizeof(hp->stg_rn));
    memset(hp->prev_val, 0, sizeof(hp->prev_val));
    hp->prev_en = 0u;
    hp->prev_rn = 0u;
    hp->fds[0] = (int)syscall(SYS_perf_event_open, &a[0], 0, -1, -1, 0);
    bool ok = hp->fds[0] >= 0;
    for (uint32_t i = 1u; i < 4u; i += 1u)
    {
        hp->fds[i] = ok ? (int)syscall(SYS_perf_event_open, &a[i], 0, -1, hp->fds[0], 0) : -1;
        if (hp->fds[i] < 0)
        {
            ok = false;
        }
    }
    if (ok)
    {
        (void)syscall(SYS_ioctl, hp->fds[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
        (void)syscall(SYS_ioctl, hp->fds[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
        uint64_t buf[7];
        if (read(hp->fds[0], buf, sizeof(buf)) == (ssize_t)sizeof(buf))
        {
            hp->prev_en = buf[1];
            hp->prev_rn = buf[2];
            for (uint32_t i = 0u; i < 4u; i += 1u)
            {
                hp->prev_val[i] = buf[3u + i];
            }
        }
        hp->t_start_ns = wf_hdr_raw_clock_ns();
        hp->perf_on = true;
    }
    else
    {
        for (int i = 3; i >= 0; i -= 1)
        {
            if (hp->fds[i] >= 0)
            {
                (void)close(hp->fds[i]);
                hp->fds[i] = -1;
            }
        }
    }
    return ok;
}

BUSTER_WF_PRESERVE_COLD
static void wf_xperf_switch_cold(uint32_t new_stg)
{
    WfHdrProbe* const hp = &g_wf_hdr_probe;
    if (hp->perf_on && hp->fds[0] >= 0)
    {
        uint64_t buf[7];
        if (read(hp->fds[0], buf, sizeof(buf)) == (ssize_t)sizeof(buf))
        {
            const uint32_t cur = hp->cur_stg;
            if (cur < WF_XSTG_COUNT)
            {
                hp->stg_en[cur] += buf[1] - hp->prev_en;
                hp->stg_rn[cur] += buf[2] - hp->prev_rn;
                for (uint32_t i = 0u; i < 4u; i += 1u)
                {
                    hp->stg_val[cur][i] += buf[3u + i] - hp->prev_val[i];
                }
            }
            hp->prev_en = buf[1];
            hp->prev_rn = buf[2];
            for (uint32_t i = 0u; i < 4u; i += 1u)
            {
                hp->prev_val[i] = buf[3u + i];
            }
            hp->transitions += 1u;
        }
        hp->cur_stg = new_stg;
    }
}

static inline uint32_t wf_xperf_push(uint32_t new_stg)
{
    uint32_t prev = WF_XSTG_COUNT;
    if (__builtin_expect(g_wf_hdr_probe.perf_on, 0))
    {
        prev = g_wf_hdr_probe.cur_stg;
        if (prev != new_stg)
        {
            wf_xperf_switch_cold(new_stg);
        }
    }
    return prev;
}

static inline void wf_xperf_pop(uint32_t prev_stg)
{
    if (__builtin_expect(g_wf_hdr_probe.perf_on, 0))
    {
        if (g_wf_hdr_probe.cur_stg != prev_stg)
        {
            wf_xperf_switch_cold(prev_stg);
        }
    }
}

static inline uint32_t wf_xperf_map_stg(uint32_t stg)
{
    uint32_t out = WF_XSTG_OTHER;
    switch (stg)
    {
        case WF_STG_READ:       out = WF_XSTG_READ; break;
        case WF_STG_LEX:        out = WF_XSTG_LEX_MAIN + g_wf_hdr_probe.cur_fe_origin; break;
        case WF_STG_INTERN:     out = WF_XSTG_INT_MAIN + g_wf_hdr_probe.cur_fe_origin; break;
        case WF_STG_PP:         out = WF_XSTG_PP_MAIN + g_wf_hdr_probe.cur_fe_origin; break;
        case WF_STG_STRUCT:     out = WF_XSTG_ST_TMP; break;
        case WF_STG_FILE_SCOPE: out = WF_XSTG_FS_MAIN + g_wf_hdr_probe.cur_fs_origin; break;
        case WF_STG_FUNC_BODY:  out = WF_XSTG_FB_MAIN + g_wf_hdr_probe.cur_fn_origin; break;
        case WF_STG_ENCODE:     out = WF_XSTG_ENC_MAIN + g_wf_hdr_probe.cur_fn_origin; break;
        case WF_STG_ELF_WRITE:  out = WF_XSTG_ELF_WRITE; break;
        default:                out = WF_XSTG_OTHER; break;
    }
    return out;
}

BUSTER_WF_COLD
static void wf_xperf_close_cold(void)
{
    WfHdrProbe* const hp = &g_wf_hdr_probe;
    if (hp->perf_on && hp->fds[0] >= 0)
    {
        wf_xperf_switch_cold(WF_XSTG_COUNT);
        hp->t_end_ns = wf_hdr_raw_clock_ns();
        (void)syscall(SYS_ioctl, hp->fds[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
        hp->perf_on = false;
        for (int i = 3; i >= 0; i -= 1)
        {
            if (hp->fds[i] >= 0)
            {
                (void)close(hp->fds[i]);
                hp->fds[i] = -1;
            }
        }
    }
}

BUSTER_WF_COLD
static void wf_hdr_distribute_struct_cold(uint32_t lower_end)
{
    WfHdrProbe* const hp = &g_wf_hdr_probe;
    uint32_t c[3] = { 0u, 0u, 0u };
    for (uint32_t i = 0u; i < lower_end; i += 1u)
    {
        const uint8_t o = hp->tile_origin[i];
        if (o < 3u)
        {
            c[o] += 1u;
        }
    }
    uint32_t nz = (c[0] != 0u) + (c[1] != 0u) + (c[2] != 0u);
    if (nz <= 1u)
    {
        hp->struct_pure_tiles += 1u;
    }
    else
    {
        hp->struct_mixed_tiles += 1u;
    }
    if (hp->perf_on && lower_end > 0u)
    {
        uint32_t dom = 0u;
        if (c[1] > c[dom]) { dom = 1u; }
        if (c[2] > c[dom]) { dom = 2u; }
        for (uint32_t e = 0u; e < 4u; e += 1u)
        {
            const uint64_t d = hp->stg_val[WF_XSTG_ST_TMP][e];
            hp->stg_val[WF_XSTG_ST_TMP][e] = 0u;
            uint64_t rem = d;
            for (uint32_t o = 0u; o < 3u; o += 1u)
            {
                if (o != dom && c[o] > 0u)
                {
                    const uint64_t share = (d * (uint64_t)c[o]) / (uint64_t)lower_end;
                    hp->stg_val[WF_XSTG_ST_MAIN + o][e] += share;
                    rem -= share;
                }
            }
            hp->stg_val[WF_XSTG_ST_MAIN + dom][e] += rem;
        }
        const uint64_t den = hp->stg_en[WF_XSTG_ST_TMP];
        const uint64_t drn = hp->stg_rn[WF_XSTG_ST_TMP];
        hp->stg_en[WF_XSTG_ST_TMP] = 0u;
        hp->stg_rn[WF_XSTG_ST_TMP] = 0u;
        hp->stg_en[WF_XSTG_ST_MAIN + dom] += den;
        hp->stg_rn[WF_XSTG_ST_MAIN + dom] += drn;
    }
}

BUSTER_WF_COLD
static void wf_hdr_capture_snap_cold(const WfEngine* eng, WfHdrSnap* out)
{
    memset(out, 0, sizeof(*out));
    out->captured = true;
    out->ident_count = eng->ident_count;
#ifdef BUSTER_WF_BAKED_IDENT_COUNT
    out->ident_delta = eng->ident_count > BUSTER_WF_BAKED_IDENT_COUNT ? (eng->ident_count - BUSTER_WF_BAKED_IDENT_COUNT) : 0u;
#else
    out->ident_delta = eng->ident_count;
#endif
    out->str_pool_used = eng->str_pool_used;
    uint64_t spell_b = 0u;
    uint64_t spell_src_b = 0u;
    uint32_t mfid_live = 0u;
    uint32_t binds_live = 0u;
    uint32_t tag_live = 0u;
    uint32_t tyex_live = 0u;
    uint32_t sym_live = 0u;
    for (uint32_t id = 1u; id <= eng->ident_count; id += 1u)
    {
        const uint32_t l = (uint32_t)eng->ident_str_len[id];
        spell_b += (uint64_t)l + 1u;
        if ((eng->ident_str_off[id] & BUSTER_WF_IDENT_SRC_BIT) != 0u)
        {
            spell_src_b += (uint64_t)l + 1u;
        }
        if (eng->mac_fast_id != NULL && eng->mac_fast_id[id].fast_tag != 0u)
        {
            mfid_live += 1u;
        }
        if (eng->binds[id] != 0u)
        {
            binds_live += 1u;
        }
        if (eng->tag_struct_id[id] != 0u)
        {
            tag_live += 1u;
        }
        if (eng->ident_ty_extra[id] != 0u)
        {
            tyex_live += 1u;
        }
        if (eng->ident_sym_idx[id] != 0u)
        {
            sym_live += 1u;
        }
    }
    out->ident_spell_bytes = spell_b;
    out->ident_spell_src_bytes = spell_src_b;
    out->mac_fast_id_live = mfid_live;
    out->binds_live = binds_live;
    out->tag_struct_live = tag_live;
    out->ty_extra_live = tyex_live;
    out->ident_sym_live = sym_live;
    out->sym_count = eng->sym_count;

    // Header raw source bytes in src_arena
    uint64_t hdr_src_b = 0u;
    for (uint32_t hi = 0u; hi < eng->hdr_cache_count; hi += 1u)
    {
        const WfHdrCacheEntry* const ce = &eng->hdr_cache[hi];
        const uint8_t* const hpth = eng->src_arena + ce->path_off;
        if (!wf_hdr_path_is_c(hpth, ce->path_len) && ce->src_end > ce->src_start)
        {
            hdr_src_b += (uint64_t)(ce->src_end - ce->src_start);
        }
    }
    out->src_arena_hdr_bytes = hdr_src_b;

    // T1S / T1M / T1L / L2 exact live slot counts & table capacities
    const uint32_t t1s_nsets = 1u << eng->t1s_shift;
    out->t1s_cap_bytes = (uint64_t)t1s_nsets * sizeof(WfT1Set8);
    if (eng->t1s_sets != NULL)
    {
        for (uint32_t s = 0u; s < t1s_nsets; s += 1u)
        {
            uint32_t occ = 0u;
            for (uint32_t w = 0u; w < 4u; w += 1u)
            {
                if (eng->t1s_sets[s].k[w] != 0u)
                {
                    occ += 1u;
                }
            }
            out->t1s_live += occ;
            if (occ > 0u) { out->t1s_occ_sets += 1u; }
        }
    }
    const uint32_t t1m_nsets = 1u << eng->t1_shift;
    out->t1m_cap_bytes = (uint64_t)t1m_nsets * sizeof(WfT1Set);
    if (eng->t1_sets != NULL)
    {
        for (uint32_t s = 0u; s < t1m_nsets; s += 1u)
        {
            uint32_t occ = 0u;
            for (uint32_t w = 0u; w < 2u; w += 1u)
            {
                if ((eng->t1_sets[s].w[w].gen & 0x7fffu) == eng->t1_gen)
                {
                    occ += 1u;
                }
            }
            out->t1m_live += occ;
            if (occ > 0u) { out->t1m_occ_sets += 1u; }
        }
    }
    const uint32_t t1l_n = eng->t1l_mask + 1u;
    out->t1l_cap_bytes = (uint64_t)t1l_n * sizeof(WfT1LongEntry);
    if (eng->t1_long != NULL)
    {
        for (uint32_t s = 0u; s < t1l_n; s += 1u)
        {
            if ((eng->t1_long[s].gen & 0x7fffu) == eng->t1_gen)
            {
                out->t1l_live += 1u;
            }
        }
    }
    out->l2_cap_bytes = (uint64_t)BUSTER_WF_L2_SETS * sizeof(WfL2Set);
    if (eng->l2_idents != NULL)
    {
        for (uint32_t s = 0u; s < BUSTER_WF_L2_SETS; s += 1u)
        {
            uint32_t occ = 0u;
            for (uint32_t w = 0u; w < 8u; w += 1u)
            {
                if (eng->l2_idents[s].id_len[w] != 0u)
                {
                    occ += 1u;
                }
            }
            out->l2_live += occ;
            if (occ > 0u) { out->l2_occ_sets += 1u; }
        }
    }

    // Macro / PP state
    out->macro_count = eng->macro_count;
#ifdef BUSTER_WF_BAKED_MACRO_COUNT
    out->macro_delta = eng->macro_count > BUSTER_WF_BAKED_MACRO_COUNT ? (eng->macro_count - BUSTER_WF_BAKED_MACRO_COUNT) : 0u;
#else
    out->macro_delta = eng->macro_count;
#endif
    out->pp_tok_used = eng->pp_tok_used;
    out->pp_param_used = eng->pp_param_used;
    out->pp_hs_used = eng->pp_hs_used;
    out->pp_flat_dep_used = eng->pp_flat_dep_used;
    out->pp_plan_dep_used = eng->pp_plan_dep_used;
    out->pp_tmpl_used = eng->pp_tmpl_used;
    out->pp_bc_used = eng->pp_bc_used;
    for (uint32_t w = 0u; w < 512u; w += 1u)
    {
        if (eng->defined_bloom[w] != 0u) { out->defined_bloom_nz += 1u; }
    }
    out->i64_count = eng->i64_count;
    out->f64_count = eng->f64_count;
    out->hdr_cache_count = eng->hdr_cache_count;
    out->hdr_exp_toks = g_wf_hdr_probe.exp_toks[WF_ORIG_HDR];

    // Structs / fields / members / arrays / sigs / lazy / inl
    out->struct_count = eng->struct_count;
    out->struct_field_count = eng->struct_field_count;
    out->members_cap_bytes = (uint64_t)BUSTER_WF_MEMB_SETS * sizeof(WfMemberSet);
    if (eng->members != NULL)
    {
        for (uint32_t s = 0u; s < BUSTER_WF_MEMB_SETS; s += 1u)
        {
            uint32_t occ = 0u;
            for (uint32_t w = 0u; w < 4u; w += 1u)
            {
                if (eng->members[s].full_key[w] != 0u)
                {
                    occ += 1u;
                }
            }
            out->members_live_slots += occ;
            if (occ > 0u) { out->members_occ_sets += 1u; }
        }
    }
    out->arr_count = eng->arr_count;
    out->fn_sig_count = eng->fn_sig_count;
    out->fn_sig_ext_used = eng->fn_sig_ext_used;
    out->lazy_proto_count = eng->lazy_proto_count;
    uint32_t ls_live = 0u;
    for (uint32_t sid = 1u; sid <= eng->struct_count; sid += 1u)
    {
        if (eng->structs[sid].has_lazy || (eng->lazy_structs != NULL && eng->lazy_structs[sid].tok_len > 0u))
        {
            ls_live += 1u;
        }
    }
    out->lazy_struct_live = ls_live;
    out->lazy_tok_used = eng->lazy_tok_used;
    out->inl_def_count = eng->inl_def_count;
    out->inl_param_used = eng->inl_param_used;
    out->inl_tok_used = eng->inl_tok_used;
}

BUSTER_WF_COLD __attribute__((unused))
static void wf_hdr_write_perf_row_cold(const char* path, const char* unit)
{
    WfHdrProbe* const hp = &g_wf_hdr_probe;
    if (path == NULL || path[0] == '\0') { return; }
    // Verify 100.00% running share across every active stage
    double min_run = 100.0;
    for (uint32_t s = 0u; s < WF_XSTG_COUNT; s += 1u)
    {
        if (hp->stg_en[s] > 0u)
        {
            const double rp = 100.0 * (double)hp->stg_rn[s] / (double)hp->stg_en[s];
            if (rp < min_run) { min_run = rp; }
        }
    }
    wf_libc_need();
    bool need_hdr = (access(path, F_OK) != 0);
    FILE* const fp = fopen(path, "a");
    if (fp == NULL) { return; }
    if (need_hdr)
    {
        fprintf(fp, "unit\twall_ns\ttransitions\tmin_run_pct\tpure_st_tiles\tmixed_st_tiles\tmixed_lex_chk");
        for (uint32_t s = 0u; s < WF_XSTG_COUNT; s += 1u)
        {
            if (s == WF_XSTG_ST_TMP) { continue; }
            fprintf(fp, "\t%s_e0\t%s_e1\t%s_e2\t%s_e3", g_wf_xstg_names[s], g_wf_xstg_names[s], g_wf_xstg_names[s], g_wf_xstg_names[s]);
        }
        fprintf(fp, "\n");
    }
    fprintf(fp, "%s\t%llu\t%llu\t%.4f\t%llu\t%llu\t%llu",
            unit != NULL ? unit : "unit",
            (unsigned long long)(hp->t_end_ns - hp->t_start_ns),
            (unsigned long long)hp->transitions,
            min_run,
            (unsigned long long)hp->struct_pure_tiles,
            (unsigned long long)hp->struct_mixed_tiles,
            (unsigned long long)hp->mixed_lex_chunks);
    for (uint32_t s = 0u; s < WF_XSTG_COUNT; s += 1u)
    {
        if (s == WF_XSTG_ST_TMP) { continue; }
        fprintf(fp, "\t%llu\t%llu\t%llu\t%llu",
                (unsigned long long)hp->stg_val[s][0],
                (unsigned long long)hp->stg_val[s][1],
                (unsigned long long)hp->stg_val[s][2],
                (unsigned long long)hp->stg_val[s][3]);
    }
    fprintf(fp, "\n");
    fclose(fp);
    if (min_run < 99.99)
    {
        fprintf(stderr, "PROBE_PERF_MULTIPLEX_ERROR: min_run_pct=%.4f\n", min_run);
        _exit(2);
    }
}

BUSTER_WF_COLD
static void wf_hdr_write_snap_fields(FILE* fp, const WfHdrSnap* s)
{
    fprintf(fp,
            "\t%u\t%u\t%u\t%u\t%llu\t%llu\t%llu"
            "\t%u\t%u\t%llu\t%u\t%u\t%llu\t%u\t%llu\t%u\t%u\t%llu"
            "\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%llu"
            "\t%u\t%u\t%u\t%u\t%u"
            "\t%u\t%u\t%u\t%u\t%llu"
            "\t%u\t%u\t%u\t%u\t%u\t%u"
            "\t%u\t%u\t%u",
            s->captured ? 1u : 0u,
            s->ident_count, s->ident_delta, s->str_pool_used,
            (unsigned long long)s->ident_spell_bytes,
            (unsigned long long)s->ident_spell_src_bytes,
            (unsigned long long)s->src_arena_hdr_bytes,
            s->t1s_live, s->t1s_occ_sets, (unsigned long long)s->t1s_cap_bytes,
            s->t1m_live, s->t1m_occ_sets, (unsigned long long)s->t1m_cap_bytes,
            s->t1l_live, (unsigned long long)s->t1l_cap_bytes,
            s->l2_live, s->l2_occ_sets, (unsigned long long)s->l2_cap_bytes,
            s->macro_count, s->macro_delta, s->pp_tok_used, s->pp_param_used,
            s->pp_hs_used, s->pp_flat_dep_used, s->pp_plan_dep_used,
            s->pp_tmpl_used, s->pp_bc_used, s->mac_fast_id_live, s->defined_bloom_nz,
            s->i64_count, s->f64_count, s->hdr_cache_count, (unsigned long long)s->hdr_exp_toks,
            s->binds_live, s->tag_struct_live, s->ty_extra_live, s->ident_sym_live, s->sym_count,
            s->struct_count, s->struct_field_count, s->members_live_slots, s->members_occ_sets,
            (unsigned long long)s->members_cap_bytes,
            s->arr_count, s->fn_sig_count, s->fn_sig_ext_used,
            s->lazy_proto_count, s->lazy_struct_live, s->lazy_tok_used,
            s->inl_def_count, s->inl_param_used, s->inl_tok_used);
}

BUSTER_WF_COLD __attribute__((unused))
static void wf_hdr_write_audit_row_cold(const WfEngine* eng, const char* path, const char* hdrlist_path, const char* unit)
{
    wf_libc_need();
    WfHdrProbe* const hp = &g_wf_hdr_probe;
    // Count unique .h vs .c in hdr_cache
    uint32_t uniq_h = 0u, uniq_h_sys = 0u, uniq_c = 0u;
    uint64_t uniq_h_bytes = 0u, uniq_c_bytes = 0u;
    FILE* hfp = NULL;
    if (hdrlist_path != NULL && hdrlist_path[0] != '\0')
    {
        hfp = fopen(hdrlist_path, "a");
    }
    for (uint32_t i = 0u; i < eng->hdr_cache_count; i += 1u)
    {
        const WfHdrCacheEntry* const ce = &eng->hdr_cache[i];
        const uint8_t* const p = eng->src_arena + ce->path_off;
        const uint32_t plen = ce->path_len;
        const uint64_t fsz = ce->src_end > ce->src_start ? (uint64_t)(ce->src_end - ce->src_start) : 0u;
        const bool is_c = wf_hdr_path_is_c(p, plen);
        const bool is_sys = ce->dir_idx >= eng->inc_sys_start;
        if (is_c)
        {
            uniq_c += 1u;
            uniq_c_bytes += fsz;
        }
        else
        {
            uniq_h += 1u;
            if (is_sys) { uniq_h_sys += 1u; }
            uniq_h_bytes += fsz;
            if (hfp != NULL)
            {
                fprintf(hfp, "%s\t%.*s\t%llu\t%u\t%u\n",
                        unit != NULL ? unit : "unit", (int)plen, (const char*)p,
                        (unsigned long long)fsz, ce->dir_idx, is_sys ? 1u : 0u);
            }
        }
    }
    if (hfp != NULL) { fclose(hfp); }

    if (path == NULL || path[0] == '\0') { return; }
    bool need_hdr = (access(path, F_OK) != 0);
    FILE* const fp = fopen(path, "a");
    if (fp == NULL) { return; }
    if (need_hdr)
    {
        fprintf(fp,
                "unit\tsnap_kind\tsrc_len\tuniq_h\tuniq_h_sys\tuniq_h_bytes\tuniq_c\tuniq_c_bytes"
                "\tinc_vis_h\tinc_vis_c\traw_lex_main\traw_lex_h\traw_lex_c"
                "\tprepp_main\tprepp_h\tprepp_c\texp_main\texp_h\texp_c\texp_h_pre\texp_h_late"
                "\tfs_items_main\tfs_items_h\tfs_items_c\tfn_defs_main\tfn_defs_h\tfn_defs_c\tfn_emit_main\tfn_emit_h\tfn_emit_c"
                "\tcap\tident_cnt\tident_delta\tstr_pool_used\tident_spell_b\tident_spell_src_b\tsrc_arena_h_b"
                "\tt1s_live\tt1s_occ\tt1s_cap_b\tt1m_live\tt1m_occ\tt1m_cap_b\tt1l_live\tt1l_cap_b\tl2_live\tl2_occ\tl2_cap_b"
                "\tmac_cnt\tmac_delta\tpp_tok\tpp_param\tpp_hs\tpp_fdep\tpp_pdep\tpp_tmpl\tpp_bc\tmac_fast_id\tbloom_nz\ti64\tf64\thdr_cache\thdr_exp_toks"
                "\tbinds_live\ttag_live\ttyex_live\tsym_id_live\tsym_cnt"
                "\tstructs\tsfields\tmemb_slots\tmemb_occ\tmemb_cap_b"
                "\tarrs\tfn_sigs\tfn_sig_ext\tlazy_protos\tlazy_structs\tlazy_toks"
                "\tinl_defs\tinl_params\tinl_toks\n");
    }
    const char* const kinds[4] = { "FE_PRE", "FS_PRE", "FIRST_FN", "UNIT_END" };
    const WfHdrSnap* const snaps[4] = { &hp->snap_fe_pre, &hp->snap_fs_pre, &hp->snap_first_fn, &hp->snap_end };
    for (uint32_t k = 0u; k < 4u; k += 1u)
    {
        fprintf(fp,
                "%s\t%s\t%llu\t%u\t%u\t%llu\t%u\t%llu"
                "\t%llu\t%llu\t%llu\t%llu\t%llu"
                "\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu"
                "\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu",
                unit != NULL ? unit : "unit", kinds[k],
                (unsigned long long)eng->src_len,
                uniq_h, uniq_h_sys, (unsigned long long)uniq_h_bytes,
                uniq_c, (unsigned long long)uniq_c_bytes,
                (unsigned long long)hp->inc_visits[WF_ORIG_HDR],
                (unsigned long long)hp->inc_visits[WF_ORIG_INCC],
                (unsigned long long)hp->raw_lex_bytes[WF_ORIG_MAIN],
                (unsigned long long)hp->raw_lex_bytes[WF_ORIG_HDR],
                (unsigned long long)hp->raw_lex_bytes[WF_ORIG_INCC],
                (unsigned long long)hp->pre_pp_toks[WF_ORIG_MAIN],
                (unsigned long long)hp->pre_pp_toks[WF_ORIG_HDR],
                (unsigned long long)hp->pre_pp_toks[WF_ORIG_INCC],
                (unsigned long long)hp->exp_toks[WF_ORIG_MAIN],
                (unsigned long long)hp->exp_toks[WF_ORIG_HDR],
                (unsigned long long)hp->exp_toks[WF_ORIG_INCC],
                (unsigned long long)hp->exp_toks_hdr_pre,
                (unsigned long long)hp->exp_toks_hdr_late,
                (unsigned long long)hp->fs_items[WF_ORIG_MAIN],
                (unsigned long long)hp->fs_items[WF_ORIG_HDR],
                (unsigned long long)hp->fs_items[WF_ORIG_INCC],
                (unsigned long long)hp->fn_defs[WF_ORIG_MAIN],
                (unsigned long long)hp->fn_defs[WF_ORIG_HDR],
                (unsigned long long)hp->fn_defs[WF_ORIG_INCC],
                (unsigned long long)hp->fn_emitted[WF_ORIG_MAIN],
                (unsigned long long)hp->fn_emitted[WF_ORIG_HDR],
                (unsigned long long)hp->fn_emitted[WF_ORIG_INCC]);
        wf_hdr_write_snap_fields(fp, snaps[k]);
        fprintf(fp, "\n");
    }
    fclose(fp);
}

BUSTER_WF_COLD
static void wf_hdr_reset_unit_cold(void)
{
    WfHdrProbe* const hp = &g_wf_hdr_probe;
    hp->cur_fn_origin = WF_ORIG_MAIN;
    hp->stream_init_origin = WF_ORIG_MAIN;
    hp->last_spill_origin = WF_ORIG_MAIN;
    hp->saw_any_hdr = false;
    hp->saw_any_hdr_tok = false;
    hp->saw_non_hdr_fe = false;
    hp->saw_non_hdr_fs = false;
    hp->saw_first_fn = false;
    memset(hp->inc_visits, 0, sizeof(hp->inc_visits));
    memset(hp->raw_lex_bytes, 0, sizeof(hp->raw_lex_bytes));
    memset(hp->pre_pp_toks, 0, sizeof(hp->pre_pp_toks));
    memset(hp->exp_toks, 0, sizeof(hp->exp_toks));
    hp->exp_toks_hdr_pre = 0u;
    hp->exp_toks_hdr_late = 0u;
    memset(hp->fs_items, 0, sizeof(hp->fs_items));
    memset(hp->fn_defs, 0, sizeof(hp->fn_defs));
    memset(hp->fn_emitted, 0, sizeof(hp->fn_emitted));
    memset(&hp->snap_fe_pre, 0, sizeof(hp->snap_fe_pre));
    memset(&hp->snap_fs_pre, 0, sizeof(hp->snap_fs_pre));
    memset(&hp->snap_first_fn, 0, sizeof(hp->snap_first_fn));
    memset(&hp->snap_end, 0, sizeof(hp->snap_end));
}

#endif
