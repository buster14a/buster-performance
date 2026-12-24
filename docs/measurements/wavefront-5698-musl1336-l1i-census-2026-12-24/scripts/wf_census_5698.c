// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Read-only Step 0 census probe for buster#5698: exact buster-wf-cc driver with
// per-unit (BUSTER_WF_ENABLE_TRACE=0) and per-unit-per-stage (BUSTER_WF_ENABLE_TRACE=1)
// non-multiplexed 4-PMC Zen 5 hardware counter logging via raw syscalls (zero glibc
// start-up during compilation; TSV written only after counters are stopped and closed).
#ifndef BUSTER_WF_ENABLE_TRACE
#define BUSTER_WF_ENABLE_TRACE 0
#endif
#include <buster/compiler/c_wavefront.c>
#define BUSTER_WF_CC_TOOL "buster-wf-cc"
#include "wf_cc_start.c"
#include "wf_cli.c"
#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>

static WfEngine eng;
static WfCli wf_cc_cli;

void __wrap___register_frame_info(const void* begin, void* object);
void* __wrap___deregister_frame_info(const void* begin);

void __wrap___register_frame_info(const void* begin, void* object)
{
    BUSTER_UNUSED(begin);
    BUSTER_UNUSED(object);
}

void* __wrap___deregister_frame_info(const void* begin)
{
    BUSTER_UNUSED(begin);
    return NULL;
}

static uint8_t wf_cc_prebuf[65536u + BUSTER_WF_SRC_PAD] __attribute__((aligned(4096)));

// ---------------------------------------------------------------------------
// #5698 Census Instrumentation (cold, raw syscalls during compile, zero hot/warm footprint)
// ---------------------------------------------------------------------------
typedef struct WfCensusEvSpec
{
    uint32_t type;
    uint64_t config;
    const char* name;
} WfCensusEvSpec;

typedef struct WfCensusUnitRec
{
    const char* path;
    uint64_t val[4];
    uint64_t enabled;
    uint64_t running;
    uint64_t src_bytes;
    uint64_t tokens;
    uint64_t funcs;
    uint64_t mops;
    uint64_t elf_bytes;
    uint32_t pre_mode; // 0=off/none, 1=sticky, 2=restored, 3=captured, 4=first_sight, 5=no_block, 6=refused
    uint32_t transitions;
#if BUSTER_WF_ENABLE_TRACE
    uint64_t stg_val[WF_STG_COUNT][4];
    uint64_t stg_en[WF_STG_COUNT];
    uint64_t stg_rn[WF_STG_COUNT];
#endif
} WfCensusUnitRec;

static const WfCensusEvSpec g_census_specs[3][4] = {
    {
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles_u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "insns_u" },
        { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1I | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "l1i_0x81_u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "bmiss_u" },
    },
    {
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "insns_u" },
        { PERF_TYPE_RAW, UINT64_C(0x10000188e), "ic_tag_miss_u" },
        { PERF_TYPE_RAW, UINT64_C(0x000000082), "ic_fill_l2_u" },
        { PERF_TYPE_RAW, UINT64_C(0x000000083), "ic_fill_sys_u" },
    },
    {
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles_u" },
        { PERF_TYPE_RAW, UINT64_C(0x20000048f), "op_cache_miss_u" },
        { PERF_TYPE_RAW, UINT64_C(0x1000001a0), "fe_no_ops_u" },
        { PERF_TYPE_RAW, UINT64_C(0x000000764), "l2_ic_access_u" },
    },
};

#if BUSTER_WF_ENABLE_TRACE
static const char* const g_census_stg_names[WF_STG_COUNT] = {
    "READ", "LEX", "INTERN", "PP", "STRUCT", "FILE_SCOPE", "FUNC_BODY", "ENCODE", "ELF_WRITE"
};
#endif

#define WF_CENSUS_MAX_UNITS 2048u
static WfCensusUnitRec g_census_init_rec;
static WfCensusUnitRec g_census_recs[WF_CENSUS_MAX_UNITS];
static WfPerfStages g_census_ps;
static uint64_t g_census_snap_val[4];
static uint64_t g_census_snap_en;
static uint64_t g_census_snap_rn;

BUSTER_WF_COLD
static bool wf_census_perf_open_cold(uint32_t pass_idx)
{
    bool ok = true;
    memset(&g_census_ps, 0, sizeof(g_census_ps));
    for (uint32_t i = 0u; i < BUSTER_WF_PERF_MAX_EVENTS; i += 1u)
    {
        g_census_ps.fds[i] = -1;
    }
    g_census_ps.num_events = 4u;
    g_census_ps.cur_stage = WF_STG_COUNT;
    for (uint32_t i = 0u; ok && i < 4u; i += 1u)
    {
        struct perf_event_attr attr;
        memset(&attr, 0, sizeof(attr));
        attr.size = sizeof(attr);
        attr.type = g_census_specs[pass_idx][i].type;
        attr.config = g_census_specs[pass_idx][i].config;
        attr.disabled = (i == 0u) ? 1u : 0u;
        attr.exclude_kernel = 1u;
        attr.exclude_hv = 1u;
        attr.read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
        const int gfd = (i == 0u) ? -1 : g_census_ps.fds[0];
        const long fd = wf_sys_call6(SYS_perf_event_open, (long)&attr, 0, -1, gfd, 0, 0);
        if (fd < 0)
        {
            for (uint32_t j = 0u; j < i; j += 1u)
            {
                (void)wf_sys_close(g_census_ps.fds[j]);
                g_census_ps.fds[j] = -1;
            }
            ok = false;
        }
        else
        {
            g_census_ps.fds[i] = (int)fd;
        }
    }
    if (ok)
    {
        (void)wf_sys_call3(SYS_ioctl, g_census_ps.fds[0], (long)PERF_EVENT_IOC_RESET, (long)PERF_IOC_FLAG_GROUP);
        (void)wf_sys_call3(SYS_ioctl, g_census_ps.fds[0], (long)PERF_EVENT_IOC_ENABLE, (long)PERF_IOC_FLAG_GROUP);
        uint64_t buf[3u + 4u];
        const long got = wf_sys_read_raw(g_census_ps.fds[0], buf, sizeof(buf));
        if ((size_t)got != sizeof(buf))
        {
            for (uint32_t j = 0u; j < 4u; j += 1u)
            {
                (void)wf_sys_close(g_census_ps.fds[j]);
                g_census_ps.fds[j] = -1;
            }
            ok = false;
        }
        else
        {
            g_census_ps.prev_enabled = buf[1];
            g_census_ps.prev_running = buf[2];
            g_census_snap_en = buf[1];
            g_census_snap_rn = buf[2];
            for (uint32_t i = 0u; i < 4u; i += 1u)
            {
                g_census_ps.prev_val[i] = buf[3u + i];
                g_census_snap_val[i] = buf[3u + i];
            }
            g_census_ps.active = true;
        }
    }
    return ok;
}

BUSTER_WF_COLD
static void wf_census_perf_close_cold(void)
{
    if (g_census_ps.fds[0] >= 0)
    {
        (void)wf_sys_call3(SYS_ioctl, g_census_ps.fds[0], (long)PERF_EVENT_IOC_DISABLE, (long)PERF_IOC_FLAG_GROUP);
    }
    for (uint32_t i = 0u; i < 4u; i += 1u)
    {
        if (g_census_ps.fds[i] >= 0)
        {
            (void)wf_sys_close(g_census_ps.fds[i]);
            g_census_ps.fds[i] = -1;
        }
    }
    g_census_ps.active = false;
}

BUSTER_WF_COLD
static void wf_census_snapshot_cold(WfCensusUnitRec* rec)
{
#if BUSTER_WF_ENABLE_TRACE
    if (eng.perf_stages != NULL)
    {
        wf_perf_switch_cold(&eng, WF_STG_COUNT);
        rec->enabled = g_census_ps.prev_enabled - g_census_snap_en;
        rec->running = g_census_ps.prev_running - g_census_snap_rn;
        for (uint32_t i = 0u; i < 4u; i += 1u)
        {
            rec->val[i] = g_census_ps.prev_val[i] - g_census_snap_val[i];
            g_census_snap_val[i] = g_census_ps.prev_val[i];
        }
        g_census_snap_en = g_census_ps.prev_enabled;
        g_census_snap_rn = g_census_ps.prev_running;
        rec->transitions = (uint32_t)g_census_ps.transitions;
        for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
        {
            rec->stg_en[s] = g_census_ps.stage_enabled[s];
            rec->stg_rn[s] = g_census_ps.stage_running[s];
            g_census_ps.stage_enabled[s] = 0u;
            g_census_ps.stage_running[s] = 0u;
            for (uint32_t i = 0u; i < 4u; i += 1u)
            {
                rec->stg_val[s][i] = g_census_ps.stage_val[s][i];
                g_census_ps.stage_val[s][i] = 0u;
            }
        }
        g_census_ps.transitions = 0u;
    }
    else
#endif
    {
        uint64_t buf[3u + 4u];
        const long got = wf_sys_read_raw(g_census_ps.fds[0], buf, sizeof(buf));
        if ((size_t)got == sizeof(buf))
        {
            rec->enabled = buf[1] - g_census_snap_en;
            rec->running = buf[2] - g_census_snap_rn;
            for (uint32_t i = 0u; i < 4u; i += 1u)
            {
                rec->val[i] = buf[3u + i] - g_census_snap_val[i];
                g_census_snap_val[i] = buf[3u + i];
            }
            g_census_snap_en = buf[1];
            g_census_snap_rn = buf[2];
        }
    }
}

BUSTER_WF_COLD
static void wf_census_write_tsv_cold(const char* out_path, const char* stg_path, uint32_t pass_idx, uint32_t unit_count)
{
    wf_libc_need();
    FILE* const fp = fopen(out_path, "w");
    if (fp != NULL)
    {
        fprintf(fp, "idx\tfile\tpre_mode\tsrc_bytes\ttokens\tfuncs\tmops\telf_bytes\ttransitions\tenabled_ns\trunning_ns\t%s\t%s\t%s\t%s\n",
                g_census_specs[pass_idx][0].name, g_census_specs[pass_idx][1].name,
                g_census_specs[pass_idx][2].name, g_census_specs[pass_idx][3].name);
        fprintf(fp, "-1\t__INIT__\tinit\t0\t0\t0\t0\t0\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                g_census_init_rec.transitions,
                (unsigned long long)g_census_init_rec.enabled,
                (unsigned long long)g_census_init_rec.running,
                (unsigned long long)g_census_init_rec.val[0],
                (unsigned long long)g_census_init_rec.val[1],
                (unsigned long long)g_census_init_rec.val[2],
                (unsigned long long)g_census_init_rec.val[3]);
        static const char* const mode_names[7] = { "none", "sticky", "restored", "captured", "first_sight", "no_block", "refused" };
        for (uint32_t i = 0u; i < unit_count; i += 1u)
        {
            const WfCensusUnitRec* const r = &g_census_recs[i];
            const char* const mn = r->pre_mode < 7u ? mode_names[r->pre_mode] : "other";
            fprintf(fp, "%u\t%s\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                    i, r->path != NULL ? r->path : "", mn,
                    (unsigned long long)r->src_bytes,
                    (unsigned long long)r->tokens,
                    (unsigned long long)r->funcs,
                    (unsigned long long)r->mops,
                    (unsigned long long)r->elf_bytes,
                    r->transitions,
                    (unsigned long long)r->enabled,
                    (unsigned long long)r->running,
                    (unsigned long long)r->val[0],
                    (unsigned long long)r->val[1],
                    (unsigned long long)r->val[2],
                    (unsigned long long)r->val[3]);
        }
        fclose(fp);
    }
#if BUSTER_WF_ENABLE_TRACE
    (void)wf_census_release_cold;
    if (stg_path != NULL)
    {
        FILE* const sf = fopen(stg_path, "w");
        if (sf != NULL)
        {
            fprintf(sf, "idx\tstage\tenabled_ns\trunning_ns\t%s\t%s\t%s\t%s\n",
                    g_census_specs[pass_idx][0].name, g_census_specs[pass_idx][1].name,
                    g_census_specs[pass_idx][2].name, g_census_specs[pass_idx][3].name);
            for (uint32_t i = 0u; i < unit_count; i += 1u)
            {
                const WfCensusUnitRec* const r = &g_census_recs[i];
                uint64_t sum_v[4] = { 0, 0, 0, 0 };
                uint64_t sum_en = 0u;
                uint64_t sum_rn = 0u;
                for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
                {
                    sum_en += r->stg_en[s];
                    sum_rn += r->stg_rn[s];
                    for (uint32_t e = 0u; e < 4u; e += 1u)
                    {
                        sum_v[e] += r->stg_val[s][e];
                    }
                    fprintf(sf, "%u\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                            i, g_census_stg_names[s],
                            (unsigned long long)r->stg_en[s],
                            (unsigned long long)r->stg_rn[s],
                            (unsigned long long)r->stg_val[s][0],
                            (unsigned long long)r->stg_val[s][1],
                            (unsigned long long)r->stg_val[s][2],
                            (unsigned long long)r->stg_val[s][3]);
                }
                fprintf(sf, "%u\tOTHER\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",
                        i,
                        (unsigned long long)(r->enabled >= sum_en ? r->enabled - sum_en : 0u),
                        (unsigned long long)(r->running >= sum_rn ? r->running - sum_rn : 0u),
                        (unsigned long long)(r->val[0] >= sum_v[0] ? r->val[0] - sum_v[0] : 0u),
                        (unsigned long long)(r->val[1] >= sum_v[1] ? r->val[1] - sum_v[1] : 0u),
                        (unsigned long long)(r->val[2] >= sum_v[2] ? r->val[2] - sum_v[2] : 0u),
                        (unsigned long long)(r->val[3] >= sum_v[3] ? r->val[3] - sum_v[3] : 0u));
            }
            fclose(sf);
        }
    }
#else
    BUSTER_UNUSED(stg_path);
#endif
}

static uint32_t wf_cc_scan_unit_hint(const uint8_t* text, uint64_t size)
{
    uint32_t result;
    if (wf_unit_is_unity(text, size))
    {
        result = 2u;
    }
    else
    {
        const __m512i vi = _mm512_set1_epi8('i');
        const __m512i vn = _mm512_set1_epi8('n');
        const __m512i vc = _mm512_set1_epi8('c');
        const __m512i vl = _mm512_set1_epi8('l');
        bool has_inc = false;
        for (uint64_t at = 0u; !has_inc && at < size; at += 64u)
        {
            const __m512i b0 = _mm512_loadu_si512((const void*)(text + at));
            const __m512i b1 = _mm512_loadu_si512((const void*)(text + at + 1u));
            const __m512i b2 = _mm512_loadu_si512((const void*)(text + at + 2u));
            const __m512i b3 = _mm512_loadu_si512((const void*)(text + at + 3u));
            const uint64_t m_inc = (uint64_t)(_mm512_cmpeq_epi8_mask(b0, vi) & _mm512_cmpeq_epi8_mask(b1, vn) &
                                              _mm512_cmpeq_epi8_mask(b2, vc) & _mm512_cmpeq_epi8_mask(b3, vl));
            has_inc = m_inc != 0u;
        }
        result = has_inc ? 1u : 0u;
    }
    return result;
}

static int wf_cc_main(int argc, char** argv)
{
    int result = 0;
    bool done = false;
    WfCli* const cli = &wf_cc_cli;
    bool preamble_pool = true;
    bool preamble_stats = false;
    uint32_t tile_target = 0u;
    bool pipe_mode = false;
    bool hdr_compose = true;
    uint32_t census_pass = 0u; // 1..3
    const char* census_out = NULL;
    const char* census_stg_out = NULL;

    cli->tool = "buster-wf-cc";
    for (int i = 1; i < argc; i += 1)
    {
        const char* const a = argv[i];
        if (strcmp(a, "--census-pass") == 0 && i + 1 < argc)
        {
            const char* const v = argv[++i];
            if (v[0] >= '1' && v[0] <= '3' && v[1] == '\0')
            {
                census_pass = (uint32_t)(v[0] - '0');
            }
        }
        else if (strcmp(a, "--census-out") == 0 && i + 1 < argc)
        {
            census_out = argv[++i];
        }
        else if (strcmp(a, "--census-stage-out") == 0 && i + 1 < argc)
        {
            census_stg_out = argv[++i];
        }
        else if (strcmp(a, "--tile-target") == 0 && i + 1 < argc)
        {
            tile_target = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(a, "--wf-pipe") == 0)
        {
            pipe_mode = true;
        }
        else if (strcmp(a, "--no-hdr-compose") == 0)
        {
            hdr_compose = false;
        }
        else if (strcmp(a, "--no-preamble-pool") == 0)
        {
            preamble_pool = false;
        }
        else if (strcmp(a, "--preamble-stats") == 0)
        {
            preamble_stats = true;
        }
        else if (strcmp(a, "--preamble-trace") == 0)
        {
            eng.pre_trace = true;
        }
        else if ((strcmp(a, "--lanes") == 0 || strcmp(a, "--lane-cpus") == 0) && i + 1 < argc)
        {
            i += 1;
        }
        else
        {
            wf_cli_take(cli, argc, argv, &i);
        }
    }
    const uint32_t in_count = cli->in_count;
    char* const* const in_files = cli->in_files;
    const char* const out_path = cli->out_path;
    if (!wf_cli_check(cli) || in_count > WF_CENSUS_MAX_UNITS)
    {
        fprintf(stderr, "usage: buster-wf-cc-census [--census-pass 1..3 --census-out FILE] ...\n");
        result = 1;
    }
    else if (cli->manifest_path != NULL)
    {
        WfManifest manifest;
        if (!wf_manifest_load(cli, &manifest))
        {
            result = 1;
        }
        else
        {
            const uint32_t manifest_init_flags = BUSTER_WF_INIT_ALREADY_ZERO | (manifest.job_count > 1u ? BUSTER_WF_INIT_BATCH : 0u);
            if (!wf_engine_init_ex(&eng, BUSTER_WF_SLAB_BYTES, manifest_init_flags))
            {
                result = 1;
            }
            else
            {
                eng.elf_direct_data = true;
                wf_cli_apply(cli, &eng);
                if (!wf_manifest_run(&eng, cli, &manifest))
                {
                    result = 1;
                }
                else
                {
                    _exit(0);
                }
            }
            wf_manifest_destroy(&manifest);
        }
    }
    else
    {
        const bool census_on = census_pass >= 1u && census_pass <= 3u && census_out != NULL;
        if (census_on)
        {
            // Pre-fault the record array before opening perf counters so storing records causes zero faults.
            memset(&g_census_init_rec, 0, sizeof(g_census_init_rec));
            memset(g_census_recs, 0, (size_t)in_count * sizeof(g_census_recs[0]));
            if (!wf_census_perf_open_cold(census_pass - 1u))
            {
                fprintf(stderr, "fatal error: perf_event_open failed for pass %u\n", census_pass);
                result = 1;
                done = true;
            }
        }
        int single_fd = -1;
        uint64_t single_sz = 0u;
        uint64_t single_pre_got = 0u;
        bool have_prebuf = false;
        uint32_t init_flags = BUSTER_WF_INIT_ALREADY_ZERO | (in_count > 1u ? BUSTER_WF_INIT_BATCH : 0u);
        if (!done && in_count == 1u && !wf_path_is_special_input(in_files[0]))
        {
            single_fd = open(in_files[0], O_RDONLY);
            if (single_fd < 0)
            {
                wf_cli_remove_failed_input(cli, in_files[0], out_path);
                result = 1;
                done = true;
            }
            else
            {
                long pr = 0;
                do
                {
                    pr = wf_sys_read_raw(single_fd, wf_cc_prebuf, 8192u);
                }
                while (pr == -EINTR);
                if (pr < 0)
                {
                    (void)close(single_fd);
                    single_fd = -1;
                    result = 1;
                    done = true;
                }
                else if (pr < 8192)
                {
                    (void)close(single_fd);
                    single_fd = -1;
                    single_sz = (uint64_t)pr;
                    memset(wf_cc_prebuf + single_sz, 0, BUSTER_WF_SRC_PAD);
                    have_prebuf = true;
                }
                else
                {
                    struct stat st;
                    if (fstat(single_fd, &st) != 0 || st.st_size < 0)
                    {
                        (void)close(single_fd);
                        single_fd = -1;
                        result = 1;
                        done = true;
                    }
                    else if (!S_ISREG(st.st_mode))
                    {
                        single_sz = UINT64_MAX;
                        single_pre_got = 8192u;
                    }
                    else
                    {
                        single_sz = (uint64_t)st.st_size;
                        if (single_sz < 65536u)
                        {
                            uint64_t got = 8192u;
                            if (single_sz > 8192u)
                            {
                                (void)madvise(wf_cc_prebuf + 8192u,
                                              (size_t)(((single_sz - 8192u) + BUSTER_WF_SRC_PAD + 4095u) & ~UINT64_C(4095)),
                                              BUSTER_WF_MADV_POPULATE_WRITE);
                            }
                            while (got < single_sz)
                            {
                                const long r = wf_sys_read_raw(single_fd, wf_cc_prebuf + got, (size_t)(single_sz - got));
                                if (r == -EINTR)
                                {
                                    continue;
                                }
                                if (r <= 0)
                                {
                                    break;
                                }
                                got += (uint64_t)r;
                            }
                            (void)close(single_fd);
                            single_fd = -1;
                            if (got < single_sz)
                            {
                                result = 1;
                                done = true;
                            }
                            else
                            {
                                if (got > single_sz)
                                {
                                    single_sz = got;
                                }
                                memset(wf_cc_prebuf + single_sz, 0, BUSTER_WF_SRC_PAD);
                                have_prebuf = true;
                            }
                        }
                        else
                        {
                            single_pre_got = 8192u;
                            memset(wf_cc_prebuf + 8192u, 0, BUSTER_WF_SRC_PAD);
                            if (single_sz < 1048576u && wf_cc_scan_unit_hint(wf_cc_prebuf, 8192u) == 2u)
                            {
                                init_flags |= BUSTER_WF_INIT_UNITY;
                            }
                            uint32_t commas = 0u;
                            for (uint32_t at = 0u; at < 8192u; at += 64u)
                            {
                                const __m512i v = _mm512_loadu_si512(wf_cc_prebuf + at);
                                commas += (uint32_t)__builtin_popcountll(_mm512_cmpeq_epi8_mask(v, _mm512_set1_epi8(',')));
                            }
                            const bool dense = commas * 8u >= 8192u;
                            if (!dense && (init_flags & BUSTER_WF_INIT_UNITY) == 0u)
                            {
                                init_flags |= BUSTER_WF_INIT_LARGE_SINGLE;
                                if (single_sz >= (UINT64_C(4) << 20))
                                {
                                    init_flags |= BUSTER_WF_INIT_LARGE_4M;
                                }
                            }
                        }
                    }
                }
                if (!done && have_prebuf)
                {
                    const uint32_t hint = wf_cc_scan_unit_hint(wf_cc_prebuf, single_sz);
                    if (hint == 2u)
                    {
                        init_flags |= BUSTER_WF_INIT_UNITY;
                    }
                    else if (cli->include_count == 0u && hint == 0u)
                    {
                        init_flags |= BUSTER_WF_INIT_SMALL_UNIT;
                    }
                    else
                    {
                        init_flags |= BUSTER_WF_INIT_MEDIUM_UNIT;
                        if (single_sz >= 16384u)
                        {
                            init_flags |= BUSTER_WF_INIT_DENSE_TILE;
                        }
                    }
                }
            }
        }
        if (!done)
        {
            const bool try_direct_elf = (in_count == 1u) &&
                                        ((init_flags & (BUSTER_WF_INIT_LARGE_SINGLE | BUSTER_WF_INIT_UNITY)) != 0u);
            if (try_direct_elf)
            {
                init_flags |= BUSTER_WF_INIT_DIRECT_ELF;
            }
            if (!wf_engine_init_ex(&eng, BUSTER_WF_SLAB_BYTES, init_flags))
            {
                if (single_fd >= 0)
                {
                    (void)close(single_fd);
                }
                result = 1;
            }
            else
            {
                eng.elf_direct_data = true;
                wf_cli_apply(cli, &eng);
                eng.tile_target = tile_target;
                eng.pipe_mode = pipe_mode;
                eng.hdr_compose = hdr_compose;
                eng.batch_mode = in_count > 1u;
                eng.batch_large = in_count >= 256u;
                eng.pre_pool_off = !preamble_pool;
#if BUSTER_WF_ENABLE_TRACE
                if (census_on)
                {
                    eng.perf_stages = &g_census_ps;
                }
#endif
                if (census_on)
                {
                    wf_census_snapshot_cold(&g_census_init_rec);
                }
                char obuf[1024];
                for (uint32_t fi = 0u; fi < in_count; fi += 1u)
                {
                    uint32_t p_sticky = 0u;
                    uint32_t p_restored = 0u;
                    uint32_t p_captured = 0u;
                    uint32_t p_first = 0u;
                    uint32_t p_noblock = 0u;
                    uint32_t p_refused = 0u;
                    if (eng.pre_pool != NULL)
                    {
                        p_sticky = eng.pre_pool->sticky_hits;
                        p_restored = eng.pre_pool->restored;
                        p_captured = eng.pre_pool->captured;
                        p_first = eng.pre_pool->first_sight;
                        p_noblock = eng.pre_pool->no_block;
                        p_refused = eng.pre_pool->refused;
                    }
                    if (fi != 0u)
                    {
                        if (wf_pre_pool_active(&eng))
                        {
                            eng.deferred_warm_reset = true;
                        }
                        else
                        {
                            wf_engine_reset_warm(&eng);
                        }
                    }
                    eng.batch_rem_plus1 = in_count - fi;
                    const char* dst_o = out_path;
                    if (dst_o == NULL)
                    {
                        const char* slash = strrchr(in_files[fi], '/');
                        const char* base = slash != NULL ? slash + 1 : in_files[fi];
                        size_t blen = strlen(base);
                        if (blen >= 2u && base[blen - 2u] == '.' && base[blen - 1u] == 'c')
                        {
                            blen -= 2u;
                        }
                        (void)wf_str_put(obuf, (uint32_t)sizeof(obuf), wf_str_put(obuf, (uint32_t)sizeof(obuf), 0u, base, (uint32_t)blen), ".o", 2u);
                        dst_o = obuf;
                    }
                    if (fi == 0u && try_direct_elf)
                    {
                        const bool is_unity = (init_flags & BUSTER_WF_INIT_UNITY) != 0u;
                        const uint32_t init_res = is_unity ? (16u << 20) : (4u << 20);
                        const uint64_t fallback_huge = is_unity ? (UINT64_C(24) << 20) : BUSTER_WF_HUGE_PAGE;
                        (void)wf_elf_map_begin_cold(&eng, dst_o, init_res, is_unity, true, fallback_huge);
                    }
                    bool built = false;
                    if (fi == 0u && have_prebuf)
                    {
                        built = wf_load_source_buf_into_slab(&eng, in_files[fi], wf_cc_prebuf, single_sz) && wf_compile_memory(&eng, false);
                    }
                    else if (fi == 0u && single_fd >= 0)
                    {
                        built = wf_read_source_fd_into_slab_ex(&eng, in_files[fi], single_fd, single_sz, wf_cc_prebuf, single_pre_got) && wf_compile_memory(&eng, false);
                        single_fd = -1;
                    }
                    else
                    {
                        built = wf_compile_unit_pooled(&eng, in_files[fi], false);
                    }
                    if (!built || !wf_write_elf_file(&eng, dst_o) || (cli->dep_write && !wf_cli_write_depfile(cli, &eng, in_files[fi], dst_o)))
                    {
                        if (eng.elf_map != NULL)
                        {
                            wf_elf_map_abort_cold(&eng, true);
                        }
                        wf_cli_remove_failed_unit(cli, dst_o);
                        fprintf(stderr, "fatal error: wavefront compile failed (%s): %s\n", in_files[fi],
                                eng.fail_reason != NULL ? eng.fail_reason : "memory/io");
                        result = 1;
                        done = true;
                        break;
                    }
                    if (census_on)
                    {
                        WfCensusUnitRec* const r = &g_census_recs[fi];
                        wf_census_snapshot_cold(r);
                        r->path = in_files[fi];
                        r->src_bytes = eng.src_len;
                        r->tokens = eng.stats.total_tokens;
                        r->funcs = eng.stats.total_funcs;
                        r->mops = eng.stats.total_mops;
                        r->elf_bytes = eng.elf_out_size;
                        uint32_t pm = 0u;
                        if (eng.pre_pool != NULL)
                        {
                            if (eng.pre_pool->sticky_hits > p_sticky)
                            {
                                pm = 1u;
                            }
                            else if (eng.pre_pool->captured > p_captured)
                            {
                                pm = 3u;
                            }
                            else if (eng.pre_pool->restored > p_restored)
                            {
                                pm = 2u;
                            }
                            else if (eng.pre_pool->first_sight > p_first)
                            {
                                pm = 4u;
                            }
                            else if (eng.pre_pool->no_block > p_noblock)
                            {
                                pm = 5u;
                            }
                            else if (eng.pre_pool->refused > p_refused)
                            {
                                pm = 6u;
                            }
                        }
                        r->pre_mode = pm;
                    }
                }
                if (census_on)
                {
#if BUSTER_WF_ENABLE_TRACE
                    eng.perf_stages = NULL;
#endif
                    wf_census_perf_close_cold();
                }
                if (!done)
                {
                    if (census_on)
                    {
                        wf_census_write_tsv_cold(census_out, census_stg_out, census_pass - 1u, in_count);
                    }
                    if (preamble_stats)
                    {
                        wf_pre_pool_report(&eng, stderr);
                    }
                    _exit(0);
                }
            }
        }
        else if (census_on)
        {
            wf_census_perf_close_cold();
        }
    }
    return result;
}
