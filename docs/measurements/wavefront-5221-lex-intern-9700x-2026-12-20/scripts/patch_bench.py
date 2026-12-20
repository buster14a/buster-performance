#!/usr/bin/env python3
"""Create disposable 9700X measurement tree src_bench from clean src (9bd9f8e99)."""
import pathlib, shutil, sys

root = pathlib.Path(sys.argv[1])
src = root / "src"
dst = root / "src_bench"
if dst.exists():
    shutil.rmtree(dst)
shutil.copytree(src, dst)

def patch_one(rel, reps):
    p = dst / rel
    txt = p.read_text()
    for name, old, new in reps:
        cnt = txt.count(old)
        if cnt != 1:
            raise RuntimeError(f"{rel}: '{name}' matched {cnt} times (expected 1)")
        txt = txt.replace(old, new, 1)
    p.write_text(txt)
    print(f"Patched {rel} ({len(reps)} edits)")

# 1. Patch c_wavefront_lex.c with compile-time BUSTER_5221_MODE (0=stock, 1=guard16, 2=drop2nd, 3=masked16)
patch_one("src/buster/compiler/c_wavefront_lex.c", [
    ("store_variants",
     """            _mm512_storeu_si512((void*)(out_data + count), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_castsi512_si128(sp_v))));
            _mm512_storeu_si512((void*)(out_data + count + 16u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 1))));
            if (BUSTER_UNLIKELY(ntok > 32u))
            {
                _mm512_storeu_si512((void*)(out_data + count + 32u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 2))));
                if (ntok > 48u)
                {
                    _mm512_storeu_si512((void*)(out_data + count + 48u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 3))));
                }
            }
            count += ntok;

            if (BUSTER_LIKELY(post_special == 0u))
            {
                if (BUSTER_UNLIKELY((int64_t)m_all_raw < 0))
                {
                    count -= 1u;
                    pos = out_data[count];
                    prev_len = 0u;
                    continue;
                }""",
     """            _mm512_storeu_si512((void*)(out_data + count), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_castsi512_si128(sp_v))));
#if defined(BUSTER_5221_MODE) && (BUSTER_5221_MODE == 1)
            if (BUSTER_UNLIKELY(ntok > 16u))
            {
                _mm512_storeu_si512((void*)(out_data + count + 16u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 1))));
                if (BUSTER_UNLIKELY(ntok > 32u))
                {
                    _mm512_storeu_si512((void*)(out_data + count + 32u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 2))));
                    if (ntok > 48u)
                    {
                        _mm512_storeu_si512((void*)(out_data + count + 48u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 3))));
                    }
                }
            }
#elif defined(BUSTER_5221_MODE) && (BUSTER_5221_MODE == 2)
            // Comment 3/4 theoretical upper bound: never issue 2nd offset store or its 3 prep insns.
            if (BUSTER_UNLIKELY(ntok > 32u))
            {
                _mm512_storeu_si512((void*)(out_data + count + 32u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 2))));
                if (ntok > 48u)
                {
                    _mm512_storeu_si512((void*)(out_data + count + 48u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 3))));
                }
            }
#elif defined(BUSTER_5221_MODE) && (BUSTER_5221_MODE == 3)
            _mm512_mask_storeu_epi32((void*)(out_data + count + 16u), (ntok > 16u) ? (__mmask16)0xFFFFu : (__mmask16)0u,
                                     _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 1))));
            if (BUSTER_UNLIKELY(ntok > 32u))
            {
                _mm512_storeu_si512((void*)(out_data + count + 32u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 2))));
                if (ntok > 48u)
                {
                    _mm512_storeu_si512((void*)(out_data + count + 48u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 3))));
                }
            }
#else
            _mm512_storeu_si512((void*)(out_data + count + 16u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 1))));
            if (BUSTER_UNLIKELY(ntok > 32u))
            {
                _mm512_storeu_si512((void*)(out_data + count + 32u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 2))));
                if (ntok > 48u)
                {
                    _mm512_storeu_si512((void*)(out_data + count + 48u), _mm512_add_epi32(vbase, _mm512_cvtepu8_epi32(_mm512_extracti32x4_epi32(sp_v, 3))));
                }
            }
#endif
            count += ntok;

            if (BUSTER_LIKELY(post_special == 0u))
            {
                if (BUSTER_UNLIKELY((int64_t)m_all_raw < 0))
                {
                    count -= 1u;
#if defined(BUSTER_5221_MODE) && (BUSTER_5221_MODE == 2)
                    { uint8_t sp_tmp[64]; _mm512_storeu_si512((void*)sp_tmp, sp_v); pos += (uint64_t)sp_tmp[ntok - 1u]; }
#else
                    pos = out_data[count];
#endif
                    prev_len = 0u;
                    continue;
                }"""),
    ("drop2nd_exit_rewind",
     """        if (pos < len)
        {
            uint32_t rw = 0u;
            while (rw < 4u && count > start_count)
            {
                const uint8_t lk = out_kind[count - 1u];
                if (lk != WF_TOK_INT && lk != WF_TOK_DOT && lk != WF_TOK_PLUS && lk != WF_TOK_MINUS)
                {
                    break;
                }
                count -= 1u;
                pos = out_data[count];
                rw += 1u;
            }""",
     """        if (pos < len)
        {
            uint32_t rw = 0u;
            while (rw < 4u && count > start_count)
            {
                const uint8_t lk = out_kind[count - 1u];
                if (lk != WF_TOK_INT && lk != WF_TOK_DOT && lk != WF_TOK_PLUS && lk != WF_TOK_MINUS)
                {
                    break;
                }
#if defined(BUSTER_5221_MODE) && (BUSTER_5221_MODE == 2)
                const uint64_t cand = out_data[count - 1u];
                if (cand < (uint64_t)eng->cur_src_start || cand >= pos || pos - cand > 256u)
                {
                    break;
                }
                count -= 1u;
                pos = cand;
#else
                count -= 1u;
                pos = out_data[count];
#endif
                rw += 1u;
            }"""),
    ("drop2nd_prev_len_exit",
     """    if (!eng->lex_stopped_at_dir)
    {
        if (prev_len != 0u && pos < len && count > start_count)
        {
            count -= 1u;
            pos = out_data[count];
        }""",
     """    if (!eng->lex_stopped_at_dir)
    {
        if (prev_len != 0u && pos < len && count > start_count)
        {
            count -= 1u;
#if defined(BUSTER_5221_MODE) && (BUSTER_5221_MODE == 2)
            pos -= (uint64_t)out_len[count];
#else
            pos = out_data[count];
#endif
        }"""),
])

# 2. Patch tools/wavefront/wf_driver.c: add Pass 4 (STQ/store_dispatch/stli_other) & Pass 5 (ld_disp/ls_stlf/mab_ls/al_tokens)
#    to --perf-stages, plus --lex-only-perf for Comment 3/4 LEX-only upper-bound timing.
patch_one("tools/wavefront/wf_driver.c", [
    ("pass_specs_5",
     """                    static const WfPerfEvSpec pass_specs[3][4] = {
                        {
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, "branches:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "branch_misses:u" },
                        },
                        {
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_ACCESS << 16), "L1D_loads:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1D_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1I | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1I_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_DTLB | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "dTLB_misses:u" },
                        },
                        {
                            { PERF_TYPE_RAW, UINT64_C(0x20000048f), "op_cache_miss:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x1000001a0), "fe_no_ops:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x100001ea0), "be_stalls:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x0000000c1), "ex_ret_ops:u" },
                        },
                    };""",
     """                    static const WfPerfEvSpec pass_specs[5][4] = {
                        {
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, "branches:u" },
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "branch_misses:u" },
                        },
                        {
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_ACCESS << 16), "L1D_loads:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1D | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1D_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_L1I | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "L1I_misses:u" },
                            { PERF_TYPE_HW_CACHE, PERF_COUNT_HW_CACHE_DTLB | (PERF_COUNT_HW_CACHE_OP_READ << 8) | (PERF_COUNT_HW_CACHE_RESULT_MISS << 16), "dTLB_misses:u" },
                        },
                        {
                            { PERF_TYPE_RAW, UINT64_C(0x20000048f), "op_cache_miss:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x1000001a0), "fe_no_ops:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x100001ea0), "be_stalls:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x0000000c1), "ex_ret_ops:u" },
                        },
                        {
                            { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x0000004ae), "stq_stall:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x000000229), "st_disp:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x000000224), "stli_other:u" },
                        },
                        {
                            { PERF_TYPE_RAW, UINT64_C(0x000000129), "ld_disp:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x000000035), "ls_stlf:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x000000741), "mab_ls:u" },
                            { PERF_TYPE_RAW, UINT64_C(0x0000001af), "al_tokens:u" },
                        },
                    };"""),
    ("pass_loop_5",
     """                                uint64_t vals[3][WF_STG_COUNT][4];
                                double min_run_pct = ref_run_pct;
                                bool pass_ok[3] = { false, false, false };
                                uint64_t transitions = 0u;

                                for (uint32_t p = 0u; !done && p < 3u; p += 1u)""",
     """                                uint64_t vals[5][WF_STG_COUNT][4];
                                double min_run_pct = ref_run_pct;
                                bool pass_ok[5] = { false, false, false, false, false };
                                uint64_t transitions = 0u;

                                for (uint32_t p = 0u; !done && p < 5u; p += 1u)"""),
    ("pass_print_45",
     """                                                printf("%-11s %9.3f %9.3f %9.3f %9.3f\\n",
                                                       "SUM_STAGES",
                                                       (double)sum2[0] / (double)reps / 1e6,
                                                       (double)sum2[1] / (double)reps / 1e6,
                                                       (double)sum2[2] / (double)reps / 1e6,
                                                       (double)sum2[3] / (double)reps / 1e6);
                                            }

                                            fflush(stdout);""",
     """                                                printf("%-11s %9.3f %9.3f %9.3f %9.3f\\n",
                                                       "SUM_STAGES",
                                                       (double)sum2[0] / (double)reps / 1e6,
                                                       (double)sum2[1] / (double)reps / 1e6,
                                                       (double)sum2[2] / (double)reps / 1e6,
                                                       (double)sum2[3] / (double)reps / 1e6);
                                            }

                                            if (pass_ok[3])
                                            {
                                                printf("\\nPass 4 (Zen 5 store-queue stalls & store dispatch, per-iter average):\\n");
                                                printf("%-11s %9s %10s %8s %10s %10s\\n", "STAGE", "CYCLES_M", "STQ_STL_K", "STQ_PCT", "ST_DISP_M", "STLI_K");
                                                uint64_t sum3[4] = { 0 };
                                                for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
                                                {
                                                    for (uint32_t e = 0u; e < 4u; e += 1u)
                                                    {
                                                        sum3[e] += vals[3][s][e];
                                                    }
                                                    const double c4 = (double)vals[3][s][0] / (double)reps;
                                                    const double stq = (double)vals[3][s][1] / (double)reps;
                                                    const double std = (double)vals[3][s][2] / (double)reps;
                                                    const double stli = (double)vals[3][s][3] / (double)reps;
                                                    printf("%-11s %9.3f %10.3f %7.3f%% %10.3f %10.3f\\n",
                                                           g_wf_stage_names[s], c4 / 1e6, stq / 1e3, c4 > 0.0 ? 100.0 * stq / c4 : 0.0, std / 1e6, stli / 1e3);
                                                }
                                                const double sc4 = (double)sum3[0] / (double)reps;
                                                const double sstq = (double)sum3[1] / (double)reps;
                                                printf("%-11s %9.3f %10.3f %7.3f%% %10.3f %10.3f\\n",
                                                       "SUM_STAGES", sc4 / 1e6, sstq / 1e3, sc4 > 0.0 ? 100.0 * sstq / sc4 : 0.0,
                                                       (double)sum3[2] / (double)reps / 1e6, (double)sum3[3] / (double)reps / 1e3);
                                            }

                                            if (pass_ok[4])
                                            {
                                                printf("\\nPass 5 (Zen 5 load dispatch, STLF, MAB LS, ALU tokens, per-iter average):\\n");
                                                printf("%-11s %10s %10s %10s %10s\\n", "STAGE", "LD_DISP_M", "LS_STLF_M", "MAB_LS_K", "AL_TOK_K");
                                                uint64_t sum4[4] = { 0 };
                                                for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
                                                {
                                                    for (uint32_t e = 0u; e < 4u; e += 1u)
                                                    {
                                                        sum4[e] += vals[4][s][e];
                                                    }
                                                    printf("%-11s %10.3f %10.3f %10.2f %10.2f\\n",
                                                           g_wf_stage_names[s],
                                                           (double)vals[4][s][0] / (double)reps / 1e6,
                                                           (double)vals[4][s][1] / (double)reps / 1e6,
                                                           (double)vals[4][s][2] / (double)reps / 1e3,
                                                           (double)vals[4][s][3] / (double)reps / 1e3);
                                                }
                                                printf("%-11s %10.3f %10.3f %10.2f %10.2f\\n",
                                                       "SUM_STAGES",
                                                       (double)sum4[0] / (double)reps / 1e6,
                                                       (double)sum4[1] / (double)reps / 1e6,
                                                       (double)sum4[2] / (double)reps / 1e3,
                                                       (double)sum4[3] / (double)reps / 1e3);
                                            }

                                            fflush(stdout);"""),
    ("lex_only_perf_cmd",
     """    if (argc >= 2 && strcmp(argv[1], "--perf-stages") == 0)
    {
        result = wf_run_perf_stages_cmd(argc, argv);
    }""",
     """    if (argc >= 2 && strcmp(argv[1], "--lex-only-perf") == 0)
    {
        if (argc < 4)
        {
            fprintf(stderr, "usage: buster-wf --lex-only-perf <reps> <in.c> [flags...]\\n");
            return 1;
        }
        const uint32_t reps = (uint32_t)strtoul(argv[2], NULL, 10);
        const char* const in_path = argv[3];
        if (reps == 0u || !wf_engine_init(&eng, BUSTER_WF_SLAB_BYTES))
        {
            return 1;
        }
        for (int i = 4; i < argc; i += 1)
        {
            const char* const a = argv[i];
            if (strcmp(a, "-nostdinc") == 0) { eng.pp_nostdinc = true; }
            else if (strncmp(a, "-I", 2u) == 0) { const char* d = a[2] ? a + 2 : (i + 1 < argc ? argv[++i] : NULL); if (d && eng.inc_dir_count < BUSTER_WF_MAX_INC_DIRS) eng.inc_dirs[eng.inc_dir_count++] = d; }
            else if ((strcmp(a, "-isystem") == 0 || strcmp(a, "-iquote") == 0) && i + 1 < argc) { if (eng.inc_dir_count < BUSTER_WF_MAX_INC_DIRS) eng.inc_dirs[eng.inc_dir_count++] = argv[++i]; }
            else if (strncmp(a, "-D", 2u) == 0) { const char* d = a[2] ? a + 2 : (i + 1 < argc ? argv[++i] : NULL); if (d && eng.cli_define_count < BUSTER_WF_MAX_CLI_DEFS) eng.cli_defines[eng.cli_define_count++] = d; }
            else if (strncmp(a, "-U", 2u) == 0) { const char* d = a[2] ? a + 2 : (i + 1 < argc ? argv[++i] : NULL); if (d && eng.cli_undef_count < 64u) eng.cli_undefs[eng.cli_undef_count++] = d; }
            else if (strcmp(a, "-include") == 0 && i + 1 < argc) { if (eng.cli_include_count < 16u) eng.cli_includes[eng.cli_include_count++] = argv[++i]; }
            else if (strncmp(a, "-std=c", 6u) == 0) { eng.pp_strict_ansi = true; }
        }
        uint64_t warm_toks = 0u;
        if (!wf_read_source_into_slab(&eng, in_path)) { fprintf(stderr, "lex-only read failed\\n"); return 1; }
        wf_prepare_unit_cold(&eng);
        while (!eng.failed)
        {
            while (eng.lex_pos >= (uint64_t)eng.cur_src_end && eng.inc_depth > 0u) { (void)wf_pp_pop_include_cold(&eng); }
            if (eng.lex_pos >= (uint64_t)eng.cur_src_end && eng.inc_depth == 0u) { break; }
            const uint32_t n = wf_lex_tile(&eng, 0u, BUSTER_WF_PP_SUBTILE_CAP);
            warm_toks += n;
            eng.tile->count = 0u;
            eng.tile->dyn_line_count = 0u;
            if (eng.hdr_replay_var != NULL) { eng.hdr_replay_var = NULL; }
        }
        static const WfPerfEvSpec lspecs[2][4] = {
            {
                { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
                { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions:u" },
                { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, "branches:u" },
                { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "branch_misses:u" },
            },
            {
                { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
                { PERF_TYPE_RAW, UINT64_C(0x0000004ae), "stq_stall:u" },
                { PERF_TYPE_RAW, UINT64_C(0x000000229), "st_disp:u" },
                { PERF_TYPE_RAW, UINT64_C(0x000000224), "stli_other:u" },
            },
        };
        uint64_t lv[2][4] = {{0}};
        double lrun[2] = {0.0, 0.0};
        double lms[2] = {0.0, 0.0};
        uint64_t chk_toks = 0u, chk_tiles = 0u;
        for (uint32_t p = 0u; p < 2u; p += 1u)
        {
            if (!wf_perf_open_group(&g_perf_stages, lspecs[p], 4u)) { perror("perf_event_open(lex_only)"); return 1; }
            const uint64_t t0 = wf_now_ns();
            uint64_t ptoks = 0u, ptiles = 0u;
            for (uint32_t r = 0u; r < reps; r += 1u)
            {
                wf_engine_reset_warm(&eng);
                if (!wf_read_source_into_slab(&eng, in_path)) { wf_perf_close_group(&g_perf_stages); return 1; }
                wf_prepare_unit_cold(&eng);
                while (!eng.failed)
                {
                    while (eng.lex_pos >= (uint64_t)eng.cur_src_end && eng.inc_depth > 0u) { (void)wf_pp_pop_include_cold(&eng); }
                    if (eng.lex_pos >= (uint64_t)eng.cur_src_end && eng.inc_depth == 0u) { break; }
                    const uint32_t n = wf_lex_tile(&eng, 0u, BUSTER_WF_PP_SUBTILE_CAP);
                    ptoks += n;
                    ptiles += 1u;
                    eng.tile->count = 0u;
                    eng.tile->dyn_line_count = 0u;
                    if (eng.hdr_replay_var != NULL) { eng.hdr_replay_var = NULL; }
                }
            }
            const uint64_t t1 = wf_now_ns();
            uint64_t buf[3u + 4u];
            if ((size_t)read(g_perf_stages.fds[0], buf, sizeof(buf)) != sizeof(buf)) { wf_perf_close_group(&g_perf_stages); return 1; }
            const uint64_t en = buf[1] - g_perf_stages.prev_enabled;
            const uint64_t rn = buf[2] - g_perf_stages.prev_running;
            lrun[p] = en > 0u ? (100.0 * (double)rn / (double)en) : 100.0;
            for (uint32_t e = 0u; e < 4u; e += 1u) { lv[p][e] = buf[3u + e] - g_perf_stages.prev_val[e]; }
            wf_perf_close_group(&g_perf_stages);
            lms[p] = (double)(t1 - t0) / (double)reps / 1e6;
            if (p == 0u) { chk_toks = ptoks / reps; chk_tiles = ptiles / reps; }
        }
        if (lrun[0] < 99.5 || lrun[1] < 99.5) { fprintf(stderr, "FAIL: lex-only multiplexed (%.2f%%, %.2f%%)\\n", lrun[0], lrun[1]); return 1; }
        const double cycA = (double)lv[0][0] / (double)reps;
        const double insA = (double)lv[0][1] / (double)reps;
        const double brA  = (double)lv[0][2] / (double)reps;
        const double bmA  = (double)lv[0][3] / (double)reps;
        const double cycB = (double)lv[1][0] / (double)reps;
        const double stqB = (double)lv[1][1] / (double)reps;
        const double stdB = (double)lv[1][2] / (double)reps;
        const double stliB = (double)lv[1][3] / (double)reps;
        printf("LEX_ONLY_PERF input=%s reps=%u failed=%d tiles=%llu toks=%llu warm_toks=%llu msA=%.3f msB=%.3f runA=%.2f%% runB=%.2f%% cycA_M=%.4f insA_M=%.4f ipc=%.3f brA_M=%.4f bmissA_K=%.3f cycB_M=%.4f stq_K=%.3f stq_pct=%.4f%% stdisp_M=%.4f stli_K=%.3f\\n",
               in_path, reps, (int)eng.failed, (unsigned long long)chk_tiles, (unsigned long long)chk_toks, (unsigned long long)warm_toks,
               lms[0], lms[1], lrun[0], lrun[1],
               cycA / 1e6, insA / 1e6, cycA > 0.0 ? insA / cycA : 0.0, brA / 1e6, bmA / 1e3,
               cycB / 1e6, stqB / 1e3, cycB > 0.0 ? 100.0 * stqB / cycB : 0.0, stdB / 1e6, stliB / 1e3);
        fflush(stdout);
        _exit(0);
    }
    else if (argc >= 2 && strcmp(argv[1], "--perf-stages") == 0)
    {
        result = wf_run_perf_stages_cmd(argc, argv);
    }"""),
])
