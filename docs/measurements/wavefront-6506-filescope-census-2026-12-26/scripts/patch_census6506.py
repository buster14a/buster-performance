#!/usr/bin/env python3
"""Patch a throwaway copy of buster src/ + tools/ with fsk6506.h hardware-counter census hooks."""
import os
import shutil
import sys

if len(sys.argv) != 4:
    sys.exit("Usage: patch_census6506.py <repo_root> <fsk6506.h> <out_dir>")

REPO, FSK_H, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
shutil.rmtree(OUT, ignore_errors=True)
os.makedirs(OUT)
for d in ("src", "tools"):
    shutil.copytree(os.path.join(REPO, d), os.path.join(OUT, d))

C = os.path.join(OUT, "src", "buster", "compiler")
shutil.copyfile(FSK_H, os.path.join(C, "fsk6506.h"))

def rep_file(path, reps):
    with open(path, "r") as f:
        s = f.read()
    for old, new, n in reps:
        cnt = s.count(old)
        if cnt != n:
            sys.exit(f"PATCH FAIL in {path}: expected {n}, got {cnt} for:\n{old[:160]}")
        s = s.replace(old, new)
    with open(path, "w") as f:
        f.write(s)

# 1. tools/wavefront/wf_cc.c: print census report before _exit(0)
rep_file(os.path.join(OUT, "tools", "wavefront", "wf_cc.c"), [
    ("                    _exit(0);\n", "                    { fsk_report(&eng); _exit(0); }\n", 2),
])

# 2. src/buster/compiler/c_wavefront.c: resolve events at TU end right before wf_build_elf
rep_file(os.path.join(C, "c_wavefront.c"), [
    ("    const bool built = !eng->failed && wf_build_elf(eng);\n",
     "    if (!eng->failed) { fsk_unit_resolve(eng); }\n    const bool built = !eng->failed && wf_build_elf(eng);\n", 1),
])

# 3. src/buster/compiler/c_wavefront_encode.c: exclude wf_flush_and_patch_tile (ENCODE) from FILE_SCOPE total
rep_file(os.path.join(C, "c_wavefront_encode.c"), [
    ("static void wf_flush_and_patch_tile(WfEngine* eng)\n{\n    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n",
     "static void fsk_excl_in(void);\nstatic void fsk_excl_out(void);\nstatic void wf_flush_and_patch_tile(WfEngine* eng)\n{\n    fsk_excl_in();\n    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_ENCODE);\n", 1),
    ("    eng->fn_fixup_count = 0u;\n    wf_perf_pop(eng, prev_stg);\n}\n",
     "    eng->fn_fixup_count = 0u;\n    wf_perf_pop(eng, prev_stg);\n    fsk_excl_out();\n}\n", 1),
])

# 4. src/buster/compiler/c_wavefront_lower.c: wrap FILE_SCOPE + exclusions + materialization + declaration categories
rep_file(os.path.join(C, "c_wavefront_lower.c"), [
    ("BUSTER_WF_COLD\nstatic bool wf_lower_tile_slow_decl_cold(WfEngine* eng, uint32_t count, WfSlowDecl* io)",
     '#include "fsk6506.h"\nBUSTER_WF_COLD\nstatic bool wf_lower_tile_slow_decl_cold(WfEngine* eng, uint32_t count, WfSlowDecl* io)', 1),

    # Forward decls for hooks used earlier in file
    ("static void wf_flush_queued_fns(WfEngine* eng);\n",
     "static void fsk_excl_in(void);\nstatic void fsk_excl_out(void);\nstatic void fsk_note_proto_mat(uint32_t id);\nstatic void fsk_note_struct_mat(uint32_t sid);\nstatic void fsk_note_struct_def(uint32_t sid);\nstatic void wf_flush_queued_fns(WfEngine* eng);\n", 1),

    # Track completed struct sid (incl. forward-declared structs)
    ("    eng->decl_is_packed = decl_packed;\n    return result;\n}\n",
     "    if (has_body && result != 0u) { fsk_note_struct_def(result); }\n    eng->decl_is_packed = decl_packed;\n    return result;\n}\n", 1),

    # Track lazy struct materialization
    ("        eng->structs[sid].has_lazy = false;\n        const WfLazyStruct ls = eng->lazy_structs[sid];\n",
     "        fsk_note_struct_mat(sid);\n        eng->structs[sid].has_lazy = false;\n        const WfLazyStruct ls = eng->lazy_structs[sid];\n", 1),

    # Track lazy proto materialization
    ("static void wf_materialize_fn_proto_cold(WfEngine* eng, uint32_t name_id)\n{\n    const uint16_t pidx = eng->fn_proto_idx[name_id];\n",
     "static void wf_materialize_fn_proto_cold(WfEngine* eng, uint32_t name_id)\n{\n    const uint16_t pidx = eng->fn_proto_idx[name_id];\n    if (pidx != 0u) { fsk_note_proto_mat(name_id); }\n", 1),

    # Exclude wf_flush_queued_fns (FUNC_BODY) from FILE_SCOPE total & item timers
    ("static void wf_flush_queued_fns(WfEngine* eng)\n{\n    const uint32_t n = eng->qfn_count;\n    if (n != 0u)\n    {\n",
     "static void wf_flush_queued_fns(WfEngine* eng)\n{\n    const uint32_t n = eng->qfn_count;\n    if (n != 0u)\n    {\n        fsk_excl_in();\n", 1),
    ("        eng->cur_param_kr_promoted_mask = 0u;\n    }\n}\n",
     "        eng->cur_param_kr_promoted_mask = 0u;\n        fsk_excl_out();\n    }\n}\n", 1),

    # Tile-level FILE_SCOPE timer
    ("    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FILE_SCOPE);\n",
     "    const uint32_t prev_stg = wf_perf_push(eng, WF_STG_FILE_SCOPE);\n    fsk_tile_enter();\n", 1),
    ("    if (BUSTER_UNLIKELY(eng->stream_init.active))\n    {\n        const uint32_t r = wf_stream_init_continue_cold(eng, 0u, is_eof);\n        wf_perf_pop(eng, prev_stg);\n",
     "    if (BUSTER_UNLIKELY(eng->stream_init.active))\n    {\n        const uint32_t si_name = eng->stream_init.cur_name;\n        const uint32_t si_st = eng->stream_init.sbind == STB_LOCAL ? 1u : 0u;\n        fsk_stream_in();\n        const uint32_t r = wf_stream_init_continue_cold(eng, 0u, is_eof);\n        fsk_stream_out(si_name, si_st, r);\n        fsk_tile_leave();\n        wf_perf_pop(eng, prev_stg);\n", 1),
    ("                if (count >= 16384u)\n                {\n                    sp_pos = wf_try_begin_stream_init_cold(eng, count);\n                }\n                wf_perf_pop(eng, prev_stg);\n                result = sp_pos;\n",
     "                if (count >= 16384u)\n                {\n                    fsk_stream_in();\n                    sp_pos = wf_try_begin_stream_init_cold(eng, count);\n                    fsk_stream_out(eng->stream_init.cur_name, eng->stream_init.sbind == STB_LOCAL ? 1u : 0u, sp_pos);\n                }\n                fsk_tile_leave();\n                wf_perf_pop(eng, prev_stg);\n                result = sp_pos;\n", 1),
    ("            wf_perf_pop(eng, prev_stg);\n            result = p;\n",
     "            fsk_tile_leave();\n            wf_perf_pop(eng, prev_stg);\n            result = p;\n", 1),

    # Wrap wf_fs_phrase_run
    ("                    p = wf_fs_phrase_run(eng, p, safe_limit, count);\n",
     "                    if (fsk_item_active) { fsk_item_close(p, eng->struct_count); }\n                    const uint32_t fsk_p_before = p;\n                    fsk_pr_enter();\n                    p = wf_fs_phrase_run(eng, p, safe_limit, count);\n                    fsk_pr_leave(fsk_p_before, p);\n", 1),

    # Start per-item timer in wf_lower_tile
    ("                wf_expect(eng, p == 0u || wf_stmt_can_start(kinds, p), p);\n                const uint8_t k0 = kinds[p];\n",
     "                wf_expect(eng, p == 0u || wf_stmt_can_start(kinds, p), p);\n                fsk_item_open(p, eng->struct_count);\n                const uint8_t k0 = kinds[p];\n", 1),

    # Tag typedef struct T N fast path
    ("                    const uint32_t tid = datas[p + 2u];\n                    const uint32_t nid = datas[p + 3u];\n                    uint32_t sid = eng->tag_struct_id[tid];\n",
     "                    fsk_item_kind = FR_TD_STRUCT_FAST;\n                    const uint32_t tid = datas[p + 2u];\n                    const uint32_t nid = datas[p + 3u];\n                    uint32_t sid = eng->tag_struct_id[tid];\n", 1),

    # Tag slow decl (struct/union/enum/typedef)
    ("                    WfSlowDecl sd = { .p = p };\n",
     "                    WfSlowDecl sd = { .p = p };\n                    fsk_item_kind = fsk_classify_slow(kinds, p);\n", 1),

    # Tag lower deferred inline (try_defer_inline_lazy)
    ("                                        const uint32_t np = wf_try_defer_inline_lazy_cold(eng, name_id, base_ty, ps, plen, rp + 1u, peek, has_trailing_meta, fn_linkage_bits, c99_inline_only);\n                                        if (np != 0u)\n                                        {\n",
     "                                        const uint32_t np = wf_try_defer_inline_lazy_cold(eng, name_id, base_ty, ps, plen, rp + 1u, peek, has_trailing_meta, fn_linkage_bits, c99_inline_only);\n                                        if (np != 0u)\n                                        {\n                                            fsk_item_kind = FR_LOWER_INLINE;\n                                            fsk_item_id = name_id;\n                                            fsk_item_aux0 = eng->inl_def_count - 1u;\n", 1),

    # Tag lower deferred proto
    ("                                        if (BUSTER_LIKELY(deferred_ok))\n                                        {\n",
     "                                        if (BUSTER_LIKELY(deferred_ok))\n                                        {\n                                            fsk_item_kind = FR_LOWER_PROTO_LAZY;\n                                            fsk_item_id = name_id;\n                                            fsk_item_aux0 = eng->fn_proto_idx[name_id];\n", 1),

    # Tag lower eager proto vs fn def hdr vs deferred static inline (slow path)
    ("                        if (BUSTER_UNLIKELY(defer_inline))\n                        {\n",
     "                        fsk_item_kind = FR_FN_DEF_HDR;\n                        fsk_item_id = name_id;\n                        fsk_item_aux1 = decl_flags;\n                        if (BUSTER_UNLIKELY(defer_inline))\n                        {\n", 1),
    ("                                                                (always ? BUSTER_WF_INL_ALWAYS : 0u)))\n                            {\n                                continue;\n                            }\n",
     "                                                                (always ? BUSTER_WF_INL_ALWAYS : 0u)))\n                            {\n                                fsk_item_kind = FR_LOWER_INLINE;\n                                fsk_item_id = name_id;\n                                fsk_item_aux0 = eng->inl_def_count - 1u;\n                                continue;\n                            }\n", 1),
    ("                    else\n                    {\n#if BUSTER_WF_ENABLE_TRACE\n                        if (BUSTER_UNLIKELY(eng->census != NULL))\n                        {\n                            eng->census->fs_fn_decl += 1u;\n",
     "                    else\n                    {\n                        fsk_item_kind = FR_LOWER_PROTO_EAGER;\n                        fsk_item_id = name_id;\n#if BUSTER_WF_ENABLE_TRACE\n                        if (BUSTER_UNLIKELY(eng->census != NULL))\n                        {\n                            eng->census->fs_fn_decl += 1u;\n", 1),

    # Tag global object decl/def
    ("                if (BUSTER_UNLIKELY(base_ty != spec_ty))\n                {\n                    p = wf_lower_global_decl_slow(eng, p, count, name_id, base_ty, spec_ty, decl_flags);\n",
     "                fsk_item_kind = FR_OBJ_DECL;\n                fsk_item_id = name_id;\n                fsk_item_aux1 = decl_flags;\n                if (BUSTER_UNLIKELY(base_ty != spec_ty))\n                {\n                    p = wf_lower_global_decl_slow(eng, p, count, name_id, base_ty, spec_ty, decl_flags);\n", 1),

    # Also tag fn-ptr / parenthesized object decl inside slow_decl_cold
    ("                p = wf_lower_global_decl_slow(eng, p, count, fp_id, declared.word, pt_spec, (pt_st ? 1u : 0u) | (pt_ex ? 2u : 0u) | (pt_tls ? 16u : 0u));\n",
     "                fsk_item_kind = FR_OBJ_DECL;\n                fsk_item_id = fp_id;\n                fsk_item_aux1 = (pt_st ? 1u : 0u) | (pt_ex ? 2u : 0u);\n                p = wf_lower_global_decl_slow(eng, p, count, fp_id, declared.word, pt_spec, (pt_st ? 1u : 0u) | (pt_ex ? 2u : 0u) | (pt_tls ? 16u : 0u));\n", 1),
    ("                    p = wf_lower_global_decl_slow(eng, pitem.p, count, pitem.name_id, pitem.ty, pt_spec,\n                                                  (pt_st ? 1u : 0u) | (pt_ex ? 2u : 0u) | (pt_tls ? 16u : 0u));\n",
     "                    fsk_item_kind = FR_OBJ_DECL;\n                    fsk_item_id = pitem.name_id;\n                    fsk_item_aux1 = (pt_st ? 1u : 0u) | (pt_ex ? 2u : 0u);\n                    p = wf_lower_global_decl_slow(eng, pitem.p, count, pitem.name_id, pitem.ty, pt_spec,\n                                                  (pt_st ? 1u : 0u) | (pt_ex ? 2u : 0u) | (pt_tls ? 16u : 0u));\n", 1),

    # Close last open item at end of tile loop
    ("            wf_expect(eng, p == 0u || wf_stmt_can_start(kinds, p), p);\n            if (eng->qfn_count != 0u)\n",
     "            if (fsk_item_active) { fsk_item_close(p, eng->struct_count); }\n            wf_expect(eng, p == 0u || wf_stmt_can_start(kinds, p), p);\n            if (eng->qfn_count != 0u)\n", 1),
])

# 5. src/buster/compiler/c_wavefront_decl_phrase.c: record fast-path items & time wf_fs_listed_decl + wf_inl_store_body
rep_file(os.path.join(C, "c_wavefront_decl_phrase.c"), [
    ("        if (is_new && f->use == WF_PHRASE_OBJECT)\n        {\n            next = !made_inline && link == 0u ? wf_fs_extern_object(eng, f, id, q, count, vis) : 0u;\n        }\n",
     "        if (is_new && f->use == WF_PHRASE_OBJECT)\n        {\n            next = !made_inline && link == 0u ? wf_fs_extern_object(eng, f, id, q, count, vis) : 0u;\n            if (next != 0u) { fsk_li_kind = FR_LISTED_EXT_OBJ; fsk_li_id = id; }\n        }\n", 1),
    ("                    if (!made_inline && (link & ~(uint32_t)WF_AMEMO_NORETURN) == 0u)\n                    {\n                        wf_fs_bind_params(eng, f, id, kinds, datas, ps, np, vis, link);\n                        next = end + 1u;\n                    }\n",
     "                    if (!made_inline && (link & ~(uint32_t)WF_AMEMO_NORETURN) == 0u)\n                    {\n                        wf_fs_bind_params(eng, f, id, kinds, datas, ps, np, vis, link);\n                        fsk_li_kind = FR_LISTED_PROTO; fsk_li_id = id; fsk_li_aux0 = eng->fn_proto_idx[id];\n                        next = end + 1u;\n                    }\n", 1),
    ("                    const uint32_t tok_off = wf_inl_store_body(eng, tile, tail, body, &data_off);\n",
     "                    fsk_sub_inl_note(body);\n                    const uint32_t tok_off = wf_inl_store_body(eng, tile, tail, body, &data_off);\n", 1),
    ("                    wf_fs_bind_params(eng, f, id, kinds, datas, ps, np, 0u,\n                                      (made_inline ? BUSTER_WF_FUNC_ALWAYS_INLINE_BIT : 0u) | link);\n                    next = end + 1u;\n",
     "                    wf_fs_bind_params(eng, f, id, kinds, datas, ps, np, 0u,\n                                      (made_inline ? BUSTER_WF_FUNC_ALWAYS_INLINE_BIT : 0u) | link);\n                    fsk_li_kind = FR_LISTED_INLINE; fsk_li_id = id; fsk_li_aux0 = eng->inl_def_count - 1u;\n                    next = end + 1u;\n", 1),
    ("                        wf_fs_bind_params(eng, f, id, kinds, datas, ps, np, vis, 0u);\n                        room -= 1u;\n                        next = end + 1u;\n",
     "                        wf_fs_bind_params(eng, f, id, kinds, datas, ps, np, vis, 0u);\n                        fsk_push_ev(f->use == WF_PHRASE_TYPEDEF ? FR_PHRASE_TYPEDEF : FR_PHRASE_PROTO, id, eng->fn_proto_idx[id], tail_len != 0u ? 1u : 0u, (end + 1u) - p, 0u, 0u, 0u);\n                        room -= 1u;\n                        next = end + 1u;\n", 1),
    ("                next = wf_fs_listed_decl(eng, p, count);\n",
     "                fsk_listed_enter(p);\n                next = wf_fs_listed_decl(eng, p, count);\n                fsk_listed_leave(next);\n", 1),
])

# 6. src/buster/compiler/c_wavefront_always_inline.c: note expanded always_inline functions
rep_file(os.path.join(C, "c_wavefront_always_inline.c"), [
    ("    st->fn_names[index] = d->name_id;\n",
     "    st->fn_names[index] = d->name_id;\n    fsk_note_ai_used(d->name_id);\n", 1),
])

print("PATCH_OK:", OUT)
