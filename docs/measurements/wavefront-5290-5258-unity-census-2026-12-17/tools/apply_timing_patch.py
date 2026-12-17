import os, shutil, subprocess

ROOT = os.path.expanduser("~/buster-fast-bench/census-5290-5258")
STOCK = os.path.join(ROOT, "stock")
DST = os.path.join(ROOT, "part_a/src_timing")
if os.path.exists(DST):
    shutil.rmtree(DST)
shutil.copytree(os.path.join(STOCK, "src"), os.path.join(DST, "src"))
shutil.copytree(os.path.join(STOCK, "tools"), os.path.join(DST, "tools"))

def patch_file(rel, replacements):
    p = os.path.join(DST, rel)
    with open(p, "r") as f:
        text = f.read()
    for old, new in replacements:
        cnt = text.count(old)
        if cnt != 1:
            raise RuntimeError(f"{rel}: expected 1 match for:\n{old[:180]}\ngot {cnt}")
        text = text.replace(old, new, 1)
    with open(p, "w") as f:
        f.write(text)

# 1. c_wavefront_base.h
patch_file("src/buster/compiler/c_wavefront_base.h", [
    (
        "#include <nmmintrin.h>",
        "#include <nmmintrin.h>\n#include <x86intrin.h>\n#include \"probe_a_timing.h\""
    ),
    (
        "    int32_t hdr_idx;\n};",
        "    int32_t hdr_idx;\n    uint16_t pt_shard;\n};"
    ),
    (
        "    uint32_t keep; // `used`, `constructor` or `destructor`: lowered where it stands in a unity unit too\n};",
        "    uint32_t keep; // `used`, `constructor` or `destructor`: lowered where it stands in a unity unit too\n"
        "    uint16_t pt_shard;\n};"
    ),
    (
        "    uint8_t pp_dep_capture_on;",
        "    uint8_t pp_dep_capture_on;\n"
        "    uint16_t pt_tile_shard;\n"
        "    uint16_t pt_lower_shard;\n"
        "    uint32_t pt_cur_fill;\n"
        "    uint32_t pt_rep_counter;\n"
        "    uint64_t pt_lex_io_tsc;\n"
        "    uint64_t pt_nested_fn_tsc;\n"
        "    uint64_t pt_nested_enc_tsc;\n"
        "    uint64_t pt_nested_enc_in_fn_tsc;\n"
        "    bool     pt_in_fn_body;\n"
        "    bool     pt_in_encode;"
    ),
    (
        "    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n};",
        "    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n"
        "    uint16_t pt_shard;\n};"
    ),
])

# 2. c_wavefront_pp.c (all 4 include-push paths + exact open/read/mmap timing & counters)
patch_file("src/buster/compiler/c_wavefront_pp.c", [
    (
        "static int wf_pp_open_include_cold(WfEngine* eng, const char* name, bool is_angled, bool is_next,\n                                   char* out_path, uint32_t out_cap, uint32_t* out_dir_idx)\n{",
        "static uint32_t wf_pt_calc_brace_depth(const WfEngine* eng)\n"
        "{\n"
        "    int32_t d = eng->stream_init.active ? 1 : 0;\n"
        "    const uint8_t* k = eng->tile->kind_buf0;\n"
        "    const uint32_t n = eng->pt_cur_fill;\n"
        "    for (uint32_t i = 0u; i < n; i += 1u) { if (k[i] == WF_TOK_LBRACE) d += 1; else if (k[i] == WF_TOK_RBRACE && d > 0) d -= 1; }\n"
        "    return (uint32_t)(d > 0 ? d : 0);\n"
        "}\n\n"
        "static int wf_pp_open_include_cold(WfEngine* eng, const char* name, bool is_angled, bool is_next,\n                                   char* out_path, uint32_t out_cap, uint32_t* out_dir_idx)\n{"
    ),
    # Site 1: cond-header specialized push
    (
        "                                            nf->if_depth_base = eng->pp_if_depth;\n                                            nf->hdr_idx = -1;\n                                            eng->cur_src_start = s0;",
        "                                            nf->if_depth_base = eng->pp_if_depth;\n                                            nf->hdr_idx = -1;\n"
        "                                            nf->pt_shard = wf_pt_on_include_enter(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth,\n"
        "                                                (const char*)(eng->src_arena + path_off), cur - s0, wf_pt_needs_brace_depth(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth, (const char*)(eng->src_arena + path_off)) ? wf_pt_calc_brace_depth(eng) : 0u);\n"
        "                                            wf_pt_note_hdr_hit();\n"
        "                                            eng->cur_src_start = s0;"
    ),
    # Site 2: wf_pp_push_cached_hdr_cold
    (
        "                nf->if_depth_base = eng->pp_if_depth;\n                nf->hdr_idx = hit;\n                eng->cur_src_start = ce->src_start;",
        "                nf->if_depth_base = eng->pp_if_depth;\n                nf->hdr_idx = hit;\n"
        "                nf->pt_shard = wf_pt_on_include_enter(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth,\n"
        "                    (const char*)(eng->src_arena + ce->path_off), ce->src_end - ce->src_start, wf_pt_needs_brace_depth(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth, (const char*)(eng->src_arena + ce->path_off)) ? wf_pt_calc_brace_depth(eng) : 0u);\n"
        "                wf_pt_note_hdr_hit();\n"
        "                eng->cur_src_start = ce->src_start;"
    ),
    # Site 3: wf_pp_push_fd_cold (VFS reuse / mmap / read counters + push)
    (
        "                        reused_vfs = true;\n                        wf_hdr_fd_done(eng, fd);",
        "                        reused_vfs = true;\n                        wf_pt_note_vfs_hit();\n                        wf_hdr_fd_done(eng, fd);"
    ),
    (
        "                                    mapped_inc = true;\n                                    wf_hdr_fd_done(eng, fd);",
        "                                    mapped_inc = true;\n                                    wf_pt_note_mmap(fsz);\n                                    wf_hdr_fd_done(eng, fd);"
    ),
    (
        "                                wf_hdr_fd_done(eng, fd);\n                                memset(eng->src_arena + start + got, 0, BUSTER_WF_SRC_PAD);",
        "                                wf_pt_note_read(got);\n                                wf_hdr_fd_done(eng, fd);\n                                memset(eng->src_arena + start + got, 0, BUSTER_WF_SRC_PAD);"
    ),
    (
        "                        nf->if_depth_base = eng->pp_if_depth;\n                        nf->hdr_idx = cidx;\n                        eng->cur_src_start = start;",
        "                        nf->if_depth_base = eng->pp_if_depth;\n                        nf->hdr_idx = cidx;\n"
        "                        nf->pt_shard = wf_pt_on_include_enter(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth,\n"
        "                            full_path, got, wf_pt_needs_brace_depth(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth, full_path) ? wf_pt_calc_brace_depth(eng) : 0u);\n"
        "                        eng->cur_src_start = start;"
    ),
    # Site 4: VFS fast-path in wf_pp_handle_include_impl_cold (hit in persistent VFS during warm runs)
    (
        "                                    nf->if_depth_base = eng->pp_if_depth;\n                                    nf->hdr_idx = cidx;\n                                    eng->cur_src_start = ve->src_start;",
        "                                    nf->if_depth_base = eng->pp_if_depth;\n                                    nf->hdr_idx = cidx;\n"
        "                                    nf->pt_shard = wf_pt_on_include_enter(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth,\n"
        "                                        (const char*)(eng->src_arena + ve->path_off), ve->src_end - ve->src_start, wf_pt_needs_brace_depth(eng->inc_stack[eng->inc_depth - 1u].pt_shard, eng->inc_depth, (const char*)(eng->src_arena + ve->path_off)) ? wf_pt_calc_brace_depth(eng) : 0u);\n"
        "                                    wf_pt_note_vfs_hit();\n"
        "                                    eng->cur_src_start = ve->src_start;"
    ),
    # Timing around wf_pp_open_include_cold + wf_pp_push_fd_cold
    (
        "                        const int fd = wf_pp_open_include_cold(eng, name, is_angled, is_next, resolved, (uint32_t)sizeof(resolved), &dir_idx);",
        "                        const uint64_t pt_io0 = __rdtsc();\n"
        "                        const int fd = wf_pp_open_include_cold(eng, name, is_angled, is_next, resolved, (uint32_t)sizeof(resolved), &dir_idx);"
    ),
    (
        "                            const uint64_t rpos = wf_pp_push_fd_cold(eng, fd, resolved, dir_idx, next, !is_next);",
        "                            wf_pt_note_open();\n"
        "                            const uint64_t rpos = wf_pp_push_fd_cold(eng, fd, resolved, dir_idx, next, !is_next);\n"
        "                            const uint64_t pt_iod = __rdtsc() - pt_io0;\n"
        "                            eng->pt_lex_io_tsc += pt_iod;\n"
        "                            wf_pt_add_open_read(eng->inc_stack[eng->inc_depth].pt_shard, pt_iod);"
    ),
])

# 3. c_wavefront_encode.c (PRESERVE label_data_fixup_count!)
patch_file("src/buster/compiler/c_wavefront_encode.c", [
    (
        "        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);",
        "        const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n"
        "        const bool pt_top_enc = !eng->pt_in_encode;\n"
        "        const uint64_t pt_e0 = pt_top_enc ? __rdtsc() : 0u;\n"
        "        if (pt_top_enc) { eng->pt_in_encode = true; }"
    ),
    (
        "            eng->mop_count = 0u;\n            wf_perf_pop(eng, prev_stg);",
        "        if (pt_top_enc)\n"
        "        {\n"
        "            const uint64_t de = __rdtsc() - pt_e0;\n"
        "            eng->pt_in_encode = false;\n"
        "            eng->pt_nested_enc_tsc += de;\n"
        "            if (eng->pt_in_fn_body) { eng->pt_nested_enc_in_fn_tsc += de; }\n"
        "            wf_pt_add_encode(eng->pt_lower_shard, de, eng->emitting_deferred);\n"
        "        }\n"
        "            eng->mop_count = 0u;\n            wf_perf_pop(eng, prev_stg);"
    ),
    (
        "    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n    wf_encode_flush(eng);",
        "    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n"
        "    const bool pt_top_enc = !eng->pt_in_encode;\n"
        "    const uint64_t pt_e0 = pt_top_enc ? __rdtsc() : 0u;\n"
        "    if (pt_top_enc) { eng->pt_in_encode = true; }\n"
        "    wf_encode_flush(eng);"
    ),
    (
        "    eng->label_data_fixup_count = 0u;\n    wf_perf_pop(eng, prev_stg);\n}",
        "    eng->label_data_fixup_count = 0u;\n"
        "    if (pt_top_enc)\n"
        "    {\n"
        "        const uint64_t de = __rdtsc() - pt_e0;\n"
        "        eng->pt_in_encode = false;\n"
        "        eng->pt_nested_enc_tsc += de;\n"
        "        if (eng->pt_in_fn_body) { eng->pt_nested_enc_in_fn_tsc += de; }\n"
        "        wf_pt_add_encode(eng->pt_lower_shard, de, eng->emitting_deferred);\n"
        "    }\n"
        "    wf_perf_pop(eng, prev_stg);\n}"
    ),
])

# 4. c_wavefront_lower.c
patch_file("src/buster/compiler/c_wavefront_lower.c", [
    (
        "    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FUNC_BODY);\n    const bool is_static = (flags_nparams & 1u) != 0u;",
        "    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FUNC_BODY);\n"
        "    const uint64_t pt_f0 = __rdtsc();\n"
        "    const uint64_t pt_enc_before = eng->pt_nested_enc_in_fn_tsc;\n"
        "    const uint64_t pt_mops_before = eng->stats.total_mops + eng->mop_count;\n"
        "    const bool prev_in_fn = eng->pt_in_fn_body;\n"
        "    eng->pt_in_fn_body = true;\n"
        "    const bool is_static = (flags_nparams & 1u) != 0u;"
    ),
    (
        "    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);\n    wf_perf_pop(eng, prev_stg);\n}",
        "    eng->pt_in_fn_body = prev_in_fn;\n"
        "    {\n"
        "        const uint64_t df = __rdtsc() - pt_f0;\n"
        "        const uint64_t denc = eng->pt_nested_enc_in_fn_tsc - pt_enc_before;\n"
        "        const uint64_t pure_fn = (df > denc) ? (df - denc) : 0u;\n"
        "        const uint64_t dmops = (eng->stats.total_mops + eng->mop_count) - pt_mops_before;\n"
        "        eng->pt_nested_fn_tsc += pure_fn;\n"
        "        wf_pt_add_func_body(eng->pt_lower_shard, pure_fn, eng->emitting_deferred, (uint32_t)dmops);\n"
        "    }\n"
        "    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);\n    wf_perf_pop(eng, prev_stg);\n}"
    ),
    (
        "    bool result;\n    bool done = false;\n    // In a unity unit wf_flush_queued_fns",
        "    const uint16_t def_shard = eng->pt_lower_shard;\n    bool result;\n    bool done = false;\n    // In a unity unit wf_flush_queued_fns"
    ),
    (
        "                    .pack = eng->pragma_pack,\n                };",
        "                    .pack = eng->pragma_pack,\n                    .pt_shard = def_shard,\n                };"
    ),
    (
        "                        .params_lazy = true,\n                        .pack = eng->pragma_pack,\n                    };",
        "                        .params_lazy = true,\n                        .pack = eng->pragma_pack,\n                        .pt_shard = eng->pt_lower_shard,\n                    };"
    ),
    (
        "        const uint8_t saved_extra = eng->last_ty_extra;",
        "        const uint8_t saved_extra = eng->last_ty_extra;\n        const uint16_t saved_ps = eng->pt_lower_shard;"
    ),
    (
        "            const WfFnJob job = qfn[i];\n            if (__builtin_expect(lazy, 0))",
        "            const WfFnJob job = qfn[i];\n            eng->pt_lower_shard = job.pt_shard;\n            if (__builtin_expect(lazy, 0))"
    ),
    (
        "        eng->last_ty_extra = saved_extra;",
        "        eng->last_ty_extra = saved_extra;\n        eng->pt_lower_shard = saved_ps;"
    ),
    (
        "                d->emitted = true;\n                progress = true;",
        "                d->emitted = true;\n                progress = true;\n                eng->pt_lower_shard = d->pt_shard;"
    ),
])

lp = os.path.join(DST, "src/buster/compiler/c_wavefront_lower.c")
with open(lp, "r") as f:
    ltxt = f.read()
assert "= (WfFnJob){" in ltxt
ltxt = ltxt.replace("= (WfFnJob){", "= (WfFnJob){ .pt_shard = eng->pt_lower_shard,")
with open(lp, "w") as f:
    f.write(ltxt)

# 5. c_wavefront.c (scoped to wf_compile_memory)
cp = os.path.join(DST, "src/buster/compiler/c_wavefront.c")
with open(cp, "r") as f:
    full = f.read()
m0 = full.index("static bool wf_compile_memory(WfEngine* eng, bool timed)")
m1 = full.index("\n// ---------------------------------------------------------------------------\n// #4961 M2.6c:", m0 + 40)
seg = full[m0:m1]

cw_repls = [
    (
        "    wf_prepare_unit_cold(eng);\n    uint32_t fill = 0u;",
        "    const uint64_t pt_t_start = __rdtsc();\n"
        "    if (wf_pt_get_proc_start() != 0u) { wf_pt_set_init_tsc(pt_t_start - wf_pt_get_proc_start()); }\n"
        "    wf_prepare_unit_cold(eng);\n"
        "    eng->inc_stack[0].pt_shard = 0u;\n"
        "    wf_pt_init(eng->inc_stack[0].file_path_len > 0u ? (const char*)(eng->src_arena + eng->inc_stack[0].file_path_off) : \"<mem>\", eng->src_len);\n"
        "    eng->pt_tile_shard = 0u;\n"
        "    eng->pt_lower_shard = 0u;\n"
        "    eng->pt_cur_fill = 0u;\n"
        "    eng->pt_lex_io_tsc = 0u;\n"
        "    eng->pt_nested_fn_tsc = 0u;\n"
        "    eng->pt_nested_enc_tsc = 0u;\n"
        "    eng->pt_nested_enc_in_fn_tsc = 0u;\n"
        "    eng->pt_in_fn_body = false;\n"
        "    eng->pt_in_encode = false;\n"
        "    uint32_t fill = 0u;"
    ),
    (
        "        if (fill == 0u)\n        {\n            eng->tile->saw_float = false;\n        }",
        "        bool pt_did_lex_in_tile = false;\n        if (fill == 0u)\n        {\n            eng->tile->saw_float = false;\n        }"
    ),
    (
        "            if (fill >= defer_cap)\n            {\n                break;\n            }\n\n            const uint32_t prev_fill = fill;",
        "            if (fill >= defer_cap)\n            {\n                break;\n            }\n"
        "            if (pt_did_lex_in_tile && fill > 0u && !eng->pp_deferred_macro && eng->pp_spill_head == eng->pp_spill_tail)\n"
        "            {\n"
        "                const uint16_t nxt_sh = wf_pt_active_shard(eng, true);\n"
        "                if (nxt_sh != eng->pt_tile_shard)\n"
        "                {\n"
        "                    break;\n"
        "                }\n"
        "            }\n"
        "            const uint32_t prev_fill = fill;\n"
        "            eng->pt_cur_fill = fill;"
    ),
    (
        "            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n            const uint64_t t0 = timed ? wf_now_ns() : 0u;",
        "            const uint32_t ps_lex = wf_perf_push(eng, WF_STG_LEX);\n"
        "            const uint16_t pt_pre_sh = wf_pt_active_shard(eng, true);\n"
        "            const uint64_t pt_io_before = eng->pt_lex_io_tsc;\n"
        "            const uint64_t pt_l0 = __rdtsc();\n"
        "            const uint64_t t0 = timed ? wf_now_ns() : 0u;"
    ),
    (
        "            const uint64_t t1 = timed ? wf_now_ns() : 0u;\n            wf_perf_pop(eng, ps_lex);",
        "            const uint64_t pt_l1 = __rdtsc();\n            const uint64_t t1 = timed ? wf_now_ns() : 0u;\n"
        "            wf_perf_pop(eng, ps_lex);\n"
        "            const uint16_t pt_post_sh = wf_pt_active_shard(eng, true);\n"
        "            const uint32_t pt_raw_got = use_raw ? raw_end : (n > fill ? (n - fill) : 0u);\n"
        "            (void)pt_pre_sh; const uint16_t pt_cur_sh = pt_post_sh;\n"
        "            if (fill == 0u || !pt_did_lex_in_tile) { eng->pt_tile_shard = pt_cur_sh; }\n"
        "            pt_did_lex_in_tile = true;\n"
        "            const uint64_t pt_io_d = eng->pt_lex_io_tsc - pt_io_before;\n"
        "            const uint64_t pt_lex_pure = (pt_l1 - pt_l0 > pt_io_d) ? (pt_l1 - pt_l0 - pt_io_d) : 0u;\n"
        "            wf_pt_add_lex_pure(pt_cur_sh, pt_lex_pure, pt_raw_got);"
    ),
    (
        "                const uint32_t ps_int = wf_perf_push(eng, WF_STG_INTERN);",
        "                const uint32_t ps_int = wf_perf_push(eng, WF_STG_INTERN);\n                const uint64_t pt_i0 = __rdtsc();"
    ),
    (
        "                const uint64_t t2 = timed ? wf_now_ns() : 0u;\n                wf_perf_pop(eng, ps_int);",
        "                const uint64_t pt_i1 = __rdtsc();\n                const uint64_t t2 = timed ? wf_now_ns() : 0u;\n"
        "                wf_perf_pop(eng, ps_int);\n                wf_pt_add_intern(pt_cur_sh, pt_i1 - pt_i0);"
    ),
    (
        "                const uint32_t ps_pp = wf_perf_push(eng, WF_STG_PP);\n                const bool chunk_eof",
        "                const uint32_t ps_pp = wf_perf_push(eng, WF_STG_PP);\n                const uint64_t pt_p0 = __rdtsc();\n                const bool chunk_eof"
    ),
    (
        "                const uint64_t t2b = timed ? wf_now_ns() : 0u;\n                wf_perf_pop(eng, ps_pp);",
        "                const uint64_t pt_p1 = __rdtsc();\n                const uint64_t t2b = timed ? wf_now_ns() : 0u;\n"
        "                wf_perf_pop(eng, ps_pp);\n"
        "                wf_pt_add_pp(pt_cur_sh, pt_p1 - pt_p0, fill > prev_fill ? (fill - prev_fill) : 0u);\n"
        "                eng->pt_cur_fill = fill;"
    ),
    (
        "        const uint64_t t2 = timed ? wf_now_ns() : 0u;\n        tile->count = lower_end;",
        "        const uint64_t pt_s0 = __rdtsc();\n        const uint64_t t2 = timed ? wf_now_ns() : 0u;\n        tile->count = lower_end;"
    ),
    (
        "        wf_perf_pop(eng, ps_st);\n        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);",
        "        const uint64_t pt_s1 = __rdtsc();\n        wf_perf_pop(eng, ps_st);\n"
        "        wf_pt_add_struct(eng->pt_tile_shard, pt_s1 - pt_s0);\n"
        "        eng->pt_lower_shard = eng->pt_tile_shard;\n"
        "        const uint64_t pt_fn0 = eng->pt_nested_fn_tsc;\n"
        "        const uint64_t pt_en0 = eng->pt_nested_enc_tsc;\n"
        "        const uint64_t pt_lw0 = __rdtsc();\n"
        "        const uint32_t consumed = wf_lower_tile(eng, true_eof && !has_defer);\n"
        "        const uint64_t pt_lw_tot = __rdtsc() - pt_lw0;\n"
        "        const uint64_t pt_lw_sub = (eng->pt_nested_fn_tsc - pt_fn0) + (eng->pt_nested_enc_tsc - pt_en0);\n"
        "        wf_pt_add_file_scope(eng->pt_tile_shard, pt_lw_tot > pt_lw_sub ? (pt_lw_tot - pt_lw_sub) : 0u);"
    ),
    (
        "            if ((eng->unity_pop_stage & 1u) != 0u && eng->ident_count >= 34816u)\n            {\n                wf_pop_unity_wave2_cold(eng);\n            }\n            if ((eng->unity_pop_stage & 2u) != 0u && eng->data_used >= 65536u)\n            {\n                wf_pop_unity_data_cold(eng);\n            }",
        "            if ((eng->unity_pop_stage & 1u) != 0u && eng->ident_count >= 34816u)\n            {\n                const uint64_t p0 = __rdtsc();\n                wf_pop_unity_wave2_cold(eng);\n                wf_pt_add_unity_pop(__rdtsc() - p0);\n            }\n            if ((eng->unity_pop_stage & 2u) != 0u && eng->data_used >= 65536u)\n            {\n                const uint64_t p0 = __rdtsc();\n                wf_pop_unity_data_cold(eng);\n                wf_pt_add_unity_pop(__rdtsc() - p0);\n            }"
    ),
    (
        "        const uint64_t ti0 = timed ? wf_now_ns() : 0u;\n        wf_emit_referenced_inlines_cold(eng);",
        "        const uint64_t ti0 = timed ? wf_now_ns() : 0u;\n"
        "        const uint64_t pt_dfn0 = eng->pt_nested_fn_tsc;\n"
        "        const uint64_t pt_den0 = eng->pt_nested_enc_tsc;\n"
        "        const uint64_t pt_def0 = __rdtsc();\n"
        "        wf_emit_referenced_inlines_cold(eng);\n"
        "        const uint64_t pt_def_tot = __rdtsc() - pt_def0;\n"
        "        const uint64_t pt_def_sub = (eng->pt_nested_fn_tsc - pt_dfn0) + (eng->pt_nested_enc_tsc - pt_den0);\n"
        "        wf_pt_set_defer_ovh(pt_def_tot > pt_def_sub ? (pt_def_tot - pt_def_sub) : 0u);"
    ),
    (
        "    const uint64_t te0 = timed ? wf_now_ns() : 0u;\n    const bool built = !eng->failed && wf_build_elf(eng);\n    const uint64_t te1 = timed ? wf_now_ns() : 0u;",
        "    const uint64_t pt_e0 = __rdtsc();\n"
        "    const uint64_t te0 = timed ? wf_now_ns() : 0u;\n"
        "    const bool built = !eng->failed && wf_build_elf(eng);\n"
        "    const uint64_t te1 = timed ? wf_now_ns() : 0u;\n"
        "    const uint64_t pt_e1 = __rdtsc();\n"
        "    wf_pt_set_elf_write(pt_e1 - pt_e0);\n"
        "    wf_pt_set_total_tsc(pt_e1 - pt_t_start);\n"
        "    if (built && wf_pt_has_out())\n"
        "    {\n"
        "        wf_libc_need();\n"
        "        wf_pt_dump_fd(eng->pt_rep_counter++);\n"
        "    }"
    ),
]
for old, new in cw_repls:
    cnt = seg.count(old)
    if cnt != 1:
        raise RuntimeError(f"wf_compile_memory: expected 1 match for:\n{old[:180]}\ngot {cnt}")
    seg = seg.replace(old, new, 1)

full = full[:m0] + seg + full[m1:]
full += """
uint32_t wf_pt_get_inc_depth(const WfEngine* eng) { return eng->inc_depth; }
uint16_t wf_pt_get_inc_shard(const WfEngine* eng, uint32_t depth) { return eng->inc_stack[depth].pt_shard; }
"""
with open(cp, "w") as f:
    f.write(full)

# 6. wf_driver.c & wf_cc_start.c: mark proc start + envp parsing
patch_file("tools/wavefront/wf_driver.c", [
    (
        "int main(int argc, char** argv)\n{",
        "extern char** environ;\nint main(int argc, char** argv)\n{\n    wf_pt_mark_proc_start((const char* const*)environ);"
    ),
])

patch_file("tools/wavefront/wf_cc_start.c", [
    (
        "    wf_cc_entry_sp = entry_sp;\n    wf_libc_late = true;",
        "    wf_cc_entry_sp = entry_sp;\n"
        "    wf_libc_late = true;\n"
        "    wf_pt_mark_proc_start((const char* const*)(entry_sp + 2u + entry_sp[0]));"
    ),
    (
        "    else\n    {\n        result = wf_cc_main(argc, argv);\n    }",
        "    else\n    {\n        extern char** environ;\n        wf_pt_mark_proc_start((const char* const*)environ);\n        result = wf_cc_main(argc, argv);\n    }"
    ),
])

res = subprocess.run(
    ["diff", "-ruN", os.path.join(STOCK, "src/buster/compiler"), os.path.join(DST, "src/buster/compiler")],
    capture_output=True, text=True
)
with open(os.path.join(ROOT, "part_a/probe_a_timing.patch"), "w") as f:
    f.write(res.stdout)
print("Patched src_timing cleanly! patch bytes:", len(res.stdout))
