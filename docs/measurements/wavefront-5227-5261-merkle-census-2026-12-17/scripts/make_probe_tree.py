#!/usr/bin/env python3
"""Create disposable patched probe tree from clean stock source for buster#5227 / #5261 census."""
import os, shutil, sys

STOCK = sys.argv[1]
PROBE = sys.argv[2]
HEADER = sys.argv[3]

if os.path.exists(PROBE):
    shutil.rmtree(PROBE)
shutil.copytree(STOCK, PROBE)
shutil.copy2(HEADER, os.path.join(PROBE, "src/buster/compiler/c_wavefront_merkle_census.h"))

def patch_file(relpath, edits):
    path = os.path.join(PROBE, relpath)
    with open(path, "r") as f:
        s = f.read()
    for name, old, new in edits:
        cnt = s.count(old)
        if cnt != 1:
            raise RuntimeError(f"{relpath} [{name}]: expected 1 match, got {cnt}")
        s = s.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(s)
    print(f"patched {relpath} ({len(edits)} hunks)")

# 1. c_wavefront_base.h: add mc_taint to WfPpTok, WfTile, WfDeferredInline (CENSUS only)
patch_file("src/buster/compiler/c_wavefront_base.h", [
    ("WfPpTok.mc_taint",
     "    uint32_t src_off;\n    uint32_t hs_off;\n};",
     "    uint32_t src_off;\n    uint32_t hs_off;\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    uint8_t mc_taint;\n#endif\n};"),
    ("WfTile.mc_taint",
     "    uint8_t* kind;\n    uint8_t* tok_len;",
     "#ifdef BUSTER_WF_MERKLE_CENSUS\n    uint8_t mc_taint[BUSTER_WF_TILE_MAX];\n#endif\n    uint8_t* kind;\n    uint8_t* tok_len;"),
    ("WfDeferredInline.mc_body_taint",
     "    bool params_lazy;\n    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n};",
     "    bool params_lazy;\n    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    uint8_t mc_body_taint;\n#endif\n};"),
])

# 2. c_wavefront.c: include header decl + impl, propagate mc_taint across spill drain & tile carryover
patch_file("src/buster/compiler/c_wavefront.c", [
    ("include_decl",
     '#include "buster/compiler/c_wavefront_base.h"',
     '#include "buster/compiler/c_wavefront_base.h"\n#include "buster/compiler/c_wavefront_merkle_census.h"'),
    ("include_impl",
     '#include "buster/compiler/c_wavefront_lower.c"',
     '#include "buster/compiler/c_wavefront_lower.c"\n#define WF_MC_IMPL 1\n#include "buster/compiler/c_wavefront_merkle_census.h"\n#undef WF_MC_IMPL'),
    ("spill_drain_taint",
     "        tile->kind[fill] = t.kind;\n        tile->data[fill] = t.data;",
     "        tile->kind[fill] = t.kind;\n        tile->data[fill] = t.data;\n#ifdef BUSTER_WF_MERKLE_CENSUS\n        tile->mc_taint[fill] = t.mc_taint;\n#endif"),
    ("lex_clear_taint",
     "        // Phase A: Fill tile up to cur_target expanded tokens (draining pp_spill first and stepping cleanly across directives/#include!).",
     "        // Phase A: Fill tile up to cur_target expanded tokens (draining pp_spill first and stepping cleanly across directives/#include!).\n#ifdef BUSTER_WF_MERKLE_CENSUS\n        if (fill < BUSTER_WF_TILE_MAX) { memset(eng->tile->mc_taint + fill, 0, BUSTER_WF_TILE_MAX - fill); }\n#endif"),
    ("defer_save_taint",
     "                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n                eng->pp_work_out[di].data = tile->data[lower_end + di];",
     "                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n                eng->pp_work_out[di].data = tile->data[lower_end + di];\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                eng->pp_work_out[di].mc_taint = tile->mc_taint[lower_end + di];\n#endif"),
    ("defer_restore_giant",
     "                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n                        tile->data[lower_end + di] = eng->pp_work_out[di].data;",
     "                        tile->kind[lower_end + di] = eng->pp_work_out[di].kind;\n                        tile->data[lower_end + di] = eng->pp_work_out[di].data;\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                        tile->mc_taint[lower_end + di] = eng->pp_work_out[di].mc_taint;\n#endif"),
    ("carry_memmove_taint",
     "                memmove(tile->kind, tile->kind + consumed, rem_lower);\n                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));",
     "                memmove(tile->kind, tile->kind + consumed, rem_lower);\n                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                memmove(tile->mc_taint, tile->mc_taint + consumed, rem_lower);\n#endif"),
    ("defer_restore_tail",
     "                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n                tile->data[rem_lower + di] = eng->pp_work_out[di].data;",
     "                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                tile->mc_taint[rem_lower + di] = eng->pp_work_out[di].mc_taint;\n#endif"),
])

# 3. c_wavefront_pp.c: record dynamic macro hits (CENSUS only)
patch_file("src/buster/compiler/c_wavefront_pp.c", [
    ("eval_dynamic_mark",
     "    out.flags = inv->flags & BUSTER_WF_PP_SPACE;\n    out.src_off = inv->src_off;\n    if (m->dyn_kind == 1u)",
     "    out.flags = inv->flags & BUSTER_WF_PP_SPACE;\n    out.src_off = inv->src_off;\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    out.mc_taint = wf_mc_dyn_bit(m->dyn_kind);\n    g_mc_dyn_hit_mask |= out.mc_taint;\n#endif\n    if (m->dyn_kind == 1u)"),
    ("raw_to_tile_clear_taint",
     "    WfTile* const tile = eng->tile;\n    uint8_t* const out_k = tile->kind;\n    uint32_t* const out_d = tile->data;",
     "    WfTile* const tile = eng->tile;\n    uint8_t* const out_k = tile->kind;\n    uint32_t* const out_d = tile->data;\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    if (out_n < BUSTER_WF_TILE_MAX) { memset(tile->mc_taint + out_n, 0, BUSTER_WF_TILE_MAX - out_n); }\n#endif"),
    ("phase2_slow_stop_taint",
     "                    if (!handled)\n                    {\n                        const uint64_t sr = wf_pp_phase2_slow_stop_cold(eng, eng->macro_of_ident[mac_id], in_i, out_n);\n                        out_n = (uint32_t)(sr >> 32);",
     "                    if (!handled)\n                    {\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                        const uint32_t mc_old_out = out_n;\n                        const uint32_t mc_old_spill = eng->pp_spill_tail;\n                        g_mc_dyn_hit_mask = 0u;\n#endif\n                        const uint64_t sr = wf_pp_phase2_slow_stop_cold(eng, eng->macro_of_ident[mac_id], in_i, out_n);\n                        out_n = (uint32_t)(sr >> 32);\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                        if (g_mc_dyn_hit_mask != 0u)\n                        {\n                            for (uint32_t mci = mc_old_out; mci < out_n && mci < BUSTER_WF_TILE_MAX; mci += 1u) { tile->mc_taint[mci] |= g_mc_dyn_hit_mask; }\n                            for (uint32_t mci = mc_old_spill; mci < eng->pp_spill_tail; mci += 1u) { eng->pp_spill[mci].mc_taint |= g_mc_dyn_hit_mask; }\n                        }\n#endif"),
])

# 4. c_wavefront_encode.c: hook wf_encode_flush and wf_flush_and_patch_tile (TIME only)
patch_file("src/buster/compiler/c_wavefront_encode.c", [
    ("encode_flush_enter",
     "    if (total != 0u)\n    {\n        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);",
     "    if (total != 0u)\n    {\n        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n#ifdef BUSTER_WF_MERKLE_TIME\n        wf_mt_enc_enter(eng);\n#endif"),
    ("encode_flush_exit",
     "            eng->mop_count = 0u;\n            wf_perf_pop(eng, prev_stg);",
     "            eng->mop_count = 0u;\n#ifdef BUSTER_WF_MERKLE_TIME\n            wf_mt_enc_exit(eng);\n#endif\n            wf_perf_pop(eng, prev_stg);"),
    ("flush_and_patch_enter",
     "static void wf_flush_and_patch_tile(WfEngine* eng)\n{\n    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);",
     "static void wf_flush_and_patch_tile(WfEngine* eng)\n{\n    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n#ifdef BUSTER_WF_MERKLE_TIME\n    wf_mt_enc_enter(eng);\n#endif"),
    ("flush_and_patch_exit",
     "    eng->label_data_fixup_count = 0u;\n    wf_perf_pop(eng, prev_stg);",
     "    eng->label_data_fixup_count = 0u;\n#ifdef BUSTER_WF_MERKLE_TIME\n    wf_mt_enc_exit(eng);\n#endif\n    wf_perf_pop(eng, prev_stg);"),
])

# 5. c_wavefront_lower.c: timing hooks (TIME only) + taint/dep hooks (CENSUS only)
patch_file("src/buster/compiler/c_wavefront_lower.c", [
    ("member_lookup_census",
     "    else\n    {\n        result = wf_member_lookup_l2(eng, fkey);\n    }\n    return result;\n}",
     "    else\n    {\n        result = wf_member_lookup_l2(eng, fkey);\n    }\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_on_member_lookup(eng, struct_id, field_id, result);\n#endif\n    return result;\n}"),
    ("member_lookup_fi_census",
     "    else\n    {\n        result = wf_member_lookup_l2_fi(eng, fkey, out_fi);\n    }\n    return result;\n}",
     "    else\n    {\n        result = wf_member_lookup_l2_fi(eng, fkey, out_fi);\n    }\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_on_member_lookup(eng, struct_id, field_id, result);\n#endif\n    return result;\n}"),
    ("type_byte_size_census",
     "static uint32_t wf_type_byte_size(WfEngine* eng, uint32_t t)\n{\n    uint32_t result;",
     "static uint32_t wf_type_byte_size(WfEngine* eng, uint32_t t)\n{\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_on_layout_type(eng, t);\n#endif\n    uint32_t result;"),
    ("type_byte_size_fast_census",
     "static inline __attribute__((always_inline)) uint32_t wf_type_byte_size_fast(WfEngine* eng, uint32_t t)\n{\n    uint32_t result;",
     "static inline __attribute__((always_inline)) uint32_t wf_type_byte_size_fast(WfEngine* eng, uint32_t t)\n{\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_on_layout_type(eng, t);\n#endif\n    uint32_t result;"),
    ("type_align_census",
     "static inline uint32_t wf_type_align(WfEngine* eng, uint32_t t)\n{\n    uint32_t result;",
     "static inline uint32_t wf_type_align(WfEngine* eng, uint32_t t)\n{\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_on_layout_type(eng, t);\n#endif\n    uint32_t result;"),
    ("local_static_census",
     "                if (is_static || is_tls)\n                {\n                    uint32_t sym_idx = 0u;",
     "                if (is_static || is_tls)\n                {\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                    wf_mc_on_local_static();\n#endif\n                    uint32_t sym_idx = 0u;"),
    ("inline_asm_census",
     "                                    if (k == WF_TOK_KW_ASM)\n                                    {\n                                        p = wf_lower_inline_asm_cold(eng, p, body_end);",
     "                                    if (k == WF_TOK_KW_ASM)\n                                    {\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                                        wf_mc_on_inline_asm();\n#endif\n                                        p = wf_lower_inline_asm_cold(eng, p, body_end);"),
    ("fn_enter_hooks",
     "    const uint64_t mops_before = eng->stats.total_mops + (uint64_t)eng->mop_count;\n    const uint32_t fn_start_lbl = eng->label_count++;",
     "    const uint64_t mops_before = eng->stats.total_mops + (uint64_t)eng->mop_count;\n#ifdef BUSTER_WF_MERKLE_TIME\n    wf_mt_fn_enter(eng, fn_id, body_len);\n#endif\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_fn_enter(eng, fn_id, ret_type, flags_nparams, body_start, body_end);\n#endif\n    const uint32_t fn_start_lbl = eng->label_count++;"),
    ("fn_exit_hooks",
     "    wf_bind_pop_to(eng, 0u);\n    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);\n    wf_perf_pop(eng, prev_stg);",
     "    wf_bind_pop_to(eng, 0u);\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_fn_after_pop(eng, fn_id, ret_type, flags_nparams, body_start, body_end,\n                       (uint32_t)((eng->stats.total_mops + (uint64_t)eng->mop_count) - mops_before));\n#endif\n    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    wf_mc_fn_after_sym(eng, fn_id);\n#endif\n#ifdef BUSTER_WF_MERKLE_TIME\n    wf_mt_fn_exit(eng, fn_id);\n#endif\n    wf_perf_pop(eng, prev_stg);"),
    ("def_inline_store_1",
     "                const uint32_t toff = wf_inl_store_body(eng, eng->tile, body_start, tok_count);\n                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;\n                defs[eng->inl_def_count++] = (WfDeferredInline){",
     "                const uint32_t toff = wf_inl_store_body(eng, eng->tile, body_start, tok_count);\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                uint8_t mc_bt1 = 0u;\n                for (uint32_t mci = 0u; mci < tok_count && body_start + mci < BUSTER_WF_TILE_MAX; mci += 1u) { mc_bt1 |= eng->tile->mc_taint[body_start + mci]; }\n#endif\n                WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;\n                defs[eng->inl_def_count++] = (WfDeferredInline){\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                    .mc_body_taint = mc_bt1,\n#endif"),
    ("def_inline_store_2",
     "                    const uint32_t toff = wf_inl_store_body(eng, tile, body_start, tok_count);\n                    WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;\n                    defs[eng->inl_def_count++] = (WfDeferredInline){",
     "                    const uint32_t toff = wf_inl_store_body(eng, tile, body_start, tok_count);\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                    uint8_t mc_bt2 = 0u;\n                    for (uint32_t mci = 0u; mci < tok_count && body_start + mci < BUSTER_WF_TILE_MAX; mci += 1u) { mc_bt2 |= tile->mc_taint[body_start + mci]; }\n#endif\n                    WfDeferredInline* const defs = (WfDeferredInline*)eng->inl_defs;\n                    defs[eng->inl_def_count++] = (WfDeferredInline){\n#ifdef BUSTER_WF_MERKLE_CENSUS\n                        .mc_body_taint = mc_bt2,\n#endif"),
    ("def_inline_emit",
     "                wf_lower_function(eng, d->name_id, d->ret_ty, fn_flags, bpos, bpos + d->tok_count - 1u);",
     "#ifdef BUSTER_WF_MERKLE_CENSUS\n                g_mc_cur_def_taint = d->mc_body_taint;\n#endif\n                wf_lower_function(eng, d->name_id, d->ret_ty, fn_flags, bpos, bpos + d->tok_count - 1u);"),
])

# 6. tools/wavefront/wf_driver.c: add --merkle-time and --merkle-census commands
driver_cmds = r'''
#if defined(BUSTER_WF_MERKLE_TIME) || defined(BUSTER_WF_MERKLE_CENSUS)
static bool wf_mc_write_tu_obj(const char* out_dir, const char* corpus_name,
                               const char* in_path, uint32_t in_count)
{
    if (out_dir == NULL || strcmp(out_dir, "none") == 0) { return true; }
    char obuf[1024];
    if (in_count == 1u)
    {
        snprintf(obuf, sizeof(obuf), "%s/%s.o", out_dir, corpus_name);
    }
    else
    {
        const char* slash = strrchr(in_path, '/');
        const char* base = slash != NULL ? slash + 1 : in_path;
        size_t blen = strlen(base);
        if (blen >= 2u && base[blen - 2u] == '.' && base[blen - 1u] == 'c') { blen -= 2u; }
        snprintf(obuf, sizeof(obuf), "%s/%.*s.o", out_dir, (int)blen, base);
    }
    return wf_write_elf_file(&eng, obuf);
}
#endif

#ifdef BUSTER_WF_MERKLE_TIME
static bool wf_mt_run_pass(char* const* files, uint32_t file_count, const char* corpus_name,
                           const char* out_dir, bool reset_first, bool write_objs)
{
    if (file_count > 1u)
    {
        wf_hdr_pool_reset_cold(&eng);
        if (eng.pre_pool != NULL) { wf_pre_pool_clear_cold(eng.pre_pool); }
    }
    for (uint32_t fi = 0u; fi < file_count; fi += 1u)
    {
        if (fi != 0u || reset_first) { wf_engine_reset_warm(&eng); }
        g_mt.cur_tu_idx = fi;
        g_mt.win_cnt = 0u;
        if (!wf_compile_unit_pooled(&eng, files[fi], false))
        {
            fprintf(stderr, "merkle-time compile failed on %s: %s\n", files[fi], eng.fail_reason ? eng.fail_reason : "io");
            return false;
        }
        if (write_objs && !wf_mc_write_tu_obj(out_dir, corpus_name, files[fi], file_count))
        {
            fprintf(stderr, "merkle-time write failed on %s\n", files[fi]);
            return false;
        }
    }
    return true;
}

static int wf_run_merkle_time_cmd(int argc, char** argv)
{
    if (argc < 7)
    {
        fprintf(stderr, "usage: buster-wf-time --merkle-time <reps> <corpus> <out_dir|none> <tsv_out> [compiler flags & files...]\n");
        return 1;
    }
    const uint32_t reps = (uint32_t)strtoul(argv[2], NULL, 10);
    const char* const corpus_name = argv[3];
    const char* const out_dir = argv[4];
    const char* const tsv_out = argv[5];
    if (reps == 0u || reps > WF_MT_MAX_REPS || !wf_engine_init(&eng, BUSTER_WF_SLAB_BYTES))
    {
        return 1;
    }
    static WfCli cli;
    memset(&cli, 0, sizeof(cli));
    for (int i = 6; i < argc; i += 1)
    {
        wf_cli_take(&cli, argc, argv, &i);
    }
    wf_cli_apply(&cli, &eng);
    if (!wf_cli_check(&cli) || cli.in_count == 0u)
    {
        fprintf(stderr, "merkle-time: invalid CLI or no inputs\n");
        return 1;
    }
    eng.batch_mode = (cli.in_count > 1u);
    wf_mt_reset_all();

    // Calibrate empty rdtscp pair cost
    uint64_t cal = 0u;
    for (uint32_t k = 0u; k < 2000u; k += 1u) { volatile uint64_t x = wf_mt_rdtscp(); (void)x; }
    for (uint32_t k = 0u; k < 100000u; k += 1u)
    {
        const uint64_t a = wf_mt_rdtscp();
        const uint64_t b = wf_mt_rdtscp();
        cal += (b - a);
    }
    g_mt.empty_rdtscp_ticks = (double)cal / 100000.0;

    // Warmup + emit .o for parity check
    g_mt.active = false;
    if (!wf_mt_run_pass(cli.in_files, cli.in_count, corpus_name, out_dir, false, strcmp(out_dir, "none") != 0))
    {
        return 1;
    }

    // Hardware perf_stages (Pass 0 uninstrumented ref + Pass 1 per-stage, 4 events, 5 reps)
    static const WfPerfEvSpec core_specs[4] = {
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_CPU_CYCLES, "cycles:u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_INSTRUCTIONS, "instructions:u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, "branches:u" },
        { PERF_TYPE_HARDWARE, PERF_COUNT_HW_BRANCH_MISSES, "branch_misses:u" },
    };
    const uint32_t perf_reps = 5u;
    double min_run = 100.0;
    double uninstr_cyc_m = 0.0;
    eng.perf_stages = NULL;
    if (!wf_perf_open_group(&g_perf_stages, core_specs, 4u)) { perror("perf pass0"); return 1; }
    for (uint32_t r = 0u; r < perf_reps; r += 1u)
    {
        if (!wf_mt_run_pass(cli.in_files, cli.in_count, corpus_name, out_dir, true, strcmp(out_dir, "none") != 0))
        {
            wf_perf_close_group(&g_perf_stages);
            return 1;
        }
    }
    {
        uint64_t buf[7];
        if ((size_t)read(g_perf_stages.fds[0], buf, sizeof(buf)) == sizeof(buf))
        {
            const uint64_t en = buf[1] - g_perf_stages.prev_enabled;
            const uint64_t rn = buf[2] - g_perf_stages.prev_running;
            const double rp = en > 0u ? (100.0 * (double)rn / (double)en) : 100.0;
            if (rp < min_run) { min_run = rp; }
            uninstr_cyc_m = (double)(buf[3] - g_perf_stages.prev_val[0]) / (double)perf_reps / 1e6;
        }
    }
    wf_perf_close_group(&g_perf_stages);

    if (!wf_perf_open_group(&g_perf_stages, core_specs, 4u)) { perror("perf pass1"); return 1; }
    eng.perf_stages = &g_perf_stages;
    for (uint32_t r = 0u; r < perf_reps; r += 1u)
    {
        if (!wf_mt_run_pass(cli.in_files, cli.in_count, corpus_name, out_dir, true, strcmp(out_dir, "none") != 0))
        {
            eng.perf_stages = NULL;
            wf_perf_close_group(&g_perf_stages);
            return 1;
        }
    }
    eng.perf_stages = NULL;
    uint64_t sum_cyc = 0u;
    printf("=== PERF-STAGES (%s, %u TUs, %u reps) ===\n", corpus_name, cli.in_count, perf_reps);
    printf("%-11s %9s %9s %6s %9s %9s %8s\n", "STAGE", "CYCLES_M", "INSNS_M", "IPC", "BRANCH_M", "BMISS_K", "RUN_PCT");
    for (uint32_t s = 0u; s < WF_STG_COUNT; s += 1u)
    {
        double rp = 100.0;
        if (g_perf_stages.stage_enabled[s] > 0u)
        {
            rp = 100.0 * (double)g_perf_stages.stage_running[s] / (double)g_perf_stages.stage_enabled[s];
            if (rp < min_run) { min_run = rp; }
        }
        const uint64_t c = g_perf_stages.stage_val[s][0];
        const uint64_t ins = g_perf_stages.stage_val[s][1];
        const uint64_t br = g_perf_stages.stage_val[s][2];
        const uint64_t bm = g_perf_stages.stage_val[s][3];
        sum_cyc += c;
        printf("%-11s %9.3f %9.3f %6.2f %9.3f %9.2f %7.2f%%\n",
               g_wf_stage_names[s],
               (double)c / (double)perf_reps / 1e6,
               (double)ins / (double)perf_reps / 1e6,
               c > 0u ? (double)ins / (double)c : 0.0,
               (double)br / (double)perf_reps / 1e6,
               (double)bm / (double)perf_reps / 1e3,
               rp);
    }
    const double hw_total_cyc = (double)sum_cyc / (double)perf_reps;
    const double hw_fb_cyc = (double)g_perf_stages.stage_val[WF_STG_FUNC_BODY][0] / (double)perf_reps;
    const double hw_enc_cyc = (double)g_perf_stages.stage_val[WF_STG_ENCODE][0] / (double)perf_reps;
    printf("%-11s %9.3f (uninstr_ref=%.3fM, min_running=%.2f%%)\n\n",
           "SUM_STAGES", hw_total_cyc / 1e6, uninstr_cyc_m, min_run);
    wf_perf_close_group(&g_perf_stages);
    if (min_run < 99.99)
    {
        fprintf(stderr, "FAIL: perf min_running=%.2f%% < 99.99%%\n", min_run);
        return 1;
    }

    // Per-function rdtscp timing reps
    g_mt.active = true;
    g_mt.reps_total = reps;
    for (uint32_t r = 0u; r < reps; r += 1u)
    {
        g_mt.rep = r;
        g_mt.fn_cursor = 0u;
        g_mt.in_fn = false;
        g_mt.enc_depth = 0u;
        g_mt.nested_enc_ticks = 0u;
        if (!wf_mt_run_pass(cli.in_files, cli.in_count, corpus_name, out_dir, true, strcmp(out_dir, "none") != 0))
        {
            return 1;
        }
        if (g_mt.fn_cursor != g_mt.fn_count)
        {
            fprintf(stderr, "FAIL: rep %u fn_cursor %u != %u\n", r, g_mt.fn_cursor, g_mt.fn_count);
            return 1;
        }
    }
    g_mt.active = false;
    wf_mt_write_tsv(tsv_out, corpus_name, hw_fb_cyc, hw_enc_cyc, hw_total_cyc);
    wf_mt_reset_all();
    fflush(stdout);
    _exit(0);
}
#endif

#ifdef BUSTER_WF_MERKLE_CENSUS
static int wf_run_merkle_census_cmd(int argc, char** argv)
{
    if (argc < 8)
    {
        fprintf(stderr, "usage: buster-wf-census --merkle-census <corpus> <out_dir|none> <tsv_out> <dep_tsv|none> <payload_bin|none> [compiler flags & files...]\n");
        return 1;
    }
    const char* const corpus_name = argv[2];
    const char* const out_dir = argv[3];
    const char* const tsv_out = argv[4];
    const char* const dep_out = argv[5];
    const char* const payload_out = argv[6];
    if (!wf_engine_init(&eng, BUSTER_WF_SLAB_BYTES)) { return 1; }

    static WfCli cli;
    memset(&cli, 0, sizeof(cli));
    for (int i = 7; i < argc; i += 1)
    {
        wf_cli_take(&cli, argc, argv, &i);
    }
    wf_cli_apply(&cli, &eng);
    if (!wf_cli_check(&cli) || cli.in_count == 0u)
    {
        fprintf(stderr, "merkle-census: invalid CLI or no inputs\n");
        return 1;
    }
    eng.batch_mode = (cli.in_count > 1u);
    // Disable preamble pool & header replay ONLY in census pass so every dynamic macro in headers executes cleanly
    // while keeping 100% byte-identical .o output!
    eng.pre_pool_off = true;
    eng.dep_track = true;

    FILE* dep_fp = NULL;
    if (strcmp(dep_out, "none") != 0)
    {
        dep_fp = fopen(dep_out, "w");
        if (dep_fp != NULL)
        {
            fprintf(dep_fp, "fn_idx\ttu_idx\tfn_name\tdeps\n");
        }
    }
    const bool want_payload = (strcmp(payload_out, "none") != 0);
    wf_mc_init_state(want_payload, dep_fp);
    g_mc_active = true;

    for (uint32_t fi = 0u; fi < cli.in_count; fi += 1u)
    {
        if (fi != 0u) { wf_engine_reset_warm(&eng); }
        g_mc.cur_tu_idx = fi;
        if (!wf_compile_unit_pooled(&eng, cli.in_files[fi], false))
        {
            fprintf(stderr, "merkle-census compile failed on %s: %s\n", cli.in_files[fi], eng.fail_reason ? eng.fail_reason : "io");
            return 1;
        }
        if (strcmp(out_dir, "none") != 0 && !wf_mc_write_tu_obj(out_dir, corpus_name, cli.in_files[fi], cli.in_count))
        {
            fprintf(stderr, "merkle-census write failed on %s\n", cli.in_files[fi]);
            return 1;
        }
        wf_mc_tu_finish(&eng, fi, cli.in_files[fi]);
    }
    g_mc_active = false;
    if (dep_fp != NULL) { fclose(dep_fp); }
    wf_mc_write_outputs(tsv_out, payload_out);
    printf("=== MERKLE-CENSUS (%s, %u TUs): %u defined+emitted functions ===\n",
           corpus_name, cli.in_count, g_mc.fn_count);
    wf_mc_free_state();
    fflush(stdout);
    _exit(0);
}
#endif
'''

patch_file("tools/wavefront/wf_driver.c", [
    ("add_cmds",
     "int main(int argc, char** argv)\n{",
     driver_cmds + "\nint main(int argc, char** argv)\n{"),
    ("dispatch_cmds",
     '    if (argc >= 2 && strcmp(argv[1], "--perf-stages") == 0)\n    {',
     '#ifdef BUSTER_WF_MERKLE_TIME\n    if (argc >= 2 && strcmp(argv[1], "--merkle-time") == 0)\n    {\n        return wf_run_merkle_time_cmd(argc, argv);\n    }\n#endif\n#ifdef BUSTER_WF_MERKLE_CENSUS\n    if (argc >= 2 && strcmp(argv[1], "--merkle-census") == 0)\n    {\n        return wf_run_merkle_census_cmd(argc, argv);\n    }\n#endif\n    if (argc >= 2 && strcmp(argv[1], "--perf-stages") == 0)\n    {'),
])

print("ALL PATCHES APPLIED CLEANLY.")
