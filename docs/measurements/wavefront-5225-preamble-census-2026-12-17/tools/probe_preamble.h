// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Measurement-only probe header for #5225 & #5216 (preamble pool coverage, miss reasons,
// stage cycles, warm reset dirty/watermark audit, restore copy/skip breakdown, and PMU counters).
// Zero behavioral changes to Wavefront Engine; all state lives outside WfEngine.
#ifndef PROBE_PREAMBLE_H
#define PROBE_PREAMBLE_H

#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

typedef struct ProbePClock ProbePClock;
struct ProbePClock
{
    int fd;
    struct perf_event_mmap_page* pc;
    bool use_rdpmc;
    uint64_t t0_cyc;
    uint64_t t0_tsc;
};

static ProbePClock g_pp_clk = { .fd = -1, .pc = NULL, .use_rdpmc = false };

static inline uint64_t probe_p_rdtscp(void)
{
    uint32_t lo = 0u, hi = 0u, aux = 0u;
    __asm__ volatile("lfence\n\trdtscp" : "=a"(lo), "=d"(hi), "=c"(aux) :: "memory");
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static inline uint64_t probe_p_rdpmc(uint32_t idx)
{
    uint32_t lo = 0u, hi = 0u;
    __asm__ volatile("lfence\n\trdpmc" : "=a"(lo), "=d"(hi) : "c"(idx) : "memory");
    return ((uint64_t)hi << 32) | (uint64_t)lo;
}

static inline uint64_t probe_p_cycles(void)
{
    if (__builtin_expect(g_pp_clk.use_rdpmc, 1))
    {
        struct perf_event_mmap_page* const pc = g_pp_clk.pc;
        uint32_t seq;
        uint64_t val = 0u;
        do
        {
            seq = __atomic_load_n(&pc->lock, __ATOMIC_ACQUIRE);
            const uint32_t idx = pc->index;
            const int64_t off = pc->offset;
            const uint32_t width = pc->pmc_width;
            if (idx != 0u)
            {
                uint64_t pmc = probe_p_rdpmc(idx - 1u);
                pmc = (uint64_t)((int64_t)(pmc << (64u - width)) >> (64u - width));
                val = (uint64_t)(off + (int64_t)pmc);
            }
            else
            {
                val = (uint64_t)off;
            }
        } while (__atomic_load_n(&pc->lock, __ATOMIC_ACQUIRE) != seq || (seq & 1u) != 0u);
        return val;
    }
    return probe_p_rdtscp();
}

enum
{
    PROBE_PMU_OFF = 0,
    PROBE_PMU_RESET_L1 = 1,
    PROBE_PMU_RESET_L2 = 2,
    PROBE_PMU_RESTORE_L1 = 3,
    PROBE_PMU_RESTORE_L2 = 4,
};

typedef struct ProbePmuGroup ProbePmuGroup;
struct ProbePmuGroup
{
    int mode;
    int fds[4];
    const char* names[4];
    uint64_t calls;
    bool ok;
};

static ProbePmuGroup g_pp_pmu = { .mode = PROBE_PMU_OFF, .fds = { -1, -1, -1, -1 }, .ok = false };

static void probe_p_pmu_init(const char* mode_str)
{
    g_pp_pmu.mode = PROBE_PMU_OFF;
    g_pp_pmu.ok = false;
    g_pp_pmu.calls = 0u;
    if (mode_str == NULL || mode_str[0] == '\0' || strcmp(mode_str, "off") == 0)
    {
        return;
    }
    if (strcmp(mode_str, "reset_l1") == 0) g_pp_pmu.mode = PROBE_PMU_RESET_L1;
    else if (strcmp(mode_str, "reset_l2") == 0) g_pp_pmu.mode = PROBE_PMU_RESET_L2;
    else if (strcmp(mode_str, "restore_l1") == 0) g_pp_pmu.mode = PROBE_PMU_RESTORE_L1;
    else if (strcmp(mode_str, "restore_l2") == 0) g_pp_pmu.mode = PROBE_PMU_RESTORE_L2;
    else return;

    const bool is_l1 = (g_pp_pmu.mode == PROBE_PMU_RESET_L1 || g_pp_pmu.mode == PROBE_PMU_RESTORE_L1);
    struct perf_event_attr attrs[4];
    memset(attrs, 0, sizeof(attrs));
    for (int i = 0; i < 4; i += 1)
    {
        attrs[i].size = sizeof(struct perf_event_attr);
        attrs[i].exclude_kernel = 1;
        attrs[i].exclude_hv = 1;
        attrs[i].disabled = (i == 0) ? 1 : 0;
        if (i == 0)
        {
            attrs[i].read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
        }
    }
    attrs[0].type = PERF_TYPE_HARDWARE;
    attrs[0].config = PERF_COUNT_HW_CPU_CYCLES;
    g_pp_pmu.names[0] = "cycles:u";
    if (is_l1)
    {
        attrs[1].type = PERF_TYPE_HARDWARE;
        attrs[1].config = PERF_COUNT_HW_INSTRUCTIONS;
        g_pp_pmu.names[1] = "instructions:u";
        attrs[2].type = PERF_TYPE_HW_CACHE;
        attrs[2].config = (PERF_COUNT_HW_CACHE_L1D) | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_ACCESS << 16);
        g_pp_pmu.names[2] = "L1D-loads:u";
        attrs[3].type = PERF_TYPE_HW_CACHE;
        attrs[3].config = (PERF_COUNT_HW_CACHE_L1D) | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16);
        g_pp_pmu.names[3] = "L1D-load-misses:u";
    }
    else
    {
        attrs[1].type = PERF_TYPE_RAW;
        attrs[1].config = 0xf864u; // l2_cache_req_stat.dc_access_in_l2
        g_pp_pmu.names[1] = "l2_dc_access:u";
        attrs[2].type = PERF_TYPE_RAW;
        attrs[2].config = 0x0864u; // l2_cache_req_stat.ls_rd_blk_c (L2 DC miss)
        g_pp_pmu.names[2] = "l2_dc_miss:u";
        attrs[3].type = PERF_TYPE_RAW;
        attrs[3].config = 0x0964u; // l2_cache_req_stat.ic_dc_miss_in_l2
        g_pp_pmu.names[3] = "l2_ic_dc_miss:u";
    }

    int leader = -1;
    bool ok = true;
    for (int i = 0; i < 4; i += 1)
    {
        const int fd = (int)wf_sys_call6(SYS_perf_event_open, (long)&attrs[i], 0, -1, leader, 0, 0);
        if (fd < 0)
        {
            ok = false;
            break;
        }
        g_pp_pmu.fds[i] = fd;
        if (i == 0) leader = fd;
    }
    g_pp_pmu.ok = ok;
}

static inline void probe_p_pmu_begin(int target_is_restore)
{
    if (__builtin_expect(g_pp_pmu.ok, 0))
    {
        const bool match = target_is_restore
            ? (g_pp_pmu.mode == PROBE_PMU_RESTORE_L1 || g_pp_pmu.mode == PROBE_PMU_RESTORE_L2)
            : (g_pp_pmu.mode == PROBE_PMU_RESET_L1 || g_pp_pmu.mode == PROBE_PMU_RESET_L2);
        if (match)
        {
            g_pp_pmu.calls += 1u;
            (void)wf_sys_call3(SYS_ioctl, g_pp_pmu.fds[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
        }
    }
}

static inline void probe_p_pmu_end(int target_is_restore)
{
    if (__builtin_expect(g_pp_pmu.ok, 0))
    {
        const bool match = target_is_restore
            ? (g_pp_pmu.mode == PROBE_PMU_RESTORE_L1 || g_pp_pmu.mode == PROBE_PMU_RESTORE_L2)
            : (g_pp_pmu.mode == PROBE_PMU_RESET_L1 || g_pp_pmu.mode == PROBE_PMU_RESET_L2);
        if (match)
        {
            (void)wf_sys_call3(SYS_ioctl, g_pp_pmu.fds[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
        }
    }
}

static void probe_p_clock_init(void)
{
    // Only open standalone rdpmc cycles counter when PMU group is OFF (so we never exceed 4 PMU counters!).
    if (g_pp_pmu.mode == PROBE_PMU_OFF)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof(attr));
        attr.type = PERF_TYPE_HARDWARE;
        attr.size = sizeof(attr);
        attr.config = PERF_COUNT_HW_CPU_CYCLES;
        attr.exclude_kernel = 1;
        attr.exclude_hv = 1;
        const int fd = (int)wf_sys_call6(SYS_perf_event_open, (long)&attr, 0, -1, -1, 0, 0);
        if (fd >= 0)
        {
            void* const m = wf_sys_mmap(NULL, 4096u, PROT_READ, MAP_SHARED, fd, 0);
            if (m != MAP_FAILED)
            {
                struct perf_event_mmap_page* const pc = (struct perf_event_mmap_page*)m;
                if (pc->cap_user_rdpmc && pc->index != 0u)
                {
                    g_pp_clk.fd = fd;
                    g_pp_clk.pc = pc;
                    g_pp_clk.use_rdpmc = true;
                }
                else
                {
                    (void)wf_sys_munmap(m, 4096u);
                    (void)wf_sys_close(fd);
                }
            }
            else
            {
                (void)wf_sys_close(fd);
            }
        }
    }
    g_pp_clk.t0_cyc = probe_p_cycles();
    g_pp_clk.t0_tsc = probe_p_rdtscp();
}

typedef struct ProbePreambleState ProbePreambleState;
struct ProbePreambleState
{
    bool enabled;
    bool pmu_only;
    const char* out_dir;
    FILE* f_units;
    FILE* f_restores;
    FILE* f_resets;
    FILE* f_dirs;

    uint32_t cur_unit_idx;
    bool in_main_reset;
    bool in_cap_compile;
    bool in_cap_chain_restore;

    // Saved post-preamble watermarks (to audit O(dirty) sticky reset #5216)
    uint32_t pre_bind_dirty_hwm;
    uint32_t pre_sym_dirty_hwm;
    uint32_t pre_tag_dirty_hwm;
    uint32_t pre_ty_extra_dirty_hwm;
    uint32_t pre_lazy_proto_hwm;
    uint32_t pre_arr_hwm;
    uint32_t pre_hdr_ang_hwm;
    uint32_t pre_memb_dirty_hwm;
    uint32_t prev_hoist_cnt;
    uint32_t first_mac_mut_line;
    uint32_t first_pmut_line;
    uint32_t first_pmut_bit;

    // Per-unit stage cycle accumulator (via wf_perf_push/pop hook)
    uint32_t cur_stg;
    uint64_t cur_stg_t0;
    uint64_t stg_cyc[16];
    uint64_t hdr_fe_cyc;
    uint64_t cur_full_hdr_end;

    // Per-unit reset timings
    uint64_t rst_total;
    uint64_t rst_mac_scatter;
    uint64_t rst_bitsets;
    uint64_t rst_members;
    uint64_t rst_dirty_lists;
    uint64_t rst_sections;
    uint64_t rst_proto_arr_hdr;
    uint64_t rst_predef_snap;

    // Per-unit preamble timings & state
    uint64_t cyc_scan;
    uint64_t cyc_cap_chain_restore;
    uint64_t cyc_cap_compile;
    uint64_t cyc_cap_pack;
    uint64_t cyc_restore;
    uint64_t cyc_compile;
    uint64_t cyc_write_elf;
    uint64_t tsc_unit_start;

    int32_t cur_prev_ent_id;
    int32_t cur_ent_id;
    bool cur_same_ent;
    bool cur_pre_mac_clean;
    uint32_t cur_pmut;
    bool cur_cap_live;
    bool cur_did_restore;
    bool cur_did_capture;
    bool cur_did_capture_refused;
    const char* cur_refusal_reason;
    bool cur_did_chain;
    int32_t cur_chain_parent_id;
    uint32_t cur_scan_blen;
    uint32_t cur_scan_lines;
    uint32_t cur_matched_lines;
    uint32_t cur_hoist_cnt;
    bool cur_hoist_ok;
    bool cur_quoted;
    const char* cur_action;
    const char* cur_scan_stop;
    char cur_hoist_failed_name[128];

    // Last restore common-prefix info
    uint32_t last_prev_lines;
    uint32_t last_cur_lines;
    uint32_t last_cp_lines;
    uint32_t last_cp_bytes;
    int32_t last_lca_ready_id;

    // Raw leading-directive scan info for current unit
    uint32_t raw_n_dirs;
    uint32_t raw_n_includes;
    uint32_t raw_n_lead_def_empty;
    uint32_t raw_n_lead_def_val;
    uint32_t raw_n_lead_def_complex;
    uint32_t raw_n_lead_other_pp;
};

static ProbePreambleState g_pp;

static inline uint32_t probe_p_stg_push(const WfEngine* eng, uint32_t new_stage)
{
    const uint32_t prev = g_pp.cur_stg;
    if (__builtin_expect(g_pp.enabled && !g_pp.pmu_only && !g_pp.in_cap_compile && prev != new_stage, 1))
    {
        const uint64_t now = probe_p_cycles();
        if (prev < 9u)
        {
            const uint64_t dt = now - g_pp.cur_stg_t0;
            g_pp.stg_cyc[prev] += dt;
            if ((prev == 1u || prev == 2u || prev == 3u) &&
                (eng->inc_depth > 0u || eng->lex_pos < g_pp.cur_full_hdr_end))
            {
                g_pp.hdr_fe_cyc += dt;
            }
        }
        g_pp.cur_stg = new_stage;
        g_pp.cur_stg_t0 = now;
    }
    return prev;
}

static inline void probe_p_stg_pop(const WfEngine* eng, uint32_t prev_stage)
{
    const uint32_t cur = g_pp.cur_stg;
    if (__builtin_expect(g_pp.enabled && !g_pp.pmu_only && !g_pp.in_cap_compile && cur != prev_stage, 1))
    {
        const uint64_t now = probe_p_cycles();
        if (cur < 9u)
        {
            const uint64_t dt = now - g_pp.cur_stg_t0;
            g_pp.stg_cyc[cur] += dt;
            if ((cur == 1u || cur == 2u || cur == 3u) &&
                (eng->inc_depth > 0u || eng->lex_pos < g_pp.cur_full_hdr_end))
            {
                g_pp.hdr_fe_cyc += dt;
            }
        }
        g_pp.cur_stg = prev_stage;
        g_pp.cur_stg_t0 = now;
    }
}

static void probe_p_init(void)
{
    memset(&g_pp, 0, sizeof(g_pp));
    g_pp.cur_stg = 9u;
    g_pp.cur_prev_ent_id = -1;
    g_pp.cur_ent_id = -1;
    g_pp.cur_chain_parent_id = -1;
    g_pp.last_lca_ready_id = -1;
    probe_p_pmu_init(getenv("PROBE_PMU_MODE"));
    probe_p_clock_init();
    const char* const dir = getenv("PROBE_PRE_DIR");
    if (dir != NULL && dir[0] != '\0')
    {
        g_pp.enabled = true;
        g_pp.out_dir = dir;
        g_pp.pmu_only = (g_pp_pmu.mode != PROBE_PMU_OFF);
        if (!g_pp.pmu_only)
        {
            char p[512];
            snprintf(p, sizeof(p), "%s/units.tsv", dir);
            g_pp.f_units = fopen(p, "wb");
            if (g_pp.f_units != NULL)
            {
                fprintf(g_pp.f_units,
                        "unit_idx\tunit_path\tsrc_bytes\taction\tent_id\tprev_ent_id\tsame_ent\t"
                        "pre_mac_clean\tpre_mut_mask\tcap_live\tdid_restore\tdid_capture\tdid_cap_refused\t"
                        "refusal_reason\tdid_chain\tchain_parent_id\tscan_blen\tscan_lines\tmatched_lines\t"
                        "trailing_lines\tquoted\thoist_cnt\thoist_ok\tscan_stop\t"
                        "raw_n_dirs\traw_n_inc\tlead_def_empty\tlead_def_val\tlead_def_complex\tlead_other_pp\tfull_hdr_end\t"
                        "prev_lines\tcur_lines\tcp_lines\tcp_bytes\tlca_ready_id\t"
                        "cyc_reset\tcyc_rst_mac\tcyc_rst_bits\tcyc_rst_memb\tcyc_rst_dirty\tcyc_rst_sec\tcyc_rst_pah\tcyc_rst_snap\t"
                        "cyc_scan\tcyc_cap_chain_rest\tcyc_cap_compile\tcyc_cap_pack\tcyc_restore\tcyc_compile\tcyc_write_elf\t"
                        "stg_read\tstg_lex\tstg_intern\tstg_pp\tstg_struct\tstg_file_scope\tstg_func_body\tstg_encode\tstg_elf_write\t"
                        "hdr_fe_cyc\ttsc_unit\n");
            }
            snprintf(p, sizeof(p), "%s/restores.tsv", dir);
            g_pp.f_restores = fopen(p, "wb");
            if (g_pp.f_restores != NULL)
            {
                fprintf(g_pp.f_restores,
                        "unit_idx\tis_cap_chain\tent_id\tprev_ent_id\tsame_ent\tpre_mac_clean\tpmut\t"
                        "snap_len\tdense_copied\tdense_skipped\tsrc_copied\tsrc_skipped\t"
                        "sp_mac_ids\tsp_bind_ids\tsp_sym_ids\tsp_tag_ids\tsp_proto_ids\tsp_bits_w\tsp_other_ids\t"
                        "hdr_ht_n\tarr_ht_n\tmemb_sets\tfield_recs\t"
                        "prev_lines\tcur_lines\tcp_lines\tcp_bytes\tlca_ready_id\t"
                        "cyc_total\tcyc_dense\tcyc_hdr_ht\tcyc_arr_ht\tcyc_sp_mac\tcyc_sp_bind\tcyc_sp_other\tcyc_other\n");
            }
            snprintf(p, sizeof(p), "%s/resets.tsv", dir);
            g_pp.f_resets = fopen(p, "wb");
            if (g_pp.f_resets != NULL)
            {
                fprintf(g_pp.f_resets,
                        "unit_idx\tpersist_idents\tuse_snap\tsnap_mac_clean\tprev_ent_id\tpre_mut_mask\tpre_mac_dirty\t"
                        "first_mac_mut_line\tfirst_pmut_line\tfirst_pmut_bit\tprev_hoist_cnt\t"
                        "ident_count\tbit_words_bytes\t"
                        "old_mac_cnt\tsnap_mc\tpre_hwm_macro\tmac_cleared_cnt\tmac_post_pre\t"
                        "bind_dirty\tbind_pre_hwm\tbind_post_pre\tbind_cleared_bytes\t"
                        "sym_dirty\tsym_pre_hwm\tsym_post_pre\tsym_cleared_bytes\t"
                        "tag_dirty\ttag_pre_hwm\ttag_post_pre\ttag_cleared_bytes\t"
                        "ty_dirty\tty_pre_hwm\tty_post_pre\tty_cleared_bytes\t"
                        "proto_cnt\tproto_pre_hwm\tproto_post_pre\t"
                        "arr_cnt\tarr_pre_hwm\tarr_post_pre\t"
                        "hdr_cnt\thdr_ang_cnt\thdr_pre_hwm\thdr_ang_pre_hwm\thdr_post_pre\t"
                        "memb_dirty\tmemb_pre_hwm\tmemb_post_pre\tmemb_l1_bits\t"
                        "rodata_z\tdata_z\ttdata_z\tbloom_bytes\t"
                        "cyc_total\tcyc_mac\tcyc_bits\tcyc_memb\tcyc_dirty\tcyc_sec\tcyc_pah\tcyc_snap\n");
            }
            snprintf(p, sizeof(p), "%s/leading_dirs.tsv", dir);
            g_pp.f_dirs = fopen(p, "wb");
            if (g_pp.f_dirs != NULL)
            {
                fprintf(g_pp.f_dirs,
                        "unit_idx\tunit_path\tdir_path\tn_dirs\tn_inc\tlead_def_empty\tlead_def_val\tlead_def_complex\tlead_other_pp\thoisted_names\thoist_fail\traw_dirs\n");
            }
        }
    }
}

static void probe_p_note_post_pre_hwms(const WfEngine* eng, uint32_t hoist_cnt)
{
    g_pp.pre_bind_dirty_hwm = eng->bind_dirty_count;
    g_pp.pre_sym_dirty_hwm = eng->sym_dirty_count;
    g_pp.pre_tag_dirty_hwm = eng->tag_dirty_count;
    g_pp.pre_ty_extra_dirty_hwm = eng->ty_extra_dirty_count;
    g_pp.pre_lazy_proto_hwm = eng->lazy_proto_count;
    g_pp.pre_arr_hwm = eng->arr_count;
    g_pp.pre_hdr_ang_hwm = eng->hdr_ang_count;
    g_pp.pre_memb_dirty_hwm = eng->memb_dirty_count;
    g_pp.prev_hoist_cnt = hoist_cnt;
    g_pp.first_mac_mut_line = 0u;
    g_pp.first_pmut_line = 0u;
    g_pp.first_pmut_bit = 0u;
}

static void probe_p_compute_common_prefix(
    const WfPrePool* pool, const WfPreEntry* prev_e, const WfPreEntry* cur_e,
    uint32_t* out_prev_lines, uint32_t* out_cur_lines, uint32_t* out_cp_lines,
    uint32_t* out_cp_bytes, int32_t* out_lca_ready_id)
{
    *out_prev_lines = 0u;
    *out_cur_lines = 0u;
    *out_cp_lines = 0u;
    *out_cp_bytes = 0u;
    *out_lca_ready_id = -1;
    if (pool == NULL || cur_e == NULL) return;
    const uint8_t* const cb = pool->store + cur_e->block_off;
    const uint32_t cl = cur_e->block_len;
    uint32_t clines = 0u;
    for (uint32_t i = 0u; i < cl; i += 1u) if (cb[i] == '\n') clines += 1u;
    *out_cur_lines = clines;
    if (prev_e == NULL) return;
    const uint8_t* const pb = pool->store + prev_e->block_off;
    const uint32_t pl = prev_e->block_len;
    uint32_t plines = 0u;
    for (uint32_t i = 0u; i < pl; i += 1u) if (pb[i] == '\n') plines += 1u;
    *out_prev_lines = plines;
    // Check directory compatibility when either uses quoted includes:
    const bool dir_ok = (prev_e->dir_len == cur_e->dir_len) &&
                        (prev_e->dir_len == 0u || memcmp(pool->store + prev_e->dir_off, pool->store + cur_e->dir_off, prev_e->dir_len) == 0);
    const uint32_t minl = pl < cl ? pl : cl;
    uint32_t cpl = 0u;
    uint32_t cpb = 0u;
    uint32_t pos = 0u;
    while (pos < minl)
    {
        uint32_t eol = pos;
        while (eol < minl && pb[eol] == cb[eol] && pb[eol] != '\n') eol += 1u;
        if (eol < minl && pb[eol] == '\n' && cb[eol] == '\n')
        {
            // If this line is a quoted #include and dirs differ, stop common prefix before it!
            const uint32_t lstart = pos;
            const uint32_t llen = eol - lstart;
            const bool is_q = (llen >= 11u && memcmp(pb + lstart, "#include \"", 10u) == 0);
            if (is_q && !dir_ok)
            {
                break;
            }
            cpl += 1u;
            cpb = eol + 1u;
            pos = eol + 1u;
        }
        else
        {
            break;
        }
    }
    *out_cp_lines = cpl;
    *out_cp_bytes = cpb;
    if (cpb > 0u)
    {
        // Check if any READY entry in pool matches exactly this prefix (cb[0..cpb])
        for (uint32_t ei = 0u; ei < pool->entry_count; ei += 1u)
        {
            const WfPreEntry* const e = &pool->entries[ei];
            if (e->state == BUSTER_WF_PRE_READY && e->block_len == cpb &&
                memcmp(pool->store + e->block_off, cb, cpb) == 0)
            {
                if (e->dir_len == 0u || (e->dir_len == cur_e->dir_len && memcmp(pool->store + e->dir_off, pool->store + cur_e->dir_off, e->dir_len) == 0))
                {
                    *out_lca_ready_id = (int32_t)ei;
                    break;
                }
            }
        }
    }
}

// Scan raw leading preprocessor directives before first non-directive C token for simulator & miss classification.
static void probe_p_scan_leading_dirs(const uint8_t* s, uint64_t n, const char* path,
                                      const uint32_t* hoist_offs, const uint32_t* hoist_lens, uint32_t hoist_cnt)
{
    g_pp.raw_n_dirs = 0u;
    g_pp.raw_n_includes = 0u;
    g_pp.raw_n_lead_def_empty = 0u;
    g_pp.raw_n_lead_def_val = 0u;
    g_pp.raw_n_lead_def_complex = 0u;
    g_pp.raw_n_lead_other_pp = 0u;
    g_pp.cur_full_hdr_end = 0u;

    char raw_buf[8192];
    uint32_t rpos = 0u;
    raw_buf[0] = '\0';

    const uint64_t lim = n < 16384u ? n : 16384u;
    uint64_t pos = 0u;
    bool seen_inc = false;
    while (pos < lim)
    {
        const uint8_t c = s[pos];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v')
        {
            pos += 1u;
        }
        else if (c == '/' && pos + 1u < lim && s[pos + 1u] == '/')
        {
            pos += 2u;
            while (pos < lim && s[pos] != '\n') pos += 1u;
            if (pos < lim) pos += 1u;
        }
        else if (c == '/' && pos + 1u < lim && s[pos + 1u] == '*')
        {
            pos += 2u;
            while (pos + 1u < lim && !(s[pos] == '*' && s[pos + 1u] == '/')) pos += 1u;
            if (pos + 1u < lim) pos += 2u; else break;
        }
        else if (c == '#')
        {
            uint64_t p = pos + 1u;
            while (p < lim && (s[p] == ' ' || s[p] == '\t')) p += 1u;
            uint64_t kw_s = p;
            while (p < lim && ((s[p] >= 'a' && s[p] <= 'z') || (s[p] >= 'A' && s[p] <= 'Z') || s[p] == '_')) p += 1u;
            const uint64_t kw_len = p - kw_s;
            // Find physical end of logical directive line (handling backslash-newline)
            uint64_t eol = p;
            while (eol < lim)
            {
                if (s[eol] == '\n')
                {
                    if (eol > pos && s[eol - 1u] == '\\') { eol += 1u; continue; }
                    if (eol > pos + 1u && s[eol - 1u] == '\r' && s[eol - 2u] == '\\') { eol += 1u; continue; }
                    break;
                }
                eol += 1u;
            }
            const uint64_t next_pos = (eol < lim) ? (eol + 1u) : lim;
            g_pp.raw_n_dirs += 1u;

            if (kw_len == 7u && memcmp(s + kw_s, "include", 7u) == 0)
            {
                while (p < eol && (s[p] == ' ' || s[p] == '\t')) p += 1u;
                const uint8_t op = p < eol ? s[p] : 0u;
                const uint8_t cl = (op == '"') ? (uint8_t)'"' : (op == '<' ? (uint8_t)'>' : 0u);
                if (cl != 0u)
                {
                    uint64_t q = p + 1u;
                    while (q < eol && s[q] != cl) q += 1u;
                    if (q < eol && q > p + 1u)
                    {
                        seen_inc = true;
                        g_pp.raw_n_includes += 1u;
                        g_pp.cur_full_hdr_end = next_pos;
                        if (rpos + 16u + (q - p) < sizeof(raw_buf))
                        {
                            if (rpos > 0u) raw_buf[rpos++] = ';';
                            rpos += (uint32_t)snprintf(raw_buf + rpos, sizeof(raw_buf) - rpos, "%s:%.*s",
                                                       op == '"' ? "IQ" : "IA", (int)(q - p - 1u), (const char*)(s + p + 1u));
                        }
                    }
                }
            }
            else if (kw_len == 6u && memcmp(s + kw_s, "define", 6u) == 0)
            {
                while (p < eol && (s[p] == ' ' || s[p] == '\t')) p += 1u;
                uint64_t ns = p;
                while (p < eol && ((s[p] >= 'a' && s[p] <= 'z') || (s[p] >= 'A' && s[p] <= 'Z') ||
                                   (s[p] >= '0' && s[p] <= '9') || s[p] == '_')) p += 1u;
                const uint64_t nl = p - ns;
                const bool fnlike = (p < eol && s[p] == '(');
                uint64_t vs = p;
                while (vs < eol && (s[vs] == ' ' || s[vs] == '\t')) vs += 1u;
                uint64_t ve = eol;
                while (ve > vs && (s[ve - 1u] == ' ' || s[ve - 1u] == '\t' || s[ve - 1u] == '\r')) ve -= 1u;
                // Trim simple // or /* */ comment tail on single line
                bool has_complex = fnlike;
                for (uint64_t ci = vs; ci < ve; ci += 1u)
                {
                    if (s[ci] == '/' && ci + 1u < ve && (s[ci + 1u] == '/' || s[ci + 1u] == '*'))
                    {
                        ve = ci;
                        while (ve > vs && (s[ve - 1u] == ' ' || s[ve - 1u] == '\t')) ve -= 1u;
                        break;
                    }
                    if (s[ci] == '\\' || s[ci] == '#' || s[ci] == '"' || s[ci] == '\'' || s[ci] == '\n')
                    {
                        has_complex = true;
                    }
                }
                const uint64_t vl = ve - vs;
                if (!seen_inc)
                {
                    if (has_complex) g_pp.raw_n_lead_def_complex += 1u;
                    else if (vl == 0u) g_pp.raw_n_lead_def_empty += 1u;
                    else g_pp.raw_n_lead_def_val += 1u;
                }
                if (rpos + 24u + nl + (vl < 48u ? vl : 48u) < sizeof(raw_buf))
                {
                    if (rpos > 0u) raw_buf[rpos++] = ';';
                    if (has_complex)
                    {
                        rpos += (uint32_t)snprintf(raw_buf + rpos, sizeof(raw_buf) - rpos, "DC:%.*s", (int)nl, (const char*)(s + ns));
                    }
                    else if (vl == 0u)
                    {
                        rpos += (uint32_t)snprintf(raw_buf + rpos, sizeof(raw_buf) - rpos, "DE:%.*s", (int)nl, (const char*)(s + ns));
                    }
                    else
                    {
                        const int vprint = (int)(vl < 48u ? vl : 48u);
                        char clean_val[64];
                        for (int vi = 0; vi < vprint; vi += 1)
                        {
                            const char ch = (char)s[vs + (uint64_t)vi];
                            clean_val[vi] = (ch == '\t' || ch == '\n' || ch == '\r' || ch == ';') ? ' ' : ch;
                        }
                        clean_val[vprint] = '\0';
                        rpos += (uint32_t)snprintf(raw_buf + rpos, sizeof(raw_buf) - rpos, "DV:%.*s=%s", (int)nl, (const char*)(s + ns), clean_val);
                    }
                }
            }
            else
            {
                if (!seen_inc) g_pp.raw_n_lead_other_pp += 1u;
                if (rpos + 20u + kw_len < sizeof(raw_buf))
                {
                    if (rpos > 0u) raw_buf[rpos++] = ';';
                    rpos += (uint32_t)snprintf(raw_buf + rpos, sizeof(raw_buf) - rpos, "O:%.*s", (int)kw_len, (const char*)(s + kw_s));
                }
            }
            pos = next_pos;
        }
        else
        {
            break;
        }
    }

    if (g_pp.f_dirs != NULL)
    {
        char dirp[512];
        const char* const sl = strrchr(path, '/');
        if (sl != NULL)
        {
            const size_t dl = (size_t)(sl - path);
            const size_t cp = dl < sizeof(dirp) - 1u ? dl : sizeof(dirp) - 1u;
            memcpy(dirp, path, cp);
            dirp[cp] = '\0';
        }
        else
        {
            dirp[0] = '\0';
        }
        char hbuf[512];
        uint32_t hp = 0u;
        hbuf[0] = '\0';
        for (uint32_t i = 0u; i < hoist_cnt; i += 1u)
        {
            if (hp + hoist_lens[i] + 4u < sizeof(hbuf))
            {
                if (hp > 0u) hbuf[hp++] = ',';
                memcpy(hbuf + hp, s + hoist_offs[i], hoist_lens[i]);
                hp += hoist_lens[i];
                hbuf[hp] = '\0';
            }
        }
        fprintf(g_pp.f_dirs, "%u\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%s\t%s\n",
                g_pp.cur_unit_idx, path, dirp,
                g_pp.raw_n_dirs, g_pp.raw_n_includes,
                g_pp.raw_n_lead_def_empty, g_pp.raw_n_lead_def_val, g_pp.raw_n_lead_def_complex, g_pp.raw_n_lead_other_pp,
                hbuf[0] ? hbuf : "-", g_pp.cur_hoist_failed_name[0] ? g_pp.cur_hoist_failed_name : "-",
                raw_buf[0] ? raw_buf : "-");
    }
}

static void probe_p_finish(void)
{
    if (!g_pp.enabled) return;
    const uint64_t t1_cyc = probe_p_cycles();
    const uint64_t t1_tsc = probe_p_rdtscp();
    char p[512];
    if (g_pp.pmu_only && g_pp_pmu.ok)
    {
        uint64_t buf[3u + 4u];
        memset(buf, 0, sizeof(buf));
        const ssize_t r = wf_sys_read(g_pp_pmu.fds[0], buf, sizeof(buf));
        const char* mname = (g_pp_pmu.mode == PROBE_PMU_RESET_L1) ? "reset_l1" :
                            (g_pp_pmu.mode == PROBE_PMU_RESET_L2) ? "reset_l2" :
                            (g_pp_pmu.mode == PROBE_PMU_RESTORE_L1) ? "restore_l1" : "restore_l2";
        snprintf(p, sizeof(p), "%s/pmu_%s.tsv", g_pp.out_dir, mname);
        FILE* const f = fopen(p, "wb");
        if (f != NULL)
        {
            const uint64_t en = buf[1];
            const uint64_t rn = buf[2];
            const double pct = (en > 0u) ? (100.0 * (double)rn / (double)en) : 0.0;
            fprintf(f, "mode\tcalls\tread_bytes\ttime_enabled_ns\ttime_running_ns\trunning_pct\t%s\t%s\t%s\t%s\n",
                    g_pp_pmu.names[0], g_pp_pmu.names[1], g_pp_pmu.names[2], g_pp_pmu.names[3]);
            fprintf(f, "%s\t%llu\t%lld\t%llu\t%llu\t%.4f\t%llu\t%llu\t%llu\t%llu\n",
                    mname, (unsigned long long)g_pp_pmu.calls, (long long)r,
                    (unsigned long long)en, (unsigned long long)rn, pct,
                    (unsigned long long)buf[3], (unsigned long long)buf[4],
                    (unsigned long long)buf[5], (unsigned long long)buf[6]);
            fclose(f);
        }
        for (int i = 0; i < 4; i += 1) if (g_pp_pmu.fds[i] >= 0) (void)wf_sys_close(g_pp_pmu.fds[i]);
    }
    else if (!g_pp.pmu_only)
    {
        snprintf(p, sizeof(p), "%s/clock_meta.tsv", g_pp.out_dir);
        FILE* const f = fopen(p, "wb");
        if (f != NULL)
        {
            fprintf(f, "clock_mode\ttotal_proc_cycles\ttotal_proc_tsc\tcyc_per_tsc\n");
            const uint64_t dc = t1_cyc - g_pp_clk.t0_cyc;
            const uint64_t dt = t1_tsc - g_pp_clk.t0_tsc;
            fprintf(f, "%s\t%llu\t%llu\t%.6f\n",
                    g_pp_clk.use_rdpmc ? "rdpmc_cycles_u" : "rdtscp_ticks",
                    (unsigned long long)dc, (unsigned long long)dt,
                    dt > 0u ? (double)dc / (double)dt : 0.0);
            fclose(f);
        }
    }
    if (g_pp.f_units != NULL) { fclose(g_pp.f_units); g_pp.f_units = NULL; }
    if (g_pp.f_restores != NULL) { fclose(g_pp.f_restores); g_pp.f_restores = NULL; }
    if (g_pp.f_resets != NULL) { fclose(g_pp.f_resets); g_pp.f_resets = NULL; }
    if (g_pp.f_dirs != NULL) { fclose(g_pp.f_dirs); g_pp.f_dirs = NULL; }
}

#endif
