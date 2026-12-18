#!/usr/bin/env python3
"""Apply measurement-only passive V4-A probe hooks to disposable src_probe/ tree."""
import sys
from pathlib import Path


def patch_once(path: Path, old: str, new: str, label: str) -> None:
    text = path.read_text()
    cnt = text.count(old)
    if cnt != 1:
        raise RuntimeError(f"[{label}] expected 1 occurrence in {path}, found {cnt}")
    path.write_text(text.replace(old, new, 1))
    print(f"OK [{label}] -> {path.name}")


def main() -> None:
    root = Path(sys.argv[1])

    # 1. c_wavefront.c: forward decl + include v4a_probe.h + unit begin/end + pre-PP chunk hook
    cw = root / "src/buster/compiler/c_wavefront.c"
    patch_once(
        cw,
        "#include <buster/compiler/c_wavefront_intern.c>\n#include <buster/compiler/c_wavefront_pp.c>",
        "static void v4a_note_macro_defined(uint32_t id);\n"
        "#include <buster/compiler/c_wavefront_intern.c>\n"
        '#include "v4a_probe.h"\n'
        "#include <buster/compiler/c_wavefront_pp.c>",
        "include_v4a_probe",
    )
    patch_once(
        cw,
        "static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);",
        "static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);\n    v4a_unit_begin(eng);",
        "unit_begin",
    )
    patch_once(
        cw,
        "                if (use_raw)\n"
        "                {\n"
        "                    wf_intern_tile(eng, 0u);\n"
        "                    raw_end = ltile->count;\n"
        "                    ltile->kind = out_k;\n"
        "                    ltile->data = out_d;\n"
        "                }\n"
        "                else\n"
        "                {\n"
        "                    wf_intern_tile(eng, fill);\n"
        "                }",
        "                if (use_raw)\n"
        "                {\n"
        "                    wf_intern_tile(eng, 0u);\n"
        "                    raw_end = ltile->count;\n"
        "                    v4a_on_pre_pp_chunk(eng, ltile->alt_kind, ltile->alt_data, 0u, raw_end);\n"
        "                    ltile->kind = out_k;\n"
        "                    ltile->data = out_d;\n"
        "                }\n"
        "                else\n"
        "                {\n"
        "                    wf_intern_tile(eng, fill);\n"
        "                    v4a_on_pre_pp_chunk(eng, eng->tile->kind, eng->tile->data, fill, eng->tile->count);\n"
        "                }",
        "pre_pp_chunk",
    )
    patch_once(
        cw,
        "    const uint64_t te0 = timed ? wf_now_ns() : 0u;\n    const bool built = !eng->failed && wf_build_elf(eng);",
        "    if (!eng->failed) { v4a_unit_end(eng); }\n"
        "    const uint64_t te0 = timed ? wf_now_ns() : 0u;\n"
        "    const bool built = !eng->failed && wf_build_elf(eng);",
        "unit_end",
    )

    # 2. c_wavefront_intern.c & c_wavefront_pp.c: note ever_macro_bits
    ci = root / "src/buster/compiler/c_wavefront_intern.c"
    patch_once(
        ci,
        "            eng->is_macro_bits[id >> 6] |= id_bit;",
        "            eng->is_macro_bits[id >> 6] |= id_bit;\n            v4a_note_macro_defined(id);",
        "intern_macro_def",
    )
    cp = root / "src/buster/compiler/c_wavefront_pp.c"
    patch_once(
        cp,
        "            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);",
        "            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            v4a_note_macro_defined(id);",
        "pp_macro_def1",
    )
    patch_once(
        cp,
        "        eng->is_macro_bits[id >> 6] |= id_bit;",
        "        eng->is_macro_bits[id >> 6] |= id_bit;\n        v4a_note_macro_defined(id);",
        "pp_macro_def2",
    )

    # 3. c_wavefront_lower.c: bind_push, bind_pop_to, params, fn_begin/end, lazy unwind, hot binds reads
    cl = root / "src/buster/compiler/c_wavefront_lower.c"

    # Lazy struct & proto unwind counters
    patch_once(
        cl,
        "        const uint32_t saved_undo = eng->undo_count;\n"
        "        WfBind* const saved_locals = eng->lazy_saved_locals;\n"
        "        if (BUSTER_UNLIKELY(saved_undo > 0u))\n"
        "        {\n"
        "            for (int u = (int)saved_undo - 1; u >= 0; u -= 1)\n"
        "            {\n"
        "                const uint32_t uid = eng->undo[u].ident_id;\n"
        "                saved_locals[u] = eng->binds[uid];\n"
        "                eng->binds[uid] = eng->undo[u].prev;\n"
        "            }\n"
        "            eng->undo_count = 0u;\n"
        "        }\n\n"
        "        WfTile* const prev_tile = eng->tile;",
        "        const uint32_t saved_undo = eng->undo_count;\n"
        "        WfBind* const saved_locals = eng->lazy_saved_locals;\n"
        "        if (BUSTER_UNLIKELY(saved_undo > 0u))\n"
        "        {\n"
        "            v4a_on_lazy_unwind(false, saved_undo);\n"
        "            for (int u = (int)saved_undo - 1; u >= 0; u -= 1)\n"
        "            {\n"
        "                const uint32_t uid = eng->undo[u].ident_id;\n"
        "                saved_locals[u] = eng->binds[uid];\n"
        "                eng->binds[uid] = eng->undo[u].prev;\n"
        "            }\n"
        "            eng->undo_count = 0u;\n"
        "        }\n\n"
        "        WfTile* const prev_tile = eng->tile;",
        "lazy_struct_unwind",
    )
    patch_once(
        cl,
        "        const uint32_t saved_undo = eng->undo_count;\n"
        "        WfBind* const saved_locals = eng->lazy_saved_locals;\n"
        "        if (BUSTER_UNLIKELY(saved_undo > 0u))\n"
        "        {\n"
        "            for (int u = (int)saved_undo - 1; u >= 0; u -= 1)\n"
        "            {\n"
        "                const uint32_t uid = eng->undo[u].ident_id;\n"
        "                saved_locals[u] = eng->binds[uid];\n"
        "                eng->binds[uid] = eng->undo[u].prev;\n"
        "            }\n"
        "            eng->undo_count = 0u;\n"
        "        }\n\n"
        "        WfFnParamRes pr = {",
        "        const uint32_t saved_undo = eng->undo_count;\n"
        "        WfBind* const saved_locals = eng->lazy_saved_locals;\n"
        "        if (BUSTER_UNLIKELY(saved_undo > 0u))\n"
        "        {\n"
        "            v4a_on_lazy_unwind(true, saved_undo);\n"
        "            for (int u = (int)saved_undo - 1; u >= 0; u -= 1)\n"
        "            {\n"
        "                const uint32_t uid = eng->undo[u].ident_id;\n"
        "                saved_locals[u] = eng->binds[uid];\n"
        "                eng->binds[uid] = eng->undo[u].prev;\n"
        "            }\n"
        "            eng->undo_count = 0u;\n"
        "        }\n\n"
        "        WfFnParamRes pr = {",
        "lazy_proto_unwind",
    )

    # Dynamic hot binds[] read counters
    patch_once(
        cl,
        "    WfBind bv = binds[id];\n"
        "    if (BUSTER_UNLIKELY(wf_bind_sym_kind(bv) == WF_SYM_FUNC && ((bv >> 32) & 1u) != 0u && eng->fn_proto_idx[id] != 0u))",
        "    g_v4a.dyn_binds_read_call_callee += 1u;\n"
        "    WfBind bv = binds[id];\n"
        "    if (BUSTER_UNLIKELY(wf_bind_sym_kind(bv) == WF_SYM_FUNC && ((bv >> 32) & 1u) != 0u && eng->fn_proto_idx[id] != 0u))",
        "dyn_call_callee",
    )
    patch_once(
        cl,
        "                    if (BUSTER_LIKELY(ak == WF_TOK_IDENT))\n"
        "                    {\n"
        "                        lv = binds[datas[p]];",
        "                    if (BUSTER_LIKELY(ak == WF_TOK_IDENT))\n"
        "                    {\n"
        "                        g_v4a.dyn_binds_read_call_arg += 1u;\n"
        "                        lv = binds[datas[p]];",
        "dyn_call_arg",
    )
    patch_once(
        cl,
        "                    const WfBind bv = eng->binds[id];\n"
        "                    if (BUSTER_LIKELY(wf_bind_is_fast(bv)))\n"
        "                    {\n"
        "                        vtop = bv;",
        "                    g_v4a.dyn_binds_read_eval_expr += 1u;\n"
        "                    const WfBind bv = eng->binds[id];\n"
        "                    if (BUSTER_LIKELY(wf_bind_is_fast(bv)))\n"
        "                    {\n"
        "                        vtop = bv;",
        "dyn_eval_expr",
    )
    patch_once(
        cl,
        "            const WfBind lb = eng->binds[datas[p]];\n"
        "            if (BUSTER_UNLIKELY(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF))",
        "            g_v4a.dyn_binds_read_stmt_head += 1u;\n"
        "            const WfBind lb = eng->binds[datas[p]];\n"
        "            if (BUSTER_UNLIKELY(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF))",
        "dyn_stmt_head",
    )

    # Statement-expression undo pop
    patch_once(
        cl,
        "    while (eng->undo_count > saved_undo)\n"
        "    {\n"
        "        const WfUndo u = eng->undo[--eng->undo_count];\n"
        "        eng->binds[u.ident_id] = u.prev;\n"
        "    }",
        "    v4a_on_bind_pop_to(saved_undo, blk_end, 2u);\n"
        "    while (eng->undo_count > saved_undo)\n"
        "    {\n"
        "        const WfUndo u = eng->undo[--eng->undo_count];\n"
        "        eng->binds[u.ident_id] = u.prev;\n"
        "    }",
        "stmtexpr_pop",
    )

    # wf_bind_push -> add wf_bind_push_at helper
    patch_once(
        cl,
        "static inline __attribute__((always_inline)) void wf_bind_push(WfEngine* eng, uint32_t ident_id, WfBind nb)\n"
        "{\n"
        "    const uint32_t uc = eng->undo_count;\n"
        "    if (BUSTER_LIKELY(uc < BUSTER_WF_MAX_UNDO))\n"
        "    {\n"
        "        const WfBind prev = eng->binds[ident_id];\n"
        "        eng->undo[uc].ident_id = ident_id;\n"
        "        eng->undo[uc].prev_next_callee = eng->fn_next_callee;\n"
        "        eng->undo[uc].prev = prev;\n"
        "        eng->undo_count = uc + 1u;",
        "static inline __attribute__((always_inline)) void wf_bind_push_at(WfEngine* eng, uint32_t ident_id, WfBind nb, uint32_t v4a_tok)\n"
        "{\n"
        "    const uint32_t uc = eng->undo_count;\n"
        "    if (BUSTER_LIKELY(uc < BUSTER_WF_MAX_UNDO))\n"
        "    {\n"
        "        const WfBind prev = eng->binds[ident_id];\n"
        "        v4a_on_bind_push(eng, ident_id, prev, nb, v4a_tok);\n"
        "        eng->undo[uc].ident_id = ident_id;\n"
        "        eng->undo[uc].prev_next_callee = eng->fn_next_callee;\n"
        "        eng->undo[uc].prev = prev;\n"
        "        eng->undo_count = uc + 1u;",
        "wf_bind_push_def",
    )

    # Track v4a_vid_tok in wf_lower_local_decl_loop_cold
    patch_once(
        cl,
        "                if (p < stmt_semi && kinds[p] == WF_TOK_IDENT)\n"
        "                {\n"
        "                    vid = datas[p++];\n"
        "                }\n"
        "                uint32_t fp_dims[8];",
        "                if (p < stmt_semi && kinds[p] == WF_TOK_IDENT)\n"
        "                {\n"
        "                    v4a_vid_tok = p;\n"
        "                    vid = datas[p++];\n"
        "                }\n"
        "                uint32_t fp_dims[8];",
        "vid_tok_fp",
    )
    patch_once(
        cl,
        "            else if (p < stmt_semi && kinds[p] == WF_TOK_IDENT)\n"
        "            {\n"
        "                vid = datas[p++];\n"
        "            }",
        "            else if (p < stmt_semi && kinds[p] == WF_TOK_IDENT)\n"
        "            {\n"
        "                v4a_vid_tok = p;\n"
        "                vid = datas[p++];\n"
        "            }",
        "vid_tok_plain",
    )
    # Declare v4a_vid_tok right next to uint32_t vid = 0u; in wf_lower_local_decl_loop_cold
    patch_once(
        cl,
        "        uint32_t vid = 0u;\n        bool is_fp = false;",
        "        uint32_t vid = 0u;\n        uint32_t v4a_vid_tok = p;\n        bool is_fp = false;",
        "vid_tok_decl",
    )

    # All 8 wf_bind_push call sites -> wf_bind_push_at
    patch_once(cl, "wf_bind_push(eng, vid, wf_bind_sym(WF_SYM_FUNC, dty));",
               "wf_bind_push_at(eng, vid, wf_bind_sym(WF_SYM_FUNC, dty), v4a_vid_tok);", "push1")
    patch_once(cl, "wf_bind_push(eng, vid, wf_bind_sym(is_tls ? WF_SYM_TLS : WF_SYM_GLOBAL_DATA, var_ty));",
               "wf_bind_push_at(eng, vid, wf_bind_sym(is_tls ? WF_SYM_TLS : WF_SYM_GLOBAL_DATA, var_ty), v4a_vid_tok);", "push2")
    patch_once(cl, "wf_bind_push(eng, vid, wf_bind_sym(is_tls ? WF_SYM_TLS : WF_SYM_GLOBAL_DATA, var_ty) | ((uint64_t)sym_idx << 32));",
               "wf_bind_push_at(eng, vid, wf_bind_sym(is_tls ? WF_SYM_TLS : WF_SYM_GLOBAL_DATA, var_ty) | ((uint64_t)sym_idx << 32), v4a_vid_tok);", "push3")
    patch_once(cl, "wf_bind_push(eng, vid, wf_bind_local_reg(preg, var_ty));",
               "wf_bind_push_at(eng, vid, wf_bind_local_reg(preg, var_ty), v4a_vid_tok);", "push4")
    patch_once(cl, "wf_bind_push(eng, vid, wf_bind_local_stack(slot_off, var_ty));",
               "wf_bind_push_at(eng, vid, wf_bind_local_stack(slot_off, var_ty), v4a_vid_tok);", "push5")
    patch_once(
        cl,
        "                    const uint32_t tid = datas[p++];\n                    uint32_t dims[8];",
        "                    const uint32_t v4a_tid_tok = p;\n                    const uint32_t tid = datas[p++];\n                    uint32_t dims[8];",
        "tid_tok_decl",
    )
    patch_once(cl, "wf_bind_push(eng, tid, wf_bind_sym(WF_SYM_TYPEDEF, ty));",
               "wf_bind_push_at(eng, tid, wf_bind_sym(WF_SYM_TYPEDEF, ty), v4a_tid_tok);", "push6")
    patch_once(cl, "wf_bind_push(eng, datas[init_s + 1u], wf_bind_local_stack(next_slot, wf_ty_scalar(2u, false)));",
               "wf_bind_push_at(eng, datas[init_s + 1u], wf_bind_local_stack(next_slot, wf_ty_scalar(2u, false)), init_s + 1u);", "push7")
    patch_once(cl, "            wf_bind_push(eng, vid, nb);",
               "            wf_bind_push_at(eng, vid, nb, q);", "push8")

    # wf_bind_pop_to -> add v4a_tok and pop_ctx args
    patch_once(
        cl,
        "static inline __attribute__((always_inline)) void wf_bind_pop_to(WfEngine* eng, uint32_t mark)\n"
        "{\n"
        "    uint32_t uc = eng->undo_count;\n"
        "    if (uc > mark)",
        "static inline __attribute__((always_inline)) void wf_bind_pop_to_at(WfEngine* eng, uint32_t mark, uint32_t v4a_tok, uint32_t pop_ctx)\n"
        "{\n"
        "    uint32_t uc = eng->undo_count;\n"
        "    if (uc > mark)\n"
        "    {\n"
        "        v4a_on_bind_pop_to(mark, v4a_tok, pop_ctx);\n"
        "    }\n"
        "    if (uc > mark)",
        "wf_bind_pop_to_def",
    )
    # Replace all 6 block-close wf_bind_pop_to(eng, fr.undo_mark); with wf_bind_pop_to_at(eng, fr.undo_mark, p, 0u);
    text = cl.read_text()
    c_pop = text.count("wf_bind_pop_to(eng, fr.undo_mark);")
    if c_pop != 6:
        raise RuntimeError(f"Expected 6 wf_bind_pop_to(eng, fr.undo_mark); got {c_pop}")
    text = text.replace("wf_bind_pop_to(eng, fr.undo_mark);", "wf_bind_pop_to_at(eng, fr.undo_mark, p, 0u);")
    cl.write_text(text)
    print(f"OK [pop_block x6] -> {cl.name}")

    # Function entry, params, and exit
    patch_once(
        cl,
        "    const uint32_t fn_start_lbl = eng->label_count++;\n    eng->undo_count = 0u;",
        "    const uint32_t fn_start_lbl = eng->label_count++;\n    eng->undo_count = 0u;\n    v4a_fn_begin(eng, fn_id, body_start, body_end);",
        "fn_begin",
    )
    # Slow params
    patch_once(
        cl,
        "        const uint32_t pid = param_ids[a];\n"
        "        const uint32_t pty = param_types[a];\n"
        "        if (pid != 0u)\n"
        "        {\n"
        "            if (uc < BUSTER_WF_MAX_UNDO)\n"
        "            {\n"
        "                undo[uc].ident_id = pid;\n"
        "                undo[uc].prev_next_callee = (uint8_t)next_callee;\n"
        "                undo[uc].prev = binds[pid];\n"
        "                uc += 1u;\n"
        "            }",
        "        const uint32_t pid = param_ids[a];\n"
        "        const uint32_t pty = param_types[a];\n"
        "        const WfBind v4a_prev_p = pid != 0u ? binds[pid] : 0u;\n"
        "        if (pid != 0u)\n"
        "        {\n"
        "            if (uc < BUSTER_WF_MAX_UNDO)\n"
        "            {\n"
        "                undo[uc].ident_id = pid;\n"
        "                undo[uc].prev_next_callee = (uint8_t)next_callee;\n"
        "                undo[uc].prev = v4a_prev_p;\n"
        "                uc += 1u;\n"
        "            }",
        "slow_param_prev",
    )
    patch_once(
        cl,
        "                binds[pid] = wf_bind_local_stack(in_disp, pty);\n"
        "            }\n"
        "        }\n"
        "    }\n"
        "    eng->fn_n_gp_params = (uint8_t)n_gp;",
        "                binds[pid] = wf_bind_local_stack(in_disp, pty);\n"
        "            }\n"
        "        }\n"
        "        if (pid != 0u) { v4a_on_param_push(eng, pid, v4a_prev_p, binds[pid]); }\n"
        "    }\n"
        "    eng->fn_n_gp_params = (uint8_t)n_gp;",
        "slow_param_push",
    )
    # Fast params
    patch_once(
        cl,
        "            undo[uc].ident_id = pid;\n"
        "            undo[uc].prev_next_callee = (uint8_t)next_callee;\n"
        "            undo[uc].prev = binds[pid];\n"
        "            uc += 1u;",
        "            const WfBind v4a_prev_p = binds[pid];\n"
        "            undo[uc].ident_id = pid;\n"
        "            undo[uc].prev_next_callee = (uint8_t)next_callee;\n"
        "            undo[uc].prev = v4a_prev_p;\n"
        "            uc += 1u;",
        "fast_param_prev",
    )
    patch_once(
        cl,
        "                binds[pid] = wf_bind_local_stack(next_slot, pty);\n"
        "            }\n"
        "        }\n"
        "        eng->undo_count = uc;",
        "                binds[pid] = wf_bind_local_stack(next_slot, pty);\n"
        "            }\n"
        "            v4a_on_param_push(eng, pid, v4a_prev_p, binds[pid]);\n"
        "        }\n"
        "        eng->undo_count = uc;",
        "fast_param_push",
    )
    # Function end pop + analyzer
    patch_once(
        cl,
        "    wf_bind_pop_to(eng, 0u);\n    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);",
        "    wf_bind_pop_to_at(eng, 0u, body_end, 1u);\n    v4a_fn_end(eng);\n    wf_finish_func_sym_cold(eng, fn_id, ret_type, is_static, fn_start_lbl, fn_end_lbl);",
        "fn_end",
    )

    # 4. tools/wavefront/wf_cc.c: flush report right before _exit(0)
    cc = root / "tools/wavefront/wf_cc.c"
    patch_once(
        cc,
        "                    _exit(0);",
        "                    v4a_flush_report();\n                    _exit(0);",
        "flush_before_exit",
    )
    print("ALL_PATCHES_APPLIED_CLEANLY")


if __name__ == "__main__":
    main()
