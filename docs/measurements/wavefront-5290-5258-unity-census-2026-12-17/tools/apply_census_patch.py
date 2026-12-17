#!/usr/bin/env python3
import os, re, shutil, subprocess, sys

ROOT = os.path.expanduser("~/buster-fast-bench/census-5290-5258")
STOCK = os.path.join(ROOT, "stock")
DST = os.path.join(ROOT, "part_a/src_census")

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
            raise RuntimeError(f"{rel}: expected 1 match for:\n{old[:160]}\ngot {cnt}")
        text = text.replace(old, new, 1)
    with open(p, "w") as f:
        f.write(text)

# 1. c_wavefront_base.h
patch_file("src/buster/compiler/c_wavefront_base.h", [
    (
        "#include <nmmintrin.h>",
        "#include <x86intrin.h>\n#include \"probe_a_census.h\""
    ),
    (
        "    int32_t hdr_idx;\n};",
        "    int32_t hdr_idx;\n    uint16_t probe_fnode;\n};"
    ),
    (
        "    uint32_t data_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n};",
        "    uint32_t data_buf0[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD] __attribute__((aligned(64)));\n"
        "    uint16_t probe_fnode[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD];\n"
        "    uint16_t probe_defer_fnode[BUSTER_WF_TILE_MAX + BUSTER_WF_TILE_PAD];\n};"
    ),
    (
        "    uint32_t keep; // `used`, `constructor` or `destructor`: lowered where it stands in a unity unit too\n};",
        "    uint32_t keep; // `used`, `constructor` or `destructor`: lowered where it stands in a unity unit too\n"
        "    uint16_t probe_fnode;\n};"
    ),
    (
        "    uint8_t pp_dep_capture_on;",
        "    uint8_t pp_dep_capture_on;\n"
        "    uint8_t probe_mac_hook_on;\n"
        "    uint16_t probe_lower_fnode;\n"
        "    uint16_t probe_spill_fnode;\n"
        "    const char* probe_cur_req_name;\n"
        "    uint32_t probe_cur_fill;\n"
        "    uint16_t probe_lazy_struct_fnode[32768];\n"
        "    uint16_t probe_lazy_proto_fnode[32768];"
    ),
    (
        "    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n};",
        "    uint8_t pack; // `#pragma pack` at the definition: the body's own records are laid out under it\n"
        "    uint16_t probe_fnode;\n};"
    ),
    (
        "    eng->tag_struct_id[tid] = val;\n}",
        "    eng->tag_struct_id[tid] = val;\n"
        "    if (eng->undo_count == 0u) { wf_pc_on_set_tag(eng, tid, val, eng->probe_lower_fnode); }\n}"
    ),
    (
        "    eng->binds[id] = val;\n}\n\nstatic inline __attribute__((always_inline)) void wf_set_bind_inline",
        "    eng->binds[id] = val;\n"
        "    if (eng->undo_count == 0u) { wf_pc_on_set_bind(eng, id, val, eng->probe_lower_fnode); }\n"
        "}\n\nstatic inline __attribute__((always_inline)) void wf_set_bind_inline"
    ),
    (
        "    eng->binds[id] = val;\n}\n\nBUSTER_WF_WARM_OZ\nstatic inline void wf_set_ty_extra",
        "    eng->binds[id] = val;\n"
        "    if (eng->undo_count == 0u) { wf_pc_on_set_bind(eng, id, val, eng->probe_lower_fnode); }\n"
        "}\n\n"
        "static inline WfBind wf_probe_read_bind(const WfEngine* eng, uint32_t id)\n"
        "{\n"
        "    const WfBind bv = eng->binds[id];\n"
        "    if (bv != 0u) { wf_pc_on_bind_read(eng, id, bv, eng->probe_lower_fnode); }\n"
        "    return bv;\n"
        "}\n"
        "static inline uint32_t wf_probe_read_tag(const WfEngine* eng, uint32_t tid)\n"
        "{\n"
        "    const uint32_t v = eng->tag_struct_id[tid];\n"
        "    if (v != 0u) { wf_pc_on_tag_read(eng, tid, v, eng->probe_lower_fnode); }\n"
        "    return v;\n"
        "}\n\n"
        "BUSTER_WF_WARM_OZ\nstatic inline void wf_set_ty_extra"
    ),
])

# 2. c_wavefront_intern.c (macro define/undef/ifdef/int hooks)
patch_file("src/buster/compiler/c_wavefront_intern.c", [
    (
        "    return res;\n}\n\nBUSTER_WF_WARM_FE\nstatic bool wf_is_macro_defined(",
        "    if (eng->probe_mac_hook_on) { wf_pc_on_mac_test_name(eng, name, name_len, wf_pc_active_fnode(eng, true), WF_PC_MUSE_IFDEF); }\n"
        "    return res;\n}\n\nBUSTER_WF_WARM_FE\nstatic bool wf_is_macro_defined("
    ),
    (
        "    return res;\n}\n\nBUSTER_WF_WARM_FE\nstatic bool wf_try_get_macro_int_exact(",
        "    if (eng->probe_mac_hook_on) { wf_pc_on_mac_test_name(eng, name, name_len, wf_pc_active_fnode(eng, true), WF_PC_MUSE_IFDEF); }\n"
        "    return res;\n}\n\nBUSTER_WF_WARM_FE\nstatic bool wf_try_get_macro_int_exact("
    ),
    (
        "    return result;\n}\n\nBUSTER_WF_WARM_FE\nstatic void wf_register_define(",
        "    if (eng->probe_mac_hook_on) { wf_pc_on_mac_test_name(eng, name, name_len, wf_pc_active_fnode(eng, true), WF_PC_MUSE_IF_EVAL); }\n"
        "    return result;\n}\n\nBUSTER_WF_WARM_FE\nstatic void wf_register_define("
    ),
    (
        "            wf_pp_bump_macro_ver(eng, id);\n            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->is_defined_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->defined_bloom[wf_bloom_word(hash)] |= wf_bloom_mask(hash);\n            eng->has_macros = true;\n            eng->has_defines = true;\n            const bool dyn = (eng->line_ident_id != 0u && id == eng->line_ident_id);\n            if (!eng->batch_ident_persist)\n            {\n                if (__builtin_expect(name_len <= 8u, 1))\n                {\n                    wf_t1s_update_kind(eng, k8, hash, name_len, id, WF_TOK_MACRO_IDENT, dyn);\n                }\n                else if (__builtin_expect(t1e != NULL, 1))\n                {\n                    t1e->kind = WF_TOK_MACRO_IDENT;\n                    t1e->gen = (uint16_t)(eng->t1_gen | (dyn ? 0x8000u : 0u));\n                }\n                else if (name_len > 24u && name_len <= 56u)\n                {\n                    const __m512i vkl = _mm512_maskz_loadu_epi8((__mmask64)((UINT64_C(1) << name_len) - 1u), name);\n                    wf_t1l_install_zmm(eng, hash, vkl, id, WF_TOK_MACRO_IDENT);\n                }\n            }\n        }\n    }\n}\n\nBUSTER_WF_WARM_FE\nstatic void wf_register_define_empty(",
        "            if (eng->probe_mac_hook_on) { wf_pc_on_define(eng, id, wf_pc_active_fnode(eng, true)); }\n"
        "            wf_pp_bump_macro_ver(eng, id);\n            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->is_defined_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->defined_bloom[wf_bloom_word(hash)] |= wf_bloom_mask(hash);\n            eng->has_macros = true;\n            eng->has_defines = true;\n            const bool dyn = (eng->line_ident_id != 0u && id == eng->line_ident_id);\n            if (!eng->batch_ident_persist)\n            {\n                if (__builtin_expect(name_len <= 8u, 1))\n                {\n                    wf_t1s_update_kind(eng, k8, hash, name_len, id, WF_TOK_MACRO_IDENT, dyn);\n                }\n                else if (__builtin_expect(t1e != NULL, 1))\n                {\n                    t1e->kind = WF_TOK_MACRO_IDENT;\n                    t1e->gen = (uint16_t)(eng->t1_gen | (dyn ? 0x8000u : 0u));\n                }\n                else if (name_len > 24u && name_len <= 56u)\n                {\n                    const __m512i vkl = _mm512_maskz_loadu_epi8((__mmask64)((UINT64_C(1) << name_len) - 1u), name);\n                    wf_t1l_install_zmm(eng, hash, vkl, id, WF_TOK_MACRO_IDENT);\n                }\n            }\n        }\n    }\n}\n\nBUSTER_WF_WARM_FE\nstatic void wf_register_define_empty("
    ),
    (
        "            wf_pp_bump_macro_ver(eng, id);\n            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->is_defined_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->defined_bloom[wf_bloom_word(hash)] |= wf_bloom_mask(hash);\n            eng->has_macros = true;\n            eng->has_defines = true;\n            const bool dyn = (eng->line_ident_id != 0u && id == eng->line_ident_id);\n            if (!eng->batch_ident_persist)\n            {\n                if (__builtin_expect(name_len <= 8u, 1))\n                {\n                    wf_t1s_update_kind(eng, k8, hash, name_len, id, WF_TOK_MACRO_IDENT, dyn);\n                }\n                else if (__builtin_expect(t1e != NULL, 1))\n                {\n                    t1e->kind = WF_TOK_MACRO_IDENT;\n                    t1e->gen = (uint16_t)(eng->t1_gen | (dyn ? 0x8000u : 0u));\n                }\n                else if (name_len > 24u && name_len <= 56u)\n                {\n                    const __m512i vkl = _mm512_maskz_loadu_epi8((__mmask64)((UINT64_C(1) << name_len) - 1u), name);\n                    wf_t1l_install_zmm(eng, hash, vkl, id, WF_TOK_MACRO_IDENT);\n                }\n            }\n        }\n    }\n}\n\nBUSTER_WF_WARM_FE\nstatic void wf_unregister_define(",
        "            if (eng->probe_mac_hook_on) { wf_pc_on_define(eng, id, wf_pc_active_fnode(eng, true)); }\n"
        "            wf_pp_bump_macro_ver(eng, id);\n            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->is_defined_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->defined_bloom[wf_bloom_word(hash)] |= wf_bloom_mask(hash);\n            eng->has_macros = true;\n            eng->has_defines = true;\n            const bool dyn = (eng->line_ident_id != 0u && id == eng->line_ident_id);\n            if (!eng->batch_ident_persist)\n            {\n                if (__builtin_expect(name_len <= 8u, 1))\n                {\n                    wf_t1s_update_kind(eng, k8, hash, name_len, id, WF_TOK_MACRO_IDENT, dyn);\n                }\n                else if (__builtin_expect(t1e != NULL, 1))\n                {\n                    t1e->kind = WF_TOK_MACRO_IDENT;\n                    t1e->gen = (uint16_t)(eng->t1_gen | (dyn ? 0x8000u : 0u));\n                }\n                else if (name_len > 24u && name_len <= 56u)\n                {\n                    const __m512i vkl = _mm512_maskz_loadu_epi8((__mmask64)((UINT64_C(1) << name_len) - 1u), name);\n                    wf_t1l_install_zmm(eng, hash, vkl, id, WF_TOK_MACRO_IDENT);\n                }\n            }\n        }\n    }\n}\n\nBUSTER_WF_WARM_FE\nstatic void wf_unregister_define("
    ),
    (
        "            if (id >= 1u && id < BUSTER_WF_MAX_IDENTS)\n            {\n                wf_note_snap_id(eng, id);",
        "            if (id >= 1u && id < BUSTER_WF_MAX_IDENTS)\n            {\n                if (eng->probe_mac_hook_on) { wf_pc_on_undef(eng, id, wf_pc_active_fnode(eng, true)); }\n                wf_note_snap_id(eng, id);"
    ),
])

# 3. c_wavefront_pp.c
patch_file("src/buster/compiler/c_wavefront_pp.c", [
    (
        "            wf_pp_bump_macro_ver(eng, id);\n            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->is_defined_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->defined_bloom[wf_bloom_word(hash)] |= wf_bloom_mask(hash);\n            eng->has_macros = true;\n            eng->has_defines = true;\n            const bool has_line =",
        "            if (eng->probe_mac_hook_on) { wf_pc_on_define(eng, id, wf_pc_active_fnode(eng, true)); }\n"
        "            wf_pp_bump_macro_ver(eng, id);\n            eng->is_macro_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->is_defined_bits[id >> 6] |= UINT64_C(1) << (id & 63u);\n            eng->defined_bloom[wf_bloom_word(hash)] |= wf_bloom_mask(hash);\n            eng->has_macros = true;\n            eng->has_defines = true;\n            const bool has_line ="
    ),
    (
        "        wf_note_snap_id(eng, id);\n        eng->is_defined_bits[id >> 6] &= ~(UINT64_C(1) << (id & 63u));",
        "        if (eng->probe_mac_hook_on) { wf_pc_on_undef(eng, id, wf_pc_active_fnode(eng, true)); }\n"
        "        wf_note_snap_id(eng, id);\n        eng->is_defined_bits[id >> 6] &= ~(UINT64_C(1) << (id & 63u));"
    ),
    (
        "static void wf_pp_get_macro_slow_cold(WfEngine* eng, uint32_t mid)\n{\n    bool done = false;",
        "static void wf_pp_get_macro_slow_cold(WfEngine* eng, uint32_t mid)\n{\n    bool done = false;\n"
        "    if (eng->probe_mac_hook_on && mid != 0u && mid < BUSTER_WF_MAX_MACROS) { wf_pc_on_mac_use(eng, eng->macros[mid].ident_id, wf_pc_active_fnode(eng, true), WF_PC_MUSE_EXPAND); }"
    ),
    (
        "    if (__builtin_expect((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on, 0))\n    {\n        wf_pp_get_macro_slow_cold(eng, mid);\n    }",
        "    if (__builtin_expect((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on | eng->probe_mac_hook_on, 0))\n    {\n        wf_pp_get_macro_slow_cold(eng, mid);\n    }"
    ),
    (
        "        if (__builtin_expect(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on) != 0u, 0))\n        {\n            out_n = wf_pp_expand_raw_rec_cold(eng, src_k, src_d, src_end, out_k, out_d, out_n);\n            finished = true;\n        }",
        "        if (eng->probe_mac_hook_on) { wf_pc_check_undef_ident_tile(eng, src_k, src_d, 0u, src_end, wf_pc_active_fnode(eng, true)); }\n"
        "        if (__builtin_expect(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on | eng->probe_mac_hook_on) != 0u, 0))\n        {\n            out_n = wf_pp_expand_raw_rec_cold(eng, src_k, src_d, src_end, out_k, out_d, out_n);\n            finished = true;\n        }"
    ),
    (
        "        if (__builtin_expect(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on) != 0u, 0))\n        {\n            for (uint32_t i = start_count; i < count; i += 64u)",
        "        if (eng->probe_mac_hook_on) { wf_pc_check_undef_ident_tile(eng, tile->kind, tile->data, start_count, count, wf_pc_active_fnode(eng, true)); }\n"
        "        if (__builtin_expect(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on | eng->probe_mac_hook_on) != 0u, 0))\n        {\n            for (uint32_t i = start_count; i < count; i += 64u)"
    ),
    # Also note macro ids inside wf_pp_eval_if_cold (both defined() and macro/ident eval)
    (
        "    if (__builtin_expect(eng->hdr_rec_active, 0))\n    {\n        for (uint32_t i = 0u; i < np; i += 1u)",
        "    if (eng->probe_mac_hook_on)\n    {\n"
        "        const uint16_t pf = wf_pc_active_fnode(eng, true);\n"
        "        for (uint32_t i = 0u; i < nr; i += 1u)\n"
        "        {\n"
        "            if (raw[i].kind == WF_TOK_IDENT || raw[i].kind == WF_TOK_MACRO_IDENT)\n"
        "            {\n"
        "                wf_pc_on_mac_use(eng, raw[i].data, pf, WF_PC_MUSE_IF_EVAL);\n"
        "            }\n"
        "        }\n"
        "    }\n"
        "    if (__builtin_expect(eng->hdr_rec_active, 0))\n    {\n        for (uint32_t i = 0u; i < np; i += 1u)"
    ),
    # Track brace depth helper & include hooks
    (
        "static uint64_t wf_pp_push_cached_hdr_cold(WfEngine* eng, int32_t hit, uint32_t dir_idx, uint64_t resume_pos, bool allow_replay)\n{",
        "static uint32_t wf_probe_calc_brace_depth(const WfEngine* eng)\n"
        "{\n"
        "    int32_t d = eng->stream_init.active ? 1 : 0;\n"
        "    const uint8_t* k = eng->tile->kind_buf0;\n"
        "    const uint32_t n = eng->probe_cur_fill;\n"
        "    for (uint32_t i = 0u; i < n; i += 1u) { if (k[i] == WF_TOK_LBRACE) d += 1; else if (k[i] == WF_TOK_RBRACE && d > 0) d -= 1; }\n"
        "    return (uint32_t)(d > 0 ? d : 0);\n"
        "}\n\n"
        "static uint64_t wf_pp_push_cached_hdr_cold(WfEngine* eng, int32_t hit, uint32_t dir_idx, uint64_t resume_pos, bool allow_replay)\n{"
    ),
    (
        "    if (ce->pragma_once)\n    {\n        if (__builtin_expect(eng->hdr_rec_active, 0))\n        {\n            wf_hdr_rec_abort_cold(eng);\n        }\n        result = resume_pos;\n    }",
        "    if (ce->pragma_once)\n    {\n        if (__builtin_expect(eng->hdr_rec_active, 0))\n        {\n            wf_hdr_rec_abort_cold(eng);\n        }\n"
        "        wf_pc_on_include_skip(eng->inc_stack[eng->inc_depth].probe_fnode, eng->inc_depth + 1u, WF_PC_INC_SKIP_ONCE,\n"
        "            eng->probe_cur_req_name, (const char*)(eng->src_arena + ce->path_off), ce->src_end - ce->src_start, dir_idx, wf_probe_calc_brace_depth(eng));\n"
        "        result = resume_pos;\n    }"
    ),
    (
        "            if (wf_pp_id_is_defined(eng, ce->guard_id))\n            {\n                if (__builtin_expect(eng->hdr_rec_active, 0))\n                {\n                    wf_hdr_rec_dep_id_cold(eng, ce->guard_id, 2u, 0u);\n                }\n                result = resume_pos;\n                done = true;\n            }",
        "            if (wf_pp_id_is_defined(eng, ce->guard_id))\n            {\n                if (__builtin_expect(eng->hdr_rec_active, 0))\n                {\n                    wf_hdr_rec_dep_id_cold(eng, ce->guard_id, 2u, 0u);\n                }\n"
        "                if (eng->probe_mac_hook_on) { wf_pc_on_mac_use(eng, ce->guard_id, wf_pc_active_fnode(eng, true), WF_PC_MUSE_IFDEF); }\n"
        "                wf_pc_on_include_skip(eng->inc_stack[eng->inc_depth].probe_fnode, eng->inc_depth + 1u, WF_PC_INC_SKIP_GUARD,\n"
        "                    eng->probe_cur_req_name, (const char*)(eng->src_arena + ce->path_off), ce->src_end - ce->src_start, dir_idx, wf_probe_calc_brace_depth(eng));\n"
        "                result = resume_pos;\n                done = true;\n            }"
    ),
    (
        "                nf->if_depth_base = eng->pp_if_depth;\n                nf->hdr_idx = hit;\n                eng->cur_src_start = ce->src_start;",
        "                nf->if_depth_base = eng->pp_if_depth;\n                nf->hdr_idx = hit;\n"
        "                nf->probe_fnode = wf_pc_on_include_enter(eng->inc_stack[eng->inc_depth - 1u].probe_fnode, eng->inc_depth, WF_PC_INC_REINC,\n"
        "                    eng->probe_cur_req_name, (const char*)(eng->src_arena + ce->path_off), ce->src_end - ce->src_start, false, dir_idx, wf_probe_calc_brace_depth(eng));\n"
        "                eng->cur_src_start = ce->src_start;"
    ),
    # Track mapped_inc flag inside wf_pp_push_fd_cold
    (
        "                    bool reused_vfs = false;",
        "                    bool reused_vfs = false;\n                    bool probe_mapped = false;"
    ),
    (
        "                                    mapped_inc = true;\n                                    wf_hdr_fd_done(eng, fd);",
        "                                    mapped_inc = true;\n                                    probe_mapped = true;\n                                    wf_hdr_fd_done(eng, fd);"
    ),
    (
        "                        nf->if_depth_base = eng->pp_if_depth;\n                        nf->hdr_idx = cidx;\n                        eng->cur_src_start = start;",
        "                        nf->if_depth_base = eng->pp_if_depth;\n                        nf->hdr_idx = cidx;\n"
        "                        nf->probe_fnode = wf_pc_on_include_enter(eng->inc_stack[eng->inc_depth - 1u].probe_fnode, eng->inc_depth, WF_PC_INC_ENTERED,\n"
        "                            eng->probe_cur_req_name, full_path, got, probe_mapped, dir_idx, wf_probe_calc_brace_depth(eng));\n"
        "                        eng->cur_src_start = start;"
    ),
    (
        "                const uint32_t nlen = (uint32_t)strlen(name);\n                const uint32_t nhash = !is_next ? wf_pp_hash_name(name, nlen) : 0u;",
        "                eng->probe_cur_req_name = name;\n"
        "                const uint32_t nlen = (uint32_t)strlen(name);\n                const uint32_t nhash = !is_next ? wf_pp_hash_name(name, nlen) : 0u;"
    ),
])

# 4. c_wavefront_encode.c (hook wf_add_sym_id for global var defs)
patch_file("src/buster/compiler/c_wavefront_encode.c", [
    (
        "        eng->local_sym_count += (bind == STB_LOCAL) ? 1u : 0u;\n    }",
        "        eng->local_sym_count += (bind == STB_LOCAL) ? 1u : 0u;\n"
        "        if (shndx != SHN_UNDEF && eng->undo_count == 0u && (type == STT_OBJECT || type == STT_TLS))\n"
        "        {\n"
        "            wf_pc_on_var_def(eng, ident_id, bind == STB_LOCAL, eng->probe_lower_fnode);\n"
        "        }\n"
        "    }"
    ),
])

# 5. c_wavefront_c17_cold.c (4 bind read sites)
patch_file("src/buster/compiler/c_wavefront_c17_cold.c", [
    ("const WfBind b = eng->binds[id];", "const WfBind b = wf_probe_read_bind(eng, id);"),
    ("WfBind fb = !is_indirect ? eng->binds[fn_id] : 0u;", "WfBind fb = !is_indirect ? wf_probe_read_bind(eng, fn_id) : 0u;"),
    ("fb = eng->binds[fn_id];", "fb = wf_probe_read_bind(eng, fn_id);"),
    ("const WfVal lv = binds[datas[as]];", "const WfVal lv = wf_probe_read_bind(eng, datas[as]);"),
])

# 6. c_wavefront_lower.c
# First do exact surgical replacements for struct/fn/var/lazy/fnode hooks
patch_file("src/buster/compiler/c_wavefront_lower.c", [
    # wf_ensure_struct_parsed -> struct body use
    (
        "static inline __attribute__((always_inline)) void wf_ensure_struct_parsed(WfEngine* eng, uint32_t sid)\n{",
        "static inline __attribute__((always_inline)) void wf_ensure_struct_parsed(WfEngine* eng, uint32_t sid)\n{\n    if (sid != 0u) { wf_pc_on_struct_use(eng, sid, eng->probe_lower_fnode); }"
    ),
    # wf_member_lookup / fi -> struct body use even on L1 cache hit!
    (
        "static inline __attribute__((always_inline)) WfVal wf_member_lookup(WfEngine* eng, uint32_t struct_id, uint32_t field_id)\n{",
        "static inline __attribute__((always_inline)) WfVal wf_member_lookup(WfEngine* eng, uint32_t struct_id, uint32_t field_id)\n{\n    if (struct_id != 0u) { wf_pc_on_struct_use(eng, struct_id, eng->probe_lower_fnode); }"
    ),
    (
        "static inline __attribute__((always_inline)) WfVal wf_member_lookup_fi(\n    WfEngine* eng, uint32_t struct_id, uint32_t field_id, uint32_t* out_fi)\n{",
        "static inline __attribute__((always_inline)) WfVal wf_member_lookup_fi(\n    WfEngine* eng, uint32_t struct_id, uint32_t field_id, uint32_t* out_fi)\n{\n    if (struct_id != 0u) { wf_pc_on_struct_use(eng, struct_id, eng->probe_lower_fnode); }"
    ),
    # Lazy struct capture & materialization save/restore probe_lower_fnode
    (
        "                            eng->structs[sid].has_lazy = true;\n                            *pos_io = q;",
        "                            eng->structs[sid].has_lazy = true;\n"
        "                            if (sid < 32768u) { eng->probe_lazy_struct_fnode[sid] = eng->probe_lower_fnode; }\n"
        "                            if (eng->undo_count == 0u) { wf_pc_on_struct_def(eng, sid, 0u, eng->probe_lower_fnode); }\n"
        "                            *pos_io = q;"
    ),
    (
        "        if (!done)\n        {\n            p += 1u;\n            wf_parse_struct_body_cold(eng, sid, &p, limit, top_is_union, top_packed, attr_align, 0u);",
        "        if (!done)\n        {\n            if (eng->undo_count == 0u) { wf_pc_on_struct_def(eng, sid, 0u, eng->probe_lower_fnode); }\n"
        "            p += 1u;\n            wf_parse_struct_body_cold(eng, sid, &p, limit, top_is_union, top_packed, attr_align, 0u);"
    ),
    (
        "        WfTile* const prev_tile = eng->tile;\n        const uint8_t prev_pack = eng->pragma_pack;",
        "        const uint16_t prev_pf = eng->probe_lower_fnode;\n"
        "        if (sid < 32768u) { eng->probe_lower_fnode = eng->probe_lazy_struct_fnode[sid]; }\n"
        "        WfTile* const prev_tile = eng->tile;\n        const uint8_t prev_pack = eng->pragma_pack;"
    ),
    (
        "        eng->tile = prev_tile;\n        eng->lazy_tile_used = prev_lused;\n\n        if (__builtin_expect(saved_undo > 0u, 0))\n        {\n            for (uint32_t u = 0u; u < saved_undo; u += 1u)\n            {\n                eng->binds[eng->undo[u].ident_id] = saved_locals[u];\n            }\n            eng->undo_count = saved_undo;\n        }\n    }\n}\n\n// Iterative nested",
        "        eng->tile = prev_tile;\n        eng->lazy_tile_used = prev_lused;\n        eng->probe_lower_fnode = prev_pf;\n\n        if (__builtin_expect(saved_undo > 0u, 0))\n        {\n            for (uint32_t u = 0u; u < saved_undo; u += 1u)\n            {\n                eng->binds[eng->undo[u].ident_id] = saved_locals[u];\n            }\n            eng->undo_count = saved_undo;\n        }\n    }\n}\n\n// Iterative nested"
    ),
    # Lazy proto capture & materialization
    (
        "    if (pidx != 0u)\n    {\n        eng->fn_proto_idx[name_id] = 0u;\n        const WfLazyProto lp = eng->lazy_protos[pidx];",
        "    if (pidx != 0u)\n    {\n        const uint16_t prev_pf = eng->probe_lower_fnode;\n"
        "        if (pidx < 32768u) { eng->probe_lower_fnode = eng->probe_lazy_proto_fnode[pidx]; }\n"
        "        eng->fn_proto_idx[name_id] = 0u;\n        const WfLazyProto lp = eng->lazy_protos[pidx];"
    ),
    (
        "        else\n        {\n            wf_set_bind(eng, name_id, wf_bind_func(lp.ret_type, 0u, false, pr.p64_mask));\n        }\n    }\n}",
        "        else\n        {\n            wf_set_bind(eng, name_id, wf_bind_func(lp.ret_type, 0u, false, pr.p64_mask));\n        }\n        eng->probe_lower_fnode = prev_pf;\n    }\n}"
    ),
    # Global var definition updates of existing SHN_UNDEF sym
    (
        "                eng->syms[sym_idx].shndx = (uint16_t)sym_sh;",
        "                eng->syms[sym_idx].shndx = (uint16_t)sym_sh;\n                if (eng->undo_count == 0u) { wf_pc_on_var_def(eng, cur_name, sbind == STB_LOCAL, eng->probe_lower_fnode); }"
    ),
    (
        "                    eng->syms[sym_idx].shndx = bsh;",
        "                    eng->syms[sym_idx].shndx = bsh;\n                    if (eng->undo_count == 0u) { wf_pc_on_var_def(eng, cur_name, sbind == STB_LOCAL, eng->probe_lower_fnode); }"
    ),
    (
        "            eng->syms[sym_idx].shndx = BUSTER_WF_SH_DATA;",
        "            eng->syms[sym_idx].shndx = BUSTER_WF_SH_DATA;\n            if (eng->undo_count == 0u) { wf_pc_on_var_def(eng, si->cur_name, si->sbind == STB_LOCAL, eng->probe_lower_fnode); }"
    ),
    # Function def hooks (immediate + deferred)
    (
        "    const bool is_static = (flags_nparams & 1u) != 0u;",
        "    const bool is_static = (flags_nparams & 1u) != 0u;\n"
        "    if (!eng->emitting_deferred) { wf_pc_on_fn_def(eng, fn_id, is_static, eng->probe_lower_fnode); }"
    ),
    (
        "    bool result;\n    bool done = false;\n    // In a unity unit wf_flush_queued_fns",
        "    const uint16_t def_fnode = eng->probe_lower_fnode;\n    bool result;\n    bool done = false;\n    // In a unity unit wf_flush_queued_fns"
    ),
    (
        "                    .pack = eng->pragma_pack,\n                };",
        "                    .pack = eng->pragma_pack,\n                    .probe_fnode = def_fnode,\n                };\n"
        "                wf_pc_on_fn_def(eng, name_id, (fn_flags & 1u) != 0u, def_fnode);"
    ),
    # Queue fn job fnode + save/restore probe_lower_fnode around wf_flush_queued_fns
    (
        "        const uint8_t saved_extra = eng->last_ty_extra;",
        "        const uint8_t saved_extra = eng->last_ty_extra;\n        const uint16_t saved_pf = eng->probe_lower_fnode;"
    ),
    (
        "            const WfFnJob job = qfn[i];\n            if (__builtin_expect(lazy, 0))",
        "            const WfFnJob job = qfn[i];\n            eng->probe_lower_fnode = job.probe_fnode;\n            if (__builtin_expect(lazy, 0))"
    ),
    (
        "        eng->last_ty_extra = saved_extra;",
        "        eng->last_ty_extra = saved_extra;\n        eng->probe_lower_fnode = saved_pf;"
    ),
    # Second WfDeferredInline creation site (wf_try_defer_inline_lazy_cold, line 18307)
    (
        "                        .params_lazy = true,\n                        .pack = eng->pragma_pack,\n                    };",
        "                        .params_lazy = true,\n                        .pack = eng->pragma_pack,\n                        .probe_fnode = eng->probe_lower_fnode,\n                    };\n"
        "                    wf_pc_on_fn_def(eng, name_id, true, eng->probe_lower_fnode);"
    ),
    # Restore fnode in wf_emit_referenced_inlines_cold
    (
        "                d->emitted = true;\n                progress = true;",
        "                d->emitted = true;\n                progress = true;\n                eng->probe_lower_fnode = d->probe_fnode;"
    ),
    # Set probe_lower_fnode at start of each file-scope item in wf_lower_tile
    (
        "            while (p < safe_limit)\n            {\n                const uint8_t k0 = kinds[p];",
        "            while (p < safe_limit)\n            {\n                eng->probe_lower_fnode = tile->probe_fnode[p];\n                const uint8_t k0 = kinds[p];"
    ),
    # Record probe_fnode when capturing lazy proto (search for lazy_protos[)
])

# Patch all qfn[...] = (WfFnJob){ and lazy_protos[...] = (WfLazyProto){ and tag_struct_id reads + bind reads in c_wavefront_lower.c
lp = os.path.join(DST, "src/buster/compiler/c_wavefront_lower.c")
with open(lp, "r") as f:
    ltxt = f.read()

# Record probe_fnode on every WfFnJob creation
qfn_cnt = ltxt.count("= (WfFnJob){")
assert qfn_cnt >= 1, "No WfFnJob literal found"
ltxt = ltxt.replace("= (WfFnJob){", "= (WfFnJob){ .probe_fnode = eng->probe_lower_fnode,")

# Record probe_lazy_proto_fnode whenever lazy_protos[...]=
lp_matches = re.findall(r"eng->lazy_protos\[([a-zA-Z0-9_]+)\]\s*=", ltxt)
assert len(lp_matches) >= 1, "No lazy_protos write found"
for var in set(lp_matches):
    ltxt = ltxt.replace(
        f"eng->lazy_protos[{var}] = (WfLazyProto){{",
        f"if ({var} < 32768u) {{ eng->probe_lazy_proto_fnode[{var}] = eng->probe_lower_fnode; }} eng->lazy_protos[{var}] = (WfLazyProto){{"
    )

# Replace tag_struct_id reads (only 6 exact read sites!)
tag_reads = [
    ("bool is_unsigned = (tag_id != 0u && (eng->tag_struct_id[tag_id] & UINT32_C(0x80000000)) != 0u);",
     "bool is_unsigned = (tag_id != 0u && (wf_probe_read_tag(eng, tag_id) & UINT32_C(0x80000000)) != 0u);"),
    ("nsid = eng->tag_struct_id[tag_tok];",
     "nsid = wf_probe_read_tag(eng, tag_tok);"),
    ("sid = eng->tag_struct_id[tid];",
     "sid = wf_probe_read_tag(eng, tid);"),
    ("const uint32_t sid = eng->tag_struct_id[datas[q + 1u]];",
     "const uint32_t sid = wf_probe_read_tag(eng, datas[q + 1u]);"),
]
for old, new in tag_reads:
    assert old in ltxt, f"Missing tag read: {old}"
    ltxt = ltxt.replace(old, new)

# Replace semantic bind reads in c_wavefront_lower.c (skipping undo/write/prev-decl checks!)
bind_reads = [
    ("wf_bind_sym_kind(eng->binds[data]) == WF_SYM_TYPEDEF", "wf_bind_sym_kind(wf_probe_read_bind(eng, data)) == WF_SYM_TYPEDEF"),
    ("const WfBind b = eng->binds[datas[p++]];", "const WfBind b = wf_probe_read_bind(eng, datas[p++]);"),
    ("const WfBind b = eng->binds[datas[p]];", "const WfBind b = wf_probe_read_bind(eng, datas[p]);"),
    ("const WfBind b = eng->binds[datas[p + 1u]];", "const WfBind b = wf_probe_read_bind(eng, datas[p + 1u]);"),
    ("const WfBind tb = eng->binds[tid];", "const WfBind tb = wf_probe_read_bind(eng, tid);"),
    ("const WfBind b = eng->binds[d];", "const WfBind b = wf_probe_read_bind(eng, d);"),
    ("lv = binds[datas[q]];", "lv = wf_probe_read_bind(eng, datas[q]);"),
    ("const WfVal lv = binds[datas[q]];", "const WfVal lv = wf_probe_read_bind(eng, datas[q]);"),
    ("const WfBind pb = eng->binds[datas[p]];", "const WfBind pb = wf_probe_read_bind(eng, datas[p]);"),
    ("WfBind bv = binds[id];", "WfBind bv = wf_probe_read_bind(eng, id);"),
    ("bv = binds[id];", "bv = wf_probe_read_bind(eng, id);"),
    ("lv = binds[datas[p]];", "lv = wf_probe_read_bind(eng, datas[p]);"),
    ("const WfBind bv = eng->binds[datas[p + 2u]];", "const WfBind bv = wf_probe_read_bind(eng, datas[p + 2u]);"),
    ("const WfBind bv = eng->binds[id];", "const WfBind bv = wf_probe_read_bind(eng, id);"),
    ("const WfBind ib = eng->binds[datas[p + 1u]];", "const WfBind ib = wf_probe_read_bind(eng, datas[p + 1u]);"),
    ("wf_bind_sym_kind(eng->binds[eng->tok_data[p + 1u]]) == WF_SYM_TYPEDEF", "wf_bind_sym_kind(wf_probe_read_bind(eng, eng->tok_data[p + 1u])) == WF_SYM_TYPEDEF"),
    ("const WfBind b = eng->binds[datas[fs]];", "const WfBind b = wf_probe_read_bind(eng, datas[fs]);"),
    ("const WfBind b = eng->binds[datas[is]];", "const WfBind b = wf_probe_read_bind(eng, datas[is]);"),
    ("const uint32_t bty = wf_val_type(eng->binds[datas[fs]]);", "const uint32_t bty = wf_val_type(wf_probe_read_bind(eng, datas[fs]));"),
    ("const WfBind b = eng->binds[datas[cur_s]];", "const WfBind b = wf_probe_read_bind(eng, datas[cur_s]);"),
    ("const WfBind b = eng->binds[id];", "const WfBind b = wf_probe_read_bind(eng, id);"),
    ("const WfBind b0 = binds[(km_id & 0x01u) ? dp[0] : 0u];", "const WfBind b0 = wf_probe_read_bind(eng, (km_id & 0x01u) ? dp[0] : 0u);"),
    ("const WfBind b1 = binds[(km_id & 0x02u) ? dp[2] : 0u];", "const WfBind b1 = wf_probe_read_bind(eng, (km_id & 0x02u) ? dp[2] : 0u);"),
    ("const WfBind b2 = binds[(km_id & 0x04u) ? dp[4] : 0u];", "const WfBind b2 = wf_probe_read_bind(eng, (km_id & 0x04u) ? dp[4] : 0u);"),
    ("const WfBind b3 = binds[(km_id & 0x08u) ? dp[6] : 0u];", "const WfBind b3 = wf_probe_read_bind(eng, (km_id & 0x08u) ? dp[6] : 0u);"),
    ("const WfBind b4 = binds[(km_id & 0x10u) ? dp[8] : 0u];", "const WfBind b4 = wf_probe_read_bind(eng, (km_id & 0x10u) ? dp[8] : 0u);"),
    ("const WfBind b5 = binds[(km_id & 0x20u) ? dp[10] : 0u];", "const WfBind b5 = wf_probe_read_bind(eng, (km_id & 0x20u) ? dp[10] : 0u);"),
    ("const WfBind b6 = binds[(km_id & 0x40u) ? dp[12] : 0u];", "const WfBind b6 = wf_probe_read_bind(eng, (km_id & 0x40u) ? dp[12] : 0u);"),
    ("const WfBind b7 = binds[(km_id & 0x80u) ? dp[14] : 0u];", "const WfBind b7 = wf_probe_read_bind(eng, (km_id & 0x80u) ? dp[14] : 0u);"),
    ("const WfBind eb = binds[datas[q]];", "const WfBind eb = wf_probe_read_bind(eng, datas[q]);"),
    ("const WfBind eb = eng->binds[datas[p]];", "const WfBind eb = wf_probe_read_bind(eng, datas[p]);"),
    ("const WfBind eb = eng->binds[datas[q + 1u]];", "const WfBind eb = wf_probe_read_bind(eng, datas[q + 1u]);"),
    ("const WfBind sb = eng->binds[datas[ss]];", "const WfBind sb = wf_probe_read_bind(eng, datas[ss]);"),
    ("const WfBind cb = eng->binds[datas[np]];", "const WfBind cb = wf_probe_read_bind(eng, datas[np]);"),
    ("iv = eng->binds[datas[q++]];", "iv = wf_probe_read_bind(eng, datas[q++]);"),
    ("const WfBind lb = eng->binds[datas[p]];", "const WfBind lb = wf_probe_read_bind(eng, datas[p]);"),
    (": eng->binds[datas[p + 2u]];", ": wf_probe_read_bind(eng, datas[p + 2u]);"),
    ("rv = eng->binds[datas[p++]];", "rv = wf_probe_read_bind(eng, datas[p++]);"),
    ("const WfBind tb = binds[datas[q]];", "const WfBind tb = wf_probe_read_bind(eng, datas[q]);"),
    ("const WfBind tb = binds[tdid];", "const WfBind tb = wf_probe_read_bind(eng, tdid);"),
]
for old, new in sorted(bind_reads, key=lambda x: -len(x[0])):
    assert old in ltxt, f"Missing bind read: {old}"
    ltxt = ltxt.replace(old, new)

with open(lp, "w") as f:
    f.write(ltxt)

# 7. c_wavefront.c (init/dump + token fnode tracking + accessor callbacks, scoped to wf_compile_memory)
def patch_wf_compile_memory(replacements):
    cp = os.path.join(DST, "src/buster/compiler/c_wavefront.c")
    with open(cp, "r") as f:
        full = f.read()
    m0 = full.index("static bool wf_compile_memory(WfEngine* eng, bool timed)")
    m1 = full.index("\nstatic ", m0 + 40)
    seg = full[m0:m1]
    for old, new in replacements:
        cnt = seg.count(old)
        if cnt != 1:
            raise RuntimeError(f"wf_compile_memory: expected 1 match for:\n{old[:160]}\ngot {cnt}")
        seg = seg.replace(old, new, 1)
    with open(cp, "w") as f:
        f.write(full[:m0] + seg + full[m1:])

patch_wf_compile_memory([
    (
        "static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);\n    uint32_t fill = 0u;",
        "static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);\n"
        "    eng->inc_stack[0].probe_fnode = 0u;\n"
        "    wf_pc_init(eng->inc_stack[0].file_path_len > 0u ? (const char*)(eng->src_arena + eng->inc_stack[0].file_path_off) : \"<mem>\", eng->src_len);\n"
        "    eng->probe_mac_hook_on = 1u;\n    eng->probe_lower_fnode = 0u;\n    eng->probe_spill_fnode = 0u;\n    eng->probe_cur_fill = 0u;\n    uint32_t fill = 0u;"
    ),
    (
        "                fill = wf_drain_pp_spill(eng, fill, cap, &pending_exp);",
        "                const uint32_t sp_prev = fill;\n"
        "                fill = wf_drain_pp_spill(eng, fill, cap, &pending_exp);\n"
        "                for (uint32_t pi = sp_prev; pi < fill; pi += 1u) { eng->tile->probe_fnode[pi] = eng->probe_spill_fnode; }\n"
        "                eng->probe_cur_fill = fill;"
    ),
    (
        "            const uint32_t prev_fill = fill;",
        "            const uint32_t prev_fill = fill;\n            eng->probe_cur_fill = fill;"
    ),
    (
        "            if (use_raw ? (raw_end > 0u) : (n > fill))\n            {",
        "            if (use_raw ? (raw_end > 0u) : (n > fill))\n            {\n"
        "                const uint16_t cur_fn = wf_pc_active_fnode(eng, true);\n"
        "                const uint32_t raw_toks = use_raw ? raw_end : (n - fill);"
    ),
    (
        "                if (eng->pp_deferred_macro)\n                {\n                    pending_exp = eng->pp_deferred_pos;\n                }",
        "                wf_pc_add_toks(cur_fn, raw_toks, fill > prev_fill ? (fill - prev_fill) : 0u);\n"
        "                for (uint32_t pi = prev_fill; pi < fill; pi += 1u) { eng->tile->probe_fnode[pi] = cur_fn; }\n"
        "                if (eng->pp_spill_head < eng->pp_spill_tail) { eng->probe_spill_fnode = cur_fn; }\n"
        "                eng->probe_cur_fill = fill;\n"
        "                if (eng->pp_deferred_macro)\n                {\n                    pending_exp = eng->pp_deferred_pos;\n                }"
    ),
    (
        "            for (uint32_t di = 0u; di < defer_n; di += 1u)\n            {\n                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n                eng->pp_work_out[di].data = tile->data[lower_end + di];\n            }",
        "            for (uint32_t di = 0u; di < defer_n; di += 1u)\n            {\n                eng->pp_work_out[di].kind = tile->kind[lower_end + di];\n                eng->pp_work_out[di].data = tile->data[lower_end + di];\n                tile->probe_defer_fnode[di] = tile->probe_fnode[lower_end + di];\n            }"
    ),
    (
        "            if (rem_lower > 0u)\n            {\n                memmove(tile->kind, tile->kind + consumed, rem_lower);\n                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n            }",
        "            if (rem_lower > 0u)\n            {\n                memmove(tile->kind, tile->kind + consumed, rem_lower);\n                memmove(tile->data, tile->data + consumed, (size_t)rem_lower * sizeof(uint32_t));\n                memmove(tile->probe_fnode, tile->probe_fnode + consumed, (size_t)rem_lower * sizeof(uint16_t));\n            }"
    ),
    (
        "            for (uint32_t di = 0u; di < defer_n; di += 1u)\n            {\n                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n            }",
        "            for (uint32_t di = 0u; di < defer_n; di += 1u)\n            {\n                tile->kind[rem_lower + di] = eng->pp_work_out[di].kind;\n                tile->data[rem_lower + di] = eng->pp_work_out[di].data;\n                tile->probe_fnode[rem_lower + di] = tile->probe_defer_fnode[di];\n            }"
    ),
    (
        "    const bool built = !eng->failed && wf_build_elf(eng);",
        "    eng->probe_mac_hook_on = 0u;\n    const bool built = !eng->failed && wf_build_elf(eng);\n    if (built) { wf_pc_dump(eng); }"
    ),
])

# Append accessor callbacks to c_wavefront.c
cw_path = os.path.join(DST, "src/buster/compiler/c_wavefront.c")
with open(cw_path, "a") as f:
    f.write("""
// Disposable census probe accessors
const char* wf_pc_ident_str(const WfEngine* eng, uint32_t id, uint32_t* out_len)
{
    if (id == 0u || id > eng->ident_count) { *out_len = 0u; return NULL; }
    *out_len = (uint32_t)eng->ident_str_len[id];
    return (const char*)wf_ident_ptr(eng, id);
}
uint32_t wf_pc_lookup_ident_ro(const WfEngine* eng, const uint8_t* name, uint32_t len)
{
    if (len == 0u) return 0u;
    const uint32_t hash = len <= 24u ? wf_hash_24_u32(name, len) : wf_hash_long(name, len);
    return wf_lookup_ident_ro_len_hash(eng, name, len, hash);
}
bool wf_pc_get_sym_elf(const WfEngine* eng, uint32_t id, uint8_t* out_bind, uint16_t* out_shndx)
{
    if (id == 0u || id >= BUSTER_WF_MAX_IDENTS) return false;
    const uint32_t si = eng->ident_sym_idx[id];
    if (si == 0u || si >= eng->sym_count) return false;
    *out_bind = eng->syms[si].bind;
    *out_shndx = eng->syms[si].shndx;
    return true;
}
uint32_t wf_pc_get_inc_depth(const WfEngine* eng)
{
    return eng->inc_depth;
}
uint16_t wf_pc_get_inc_fnode(const WfEngine* eng, uint32_t depth)
{
    return eng->inc_stack[depth].probe_fnode;
}
""")

# Generate unified diff patch for receipt
res = subprocess.run(
    ["diff", "-ruN", os.path.join(STOCK, "src/buster/compiler"), os.path.join(DST, "src/buster/compiler")],
    capture_output=True, text=True
)
with open(os.path.join(ROOT, "part_a/probe_a_census.patch"), "w") as f:
    f.write(res.stdout)
print("Patched src_census cleanly; patch bytes:", len(res.stdout))
