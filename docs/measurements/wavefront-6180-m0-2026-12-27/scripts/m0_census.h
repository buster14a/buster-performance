// Throwaway M0 census header for #6180 (never committed to buster/main).
// Collects exact real-engine position, line-row, type-identity, variable/scope,
// M5 .eh_frame, object-size, and hugepage-slack censuses across all 8 corpora.
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>

#define M0_DBG_PLAIN_LOCAL  0x01u
#define M0_DBG_PROLOGUE_END 0x02u
#define M0_DBG_EPILOGUE_BEG 0x04u
#define M0_DBG_LINE_ZERO    0x08u

typedef struct M0EncMop
{
    uint32_t text_off;
    uint32_t pos;
    uint32_t arg;   // label_id (bit31=0 for label, bit31=1 for branch)
    uint8_t  len;
    uint8_t  flags; // M0_DBG_*
    uint8_t  is_lbl;
    uint8_t  is_br;
} M0EncMop;

typedef struct M0Event
{
    uint32_t kind;  // 0=P_REG 1=P_MEM 2=P_STK 3=L_REG 4=L_MEM 5=OPEN 6=CLOSE 7=FUNC
    uint32_t name_id;
    uint32_t pos;
    uint32_t home;
    uint32_t start;
    uint32_t store;
    uint32_t end;
} M0Event;

typedef struct M0Census
{
    // Source & lex/pp/deferred-store
    uint64_t toks_lexed;
    uint64_t special_nonpos_toks;
    uint64_t line_directives;
    uint64_t lazy_toks_total;
    uint64_t lazy_toks_fit_s8;
    uint64_t lazy_toks_escape;

    // Encoded mops buffer (dynamically grown)
    M0EncMop* mops;
    uint32_t  mop_n;
    uint32_t  mop_cap;
    uint32_t  lbl_base_offset; // monotonically increases across tile flushes to keep label IDs unique

    // Events buffer (functions, params, locals, scopes)
    M0Event*  evs;
    uint32_t  ev_n;
    uint32_t  ev_cap;

    // Function / variable / scope / edge-case counters
    uint64_t funcs_def;
    uint64_t funcs_static;
    uint64_t funcs_extern;
    uint64_t funcs_gt_2mib;
    uint64_t frames_gt_1mib;
    uint64_t max_frame_bytes;
    uint64_t names_ge_64b;
    uint64_t callee_hist[6];
    uint64_t switch_tables;
    uint64_t rbx_borrows_cpuid;
    uint64_t rbx_borrows_cx16;

    uint64_t params_total;
    uint64_t params_p_reg;
    uint64_t params_p_mem;
    uint64_t params_p_stk;
    uint64_t params_2reg_struct;
    uint64_t params_empty_struct;

    uint64_t locals_total;
    uint64_t locals_reg;
    uint64_t locals_mem;
    uint64_t locals_vla;
    uint64_t locals_static;

    uint64_t fbreg_s1; // [-64, 63]
    uint64_t fbreg_s2; // [-8192, 8191]
    uint64_t fbreg_s3; // wider

    uint64_t scopes_total;
    uint64_t scopes_nonempty;
    uint64_t scopes_empty;
    uint64_t goto_labels;

    // Used type tracking bitsets
    uint8_t* used_structs;
    uint32_t used_structs_cap;
    uint8_t* used_rows;
    uint32_t used_rows_cap;
    uint8_t* used_arrs;
    uint32_t used_arrs_cap;
    uint8_t* used_fnsigs;
    uint32_t used_fnsigs_cap;
    uint8_t* used_typedefs;
    uint32_t used_typedefs_cap;
    uint32_t used_base_mask;
    uint64_t used_ptr_count;
    uint64_t used_qual_count;

    // Deferred inline/unity function body positions
    uint32_t* inl_pos;
    uint32_t  inl_pos_n;
    uint32_t  inl_pos_cap;

    // Cur-fn tracking
    uint32_t cur_fn_ev_idx;
    uint32_t cur_fn_start_off;
    uint32_t cur_fn_prolog_end_pending;
    const char* unit_path;
} M0Census;

static M0Census g_m0;

static void m0_reset(void)
{
    const char* saved_path = g_m0.unit_path;
    free(g_m0.mops);
    free(g_m0.evs);
    free(g_m0.used_structs);
    free(g_m0.used_rows);
    free(g_m0.used_arrs);
    free(g_m0.used_fnsigs);
    free(g_m0.used_typedefs);
    free(g_m0.inl_pos);
    memset(&g_m0, 0, sizeof(g_m0));
    g_m0.unit_path = saved_path;
}

static inline uint32_t m0_push_inl_pos(const uint32_t* src, uint32_t n)
{
    if (g_m0.inl_pos_n + n > g_m0.inl_pos_cap)
    {
        uint32_t nc = g_m0.inl_pos_cap ? g_m0.inl_pos_cap * 2u : 262144u;
        while (nc < g_m0.inl_pos_n + n) nc *= 2u;
        g_m0.inl_pos = (uint32_t*)realloc(g_m0.inl_pos, (size_t)nc * 4u);
        g_m0.inl_pos_cap = nc;
    }
    uint32_t off = g_m0.inl_pos_n;
    if (src != NULL) memcpy(g_m0.inl_pos + off, src, (size_t)n * 4u);
    else memset(g_m0.inl_pos + off, 0, (size_t)n * 4u);
    g_m0.inl_pos_n += n;
    return off;
}

static inline void m0_push_mop(uint32_t text_off, uint8_t len, uint32_t pos, uint8_t flags,
                               uint8_t is_lbl, uint8_t is_br, uint32_t arg)
{
    if (g_m0.mop_n >= g_m0.mop_cap)
    {
        uint32_t nc = g_m0.mop_cap ? g_m0.mop_cap * 2u : 65536u;
        g_m0.mops = (M0EncMop*)realloc(g_m0.mops, (size_t)nc * sizeof(M0EncMop));
        g_m0.mop_cap = nc;
    }
    if (len != 0u && g_m0.cur_fn_prolog_end_pending)
    {
        flags |= M0_DBG_PROLOGUE_END;
        g_m0.cur_fn_prolog_end_pending = 0u;
    }
    g_m0.mops[g_m0.mop_n++] = (M0EncMop){
        .text_off = text_off,
        .pos = pos,
        .arg = arg,
        .len = len,
        .flags = flags,
        .is_lbl = is_lbl,
        .is_br = is_br,
    };
}

static inline uint32_t m0_push_ev(uint32_t kind, uint32_t name_id, uint32_t pos,
                                  uint32_t home, uint32_t start, uint32_t store, uint32_t end)
{
    if (g_m0.ev_n >= g_m0.ev_cap)
    {
        uint32_t nc = g_m0.ev_cap ? g_m0.ev_cap * 2u : 16384u;
        g_m0.evs = (M0Event*)realloc(g_m0.evs, (size_t)nc * sizeof(M0Event));
        g_m0.ev_cap = nc;
    }
    uint32_t idx = g_m0.ev_n++;
    g_m0.evs[idx] = (M0Event){ kind, name_id, pos, home, start, store, end };
    return idx;
}

static inline void m0_note_fbreg(int32_t off)
{
    // CFA = rbp + 16, so fbreg offset = slot - 16
    int32_t fb = off - 16;
    if (fb >= -64 && fb <= 63)
        g_m0.fbreg_s1++;
    else if (fb >= -8192 && fb <= 8191)
        g_m0.fbreg_s2++;
    else
        g_m0.fbreg_s3++;
}

static inline void m0_record_lazy_deltas(const uint32_t* pos, uint32_t n)
{
    uint32_t prev = 0u;
    for (uint32_t i = 0u; i < n; i++)
    {
        int64_t d = (int64_t)pos[i] - (int64_t)prev;
        g_m0.lazy_toks_total++;
        if (i > 0u && d >= -127 && d <= 127)
            g_m0.lazy_toks_fit_s8++;
        else
            g_m0.lazy_toks_escape++;
        prev = pos[i];
    }
}

static inline void m0_mark_bit(uint8_t** arr, uint32_t* cap, uint32_t idx)
{
    if (idx >= *cap)
    {
        uint32_t nc = *cap ? *cap : 4096u;
        while (nc <= idx) nc *= 2u;
        *arr = (uint8_t*)realloc(*arr, nc);
        memset(*arr + *cap, 0, nc - *cap);
        *cap = nc;
    }
    (*arr)[idx] = 1u;
}

static inline uint32_t m0_uleb_len(uint32_t v)
{
    uint32_t n = 1u;
    while (v >= 128u) { v >>= 7; n++; }
    return n;
}

static inline uint32_t m0_sleb_len(int32_t v)
{
    uint32_t n = 1u;
    while (v < -64 || v > 63) { v >>= 7; n++; }
    return n;
}

// Per-file newline index for fast exact (pos -> file_id, line, col) resolution
typedef struct M0FileNL
{
    uint32_t src_start;
    uint32_t src_end;
    uint32_t* nls;
    uint32_t  nl_count;
} M0FileNL;

static void m0_build_file_nl(M0FileNL* f, const uint8_t* src, uint32_t start, uint32_t end)
{
    f->src_start = start;
    f->src_end = end;
    uint32_t cap = (end > start ? (end - start) / 24u : 0u) + 64u;
    f->nls = (uint32_t*)malloc((size_t)cap * sizeof(uint32_t));
    uint32_t cnt = 0u;
    for (uint32_t i = start; i < end; i++)
    {
        if (src[i] == '\n')
        {
            if (cnt >= cap)
            {
                cap *= 2u;
                f->nls = (uint32_t*)realloc(f->nls, (size_t)cap * sizeof(uint32_t));
            }
            f->nls[cnt++] = i;
        }
    }
    f->nl_count = cnt;
}

static void m0_resolve_pos(const M0FileNL* files, uint32_t nfiles, uint32_t pos,
                           uint32_t* out_file, uint32_t* out_line, uint32_t* out_col)
{
    if (pos == 0u || nfiles == 0u)
    {
        *out_file = 0u;
        *out_line = 0u;
        *out_col = 0u;
        return;
    }
    uint32_t fi = 0u;
    if (pos >= files[0].src_end)
    {
        // Binary search or scan headers
        uint32_t lo = 1u, hi = nfiles;
        while (lo < hi)
        {
            uint32_t mid = lo + (hi - lo) / 2u;
            if (pos < files[mid].src_start) hi = mid;
            else if (pos >= files[mid].src_end) lo = mid + 1u;
            else { lo = mid; break; }
        }
        if (lo < nfiles && pos >= files[lo].src_start && pos < files[lo].src_end)
            fi = lo;
        else
        {
            // Fallback linear search in case unsorted
            fi = UINT32_MAX;
            for (uint32_t k = 0u; k < nfiles; k++)
            {
                if (pos >= files[k].src_start && pos < files[k].src_end)
                {
                    fi = k;
                    break;
                }
            }
            if (fi == UINT32_MAX)
            {
                *out_file = 0u;
                *out_line = 0u;
                *out_col = 0u;
                return;
            }
        }
    }
    const M0FileNL* f = &files[fi];
    // Lower bound: count of newlines strictly < pos
    uint32_t lo = 0u, hi = f->nl_count;
    while (lo < hi)
    {
        uint32_t mid = lo + (hi - lo) / 2u;
        if (f->nls[mid] < pos) lo = mid + 1u;
        else hi = mid;
    }
    uint32_t line = lo + 1u;
    uint32_t lstart = (lo == 0u) ? f->src_start : (f->nls[lo - 1u] + 1u);
    uint32_t col = (pos >= lstart) ? (pos - lstart + 1u) : 1u;
    *out_file = fi + 1u;
    *out_line = line;
    *out_col = col;
}

typedef struct M0PackStats
{
    uint64_t bytes;
    uint64_t alone_total;
    uint64_t alone_far_addr;
    uint64_t alone_col_gt127;
    uint64_t alone_far_line;
    uint64_t alone_both_toggle;
    uint64_t alone_file_change;
} M0PackStats;

static M0PackStats m0_pack_line_prog(const uint32_t* r_off, const uint32_t* r_file,
                                     const uint32_t* r_line, const uint32_t* r_col,
                                     const uint8_t* r_flags, const uint8_t* r_marked,
                                     uint32_t nrows, uint32_t text_end,
                                     int32_t lb, int32_t lr, bool min_adv_sleb)
{
    M0PackStats st = { 0 };
    if (nrows == 0u) return st;
    // Header estimate: ~52 B + file table (handled separately)
    // Start with DW_LNE_set_address (11 B)
    st.bytes = 11u;
    uint32_t cur_off = 0u, cur_file = 1u, cur_line = 1u, cur_col = 0u;
    uint32_t cur_marked = 1u;
    const uint32_t const_add = (255u - 13u) / (uint32_t)lr;
    for (uint32_t i = 0u; i < nrows; i++)
    {
        uint32_t f = r_file[i] ? r_file[i] : 1u;
        uint32_t l = r_line[i];
        uint32_t c = r_col[i];
        uint32_t o = r_off[i];
        uint32_t astep = o - cur_off;
        int32_t  lstep = (int32_t)l - (int32_t)cur_line;
        uint32_t want_mark = r_marked[i];
        bool toggle = (want_mark != cur_marked);
        bool fchg = (f != cur_file);
        bool cchg = (c != cur_col);
        bool has_opc = (r_flags[i] & (M0_DBG_PROLOGUE_END | M0_DBG_EPILOGUE_BEG)) != 0u;
        bool near_l = (lstep >= lb && lstep < lb + lr);
        uint32_t base_sp = (near_l ? (uint32_t)(lstep - lb) : (uint32_t)(-lb)) + 13u;
        uint32_t sp = base_sp + (uint32_t)lr * astep;
        bool far_a = (sp > 255u);
        uint32_t sp2 = far_a ? (sp - (uint32_t)lr * const_add) : sp;
        bool very_far_a = (sp2 > 255u);
        bool very_far_l = (!near_l && (lstep < -8192 || lstep > 8191));
        bool col_big = (cchg && c > 127u);
        bool both_tog = (!near_l && far_a && toggle);

        bool is_alone = fchg || very_far_a || col_big || very_far_l || both_tog;
        if (is_alone)
        {
            st.alone_total++;
            if (fchg) st.alone_file_change++;
            else if (very_far_a) st.alone_far_addr++;
            else if (col_big) st.alone_col_gt127++;
            else if (very_far_l) st.alone_far_line++;
            else if (both_tog) st.alone_both_toggle++;
        }

        if (fchg) { st.bytes += 1u + m0_uleb_len(f); cur_file = f; }
        if (toggle) { st.bytes += 1u; cur_marked = want_mark; }
        if (has_opc) { st.bytes += 1u; }
        if (cchg) { st.bytes += 1u + m0_uleb_len(c); cur_col = c; }
        if (!near_l)
        {
            if (is_alone || min_adv_sleb)
                st.bytes += 1u + m0_sleb_len(lstep);
            else
                st.bytes += 3u; // rows.c baseline padded 2B SLEB
        }
        if (very_far_a)
        {
            st.bytes += 1u + m0_uleb_len(astep) + 1u; // DW_LNS_advance_pc + special
        }
        else if (far_a)
        {
            st.bytes += 2u; // DW_LNS_const_add_pc + special
        }
        else
        {
            st.bytes += 1u; // single special opcode
        }
        cur_off = o;
        cur_line = l;
    }
    // End sequence: advance_pc(text_end - cur_off) + DW_LNE_end_sequence(3B)
    uint32_t tail = text_end >= cur_off ? (text_end - cur_off) : 0u;
    st.bytes += (tail ? (1u + m0_uleb_len(tail)) : 0u) + 3u;
    return st;
}
