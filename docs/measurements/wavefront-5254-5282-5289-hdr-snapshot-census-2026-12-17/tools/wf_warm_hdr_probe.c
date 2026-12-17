// Disposable warm origin-split --perf-hdr-stages driver for #5254/#5282/#5289 census.
// Never committed to buster14a/buster; compiled against isolated probe_repo with -DBUSTER_WF_HDR_PROBE=1.
#define BUSTER_WF_ENABLE_TRACE 0
#include "buster/compiler/c_wavefront.c"
#include "wf_cli.c"

static WfEngine eng;
static WfCli cli_cfg;

static bool run_once_list(uint32_t in_count, char* const* in_files, const char* out_dir, const char* single_out)
{
    char obuf[1024];
    for (uint32_t fi = 0u; fi < in_count; fi += 1u)
    {
        wf_engine_reset_warm(&eng);
        const char* dst_o = single_out;
        if (dst_o == NULL)
        {
            const char* slash = strrchr(in_files[fi], '/');
            const char* base = slash != NULL ? slash + 1 : in_files[fi];
            size_t blen = strlen(base);
            if (blen >= 2u && base[blen - 2u] == '.' && base[blen - 1u] == 'c')
            {
                blen -= 2u;
            }
            snprintf(obuf, sizeof(obuf), "%s/%.*s.o", out_dir, (int)blen, base);
            dst_o = obuf;
        }
        if (!wf_read_source_into_slab(&eng, in_files[fi]) || !wf_compile_memory(&eng, false) || !wf_write_elf_file(&eng, dst_o))
        {
            fprintf(stderr, "warm probe compile failed (%s): %s\n", in_files[fi], eng.fail_reason ? eng.fail_reason : "io");
            return false;
        }
    }
    return true;
}

int main(int argc, char** argv)
{
    uint32_t reps = 5u;
    const char* out_dir = "/dev/shm";
    const char* label = "unit";
    const char* perf_tsv = NULL;
    cli_cfg.tool = "wf_warm_hdr_probe";
    for (int i = 1; i < argc; i += 1)
    {
        const char* const a = argv[i];
        if (strcmp(a, "--reps") == 0 && i + 1 < argc)
        {
            reps = (uint32_t)strtoul(argv[++i], NULL, 10);
        }
        else if (strcmp(a, "--out-dir") == 0 && i + 1 < argc)
        {
            out_dir = argv[++i];
        }
        else if (strcmp(a, "--label") == 0 && i + 1 < argc)
        {
            label = argv[++i];
        }
        else if (strcmp(a, "--tsv") == 0 && i + 1 < argc)
        {
            perf_tsv = argv[++i];
        }
        else
        {
            wf_cli_take(&cli_cfg, argc, argv, &i);
        }
    }
    if (!wf_cli_check(&cli_cfg) || cli_cfg.in_count == 0u)
    {
        fprintf(stderr, "usage: wf_warm_hdr_probe --reps N --label NAME --tsv FILE [-o out.o | --out-dir DIR] [cc flags] files...\n");
        return 1;
    }

    uint32_t init_flags = BUSTER_WF_INIT_ALREADY_ZERO;
    if (cli_cfg.in_count == 1u)
    {
        int fd = open(cli_cfg.in_files[0], O_RDONLY);
        if (fd >= 0)
        {
            struct stat st;
            if (fstat(fd, &st) == 0 && st.st_size > 0)
            {
                uint8_t head[65536u + BUSTER_WF_SRC_PAD];
                const size_t want = (size_t)(st.st_size < 65536 ? st.st_size : 65536);
                const ssize_t r = read(fd, head, want);
                if (r > 0)
                {
                    memset(head + (size_t)r, 0, BUSTER_WF_SRC_PAD);
                    if (wf_unit_is_unity(head, (uint64_t)r))
                    {
                        init_flags |= BUSTER_WF_INIT_UNITY;
                    }
                    else if (st.st_size >= (4 << 20))
                    {
                        init_flags |= BUSTER_WF_INIT_LARGE_SINGLE | BUSTER_WF_INIT_LARGE_4M;
                    }
                    else if (st.st_size >= 65536)
                    {
                        init_flags |= BUSTER_WF_INIT_LARGE_SINGLE;
                    }
                    else
                    {
                        init_flags |= BUSTER_WF_INIT_MEDIUM_UNIT;
                    }
                }
            }
            (void)close(fd);
        }
    }
    if (!wf_engine_init_ex(&eng, BUSTER_WF_SLAB_BYTES, init_flags))
    {
        fprintf(stderr, "engine init failed\n");
        return 1;
    }
    wf_cli_apply(&cli_cfg, &eng);
    // Keep batch_mode = false so every unit runs full header compilation (no header replay / preamble pool)
    // while VFS header text stays warm in RAM across reps, matching stock --perf-stages!
    eng.batch_mode = false;
    eng.pre_pool_off = true;
    eng.hdr_cache_enabled = false;

    const char* const single_out = cli_cfg.in_count == 1u ? cli_cfg.out_path : NULL;

    // Warmup iteration (unmeasured, populates VFS + caches)
    g_wf_hdr_probe.perf_on = false;
    g_wf_hdr_probe.audit_on = false;
    if (!run_once_list(cli_cfg.in_count, cli_cfg.in_files, out_dir, single_out))
    {
        return 1;
    }

    // Pass 0: Uninstrumented reference (zero stage switches, 4 HW events: cycles:u, insns:u, branches:u, bmiss:u)
    if (!wf_xperf_open_cold(false))
    {
        fprintf(stderr, "perf_event_open pass0 failed\n");
        return 2;
    }
    g_wf_hdr_probe.perf_on = false; // disable stage switches during Pass 0!
    const uint64_t t0 = wf_hdr_raw_clock_ns();
    for (uint32_t r = 0u; r < reps; r += 1u)
    {
        if (!run_once_list(cli_cfg.in_count, cli_cfg.in_files, out_dir, single_out))
        {
            return 1;
        }
    }
    const uint64_t t1 = wf_hdr_raw_clock_ns();
    uint64_t ref_buf[7] = { 0 };
    if (read(g_wf_hdr_probe.fds[0], ref_buf, sizeof(ref_buf)) != (ssize_t)sizeof(ref_buf))
    {
        fprintf(stderr, "read pass0 failed\n");
        return 2;
    }
    const uint64_t ref_en = ref_buf[1] - g_wf_hdr_probe.prev_en;
    const uint64_t ref_rn = ref_buf[2] - g_wf_hdr_probe.prev_rn;
    const double ref_run_pct = ref_en > 0u ? (100.0 * (double)ref_rn / (double)ref_en) : 100.0;
    uint64_t ref_val[4];
    for (uint32_t e = 0u; e < 4u; e += 1u)
    {
        ref_val[e] = ref_buf[3u + e] - g_wf_hdr_probe.prev_val[e];
    }
    for (int i = 3; i >= 0; i -= 1) { (void)close(g_wf_hdr_probe.fds[i]); g_wf_hdr_probe.fds[i] = -1; }
    if (ref_run_pct < 99.99)
    {
        fprintf(stderr, "FAIL: pass0 multiplexed (running=%.4f%%)\n", ref_run_pct);
        return 2;
    }

    // Pass 1: Instrumented origin-split 4 HW events
    if (!wf_xperf_open_cold(false))
    {
        fprintf(stderr, "perf_event_open pass1 failed\n");
        return 2;
    }
    g_wf_hdr_probe.struct_pure_tiles = 0u;
    g_wf_hdr_probe.struct_mixed_tiles = 0u;
    g_wf_hdr_probe.mixed_lex_chunks = 0u;
    (void)wf_xperf_push(WF_XSTG_OTHER);
    for (uint32_t r = 0u; r < reps; r += 1u)
    {
        if (!run_once_list(cli_cfg.in_count, cli_cfg.in_files, out_dir, single_out))
        {
            return 1;
        }
    }
    wf_xperf_close_cold();

    double min_run = ref_run_pct;
    uint64_t sum_cyc = 0u, sum_ins = 0u;
    for (uint32_t s = 0u; s < WF_XSTG_COUNT; s += 1u)
    {
        if (s == WF_XSTG_ST_TMP) { continue; }
        if (g_wf_hdr_probe.stg_en[s] > 0u)
        {
            const double rp = 100.0 * (double)g_wf_hdr_probe.stg_rn[s] / (double)g_wf_hdr_probe.stg_en[s];
            if (rp < min_run) { min_run = rp; }
        }
        sum_cyc += g_wf_hdr_probe.stg_val[s][0];
        sum_ins += g_wf_hdr_probe.stg_val[s][1];
    }
    const double ovh_pct = ref_val[0] > 0u ? (100.0 * ((double)sum_cyc - (double)ref_val[0]) / (double)ref_val[0]) : 0.0;

    printf("=== WARM ORIGIN-SPLIT (%s, units=%u, reps=%u, min_run=%.4f%%, trans/iter=%llu, ovh=%+.2f%%, sum_ins=%.3fM) ===\n",
           label, cli_cfg.in_count, reps, min_run, (unsigned long long)(g_wf_hdr_probe.transitions / reps), ovh_pct,
           (double)sum_ins / (double)reps / 1e6);
    printf("uninstr_ref: %.3f ms/iter | cyc=%.3fM ins=%.3fM ipc=%.2f br=%.3fM bm=%.1fK\n",
           (double)(t1 - t0) / (double)reps / 1e6,
           (double)ref_val[0] / (double)reps / 1e6,
           (double)ref_val[1] / (double)reps / 1e6,
           ref_val[0] > 0u ? (double)ref_val[1] / (double)ref_val[0] : 0.0,
           (double)ref_val[2] / (double)reps / 1e6,
           (double)ref_val[3] / (double)reps / 1e3);
    for (uint32_t s = 0u; s < WF_XSTG_COUNT; s += 1u)
    {
        if (s == WF_XSTG_ST_TMP) { continue; }
        const double cyc = (double)g_wf_hdr_probe.stg_val[s][0] / (double)reps / 1e6;
        const double ins = (double)g_wf_hdr_probe.stg_val[s][1] / (double)reps / 1e6;
        if (cyc > 0.0005 || ins > 0.0005)
        {
            printf("  %-12s %9.3fM cyc (%5.1f%%)  %9.3fM ins\n",
                   g_wf_hdr_probe.stg_val[s][0] ? g_wf_xstg_names[s] : g_wf_xstg_names[s],
                   cyc, sum_cyc > 0u ? (100.0 * (double)g_wf_hdr_probe.stg_val[s][0] / (double)sum_cyc) : 0.0, ins);
        }
    }
    if (min_run < 99.99)
    {
        fprintf(stderr, "FAIL: warm stage counters multiplexed (min_run=%.4f%%)\n", min_run);
        return 2;
    }

    if (perf_tsv != NULL && perf_tsv[0] != '\0')
    {
        bool need_hdr = (access(perf_tsv, F_OK) != 0);
        FILE* const fp = fopen(perf_tsv, "a");
        if (fp != NULL)
        {
            if (need_hdr)
            {
                fprintf(fp, "label\tunits\treps\tref_wall_ns\tref_cyc\tref_ins\tref_br\tref_bm\tovh_pct\tmin_run_pct\ttrans_per_iter");
                for (uint32_t s = 0u; s < WF_XSTG_COUNT; s += 1u)
                {
                    if (s == WF_XSTG_ST_TMP) { continue; }
                    fprintf(fp, "\t%s_cyc\t%s_ins", g_wf_xstg_names[s], g_wf_xstg_names[s]);
                }
                fprintf(fp, "\n");
            }
            fprintf(fp, "%s\t%u\t%u\t%llu\t%llu\t%llu\t%llu\t%llu\t%.4f\t%.4f\t%llu",
                    label, cli_cfg.in_count, reps,
                    (unsigned long long)((t1 - t0) / reps),
                    (unsigned long long)(ref_val[0] / reps),
                    (unsigned long long)(ref_val[1] / reps),
                    (unsigned long long)(ref_val[2] / reps),
                    (unsigned long long)(ref_val[3] / reps),
                    ovh_pct, min_run,
                    (unsigned long long)(g_wf_hdr_probe.transitions / reps));
            for (uint32_t s = 0u; s < WF_XSTG_COUNT; s += 1u)
            {
                if (s == WF_XSTG_ST_TMP) { continue; }
                fprintf(fp, "\t%llu\t%llu",
                        (unsigned long long)(g_wf_hdr_probe.stg_val[s][0] / reps),
                        (unsigned long long)(g_wf_hdr_probe.stg_val[s][1] / reps));
            }
            fprintf(fp, "\n");
            fclose(fp);
        }
    }
    return 0;
}
