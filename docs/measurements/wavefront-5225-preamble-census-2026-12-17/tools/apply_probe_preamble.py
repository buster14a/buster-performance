#!/usr/bin/env python3
"""Patch an exported clean src/ copy to build probe-preamble-wf-cc (#5225 & #5216)."""
import pathlib, shutil, sys


def must_replace(text: str, old: str, new: str, label: str) -> str:
    n = text.count(old)
    if n != 1:
        sys.exit(f"PATCH ERROR [{label}]: expected 1 match, found {n}")
    return text.replace(old, new, 1)


def main() -> None:
    if len(sys.argv) != 4:
        sys.exit("usage: apply_probe_preamble.py <clean_src> <dst_src> <probe_preamble.h>")
    clean_src = pathlib.Path(sys.argv[1])
    dst_src = pathlib.Path(sys.argv[2])
    hdr_path = pathlib.Path(sys.argv[3])
    if dst_src.exists():
        shutil.rmtree(dst_src)
    shutil.copytree(clean_src, dst_src)
    shutil.copy2(hdr_path, dst_src / "src/buster/compiler/probe_preamble.h")

    # 1. Patch c_wavefront_base.h:
    #    - track first_mac_mut_line via wf_note_mac_mut macro
    #    - include probe_preamble.h right after WfPrePool
    #    - hook wf_perf_push / wf_perf_pop to probe_p_stg_push / probe_p_stg_pop
    base_h = dst_src / "src/buster/compiler/c_wavefront_base.h"
    t = base_h.read_text()
    t = must_replace(
        t,
        "static inline __attribute__((always_inline)) void wf_note_mac_mut(WfEngine* eng, uint32_t mid, uint32_t id)\n"
        "{\n"
        "    wf_note_snap_mid(eng, mid);\n"
        "    wf_note_snap_id(eng, id);\n"
        "    if (__builtin_expect(mid != 0u && mid <= eng->pre_hwm_macro, 0))\n"
        "    {\n"
        "        eng->pre_mac_dirty = true;\n"
        "    }\n"
        "}",
        "static uint32_t g_pp_first_mac_mut_line_raw = 0u;\n"
        "static uint32_t g_pp_first_pmut_line_raw = 0u;\n"
        "static uint32_t g_pp_first_pmut_bit_raw = 0u;\n"
        "static inline __attribute__((always_inline)) void wf_note_mac_mut_loc(WfEngine* eng, uint32_t mid, uint32_t id, uint32_t loc_line)\n"
        "{\n"
        "    wf_note_snap_mid(eng, mid);\n"
        "    wf_note_snap_id(eng, id);\n"
        "    if (__builtin_expect(mid != 0u && mid <= eng->pre_hwm_macro, 0))\n"
        "    {\n"
        "        if (!eng->pre_mac_dirty && g_pp_first_mac_mut_line_raw == 0u) g_pp_first_mac_mut_line_raw = loc_line;\n"
        "        eng->pre_mac_dirty = true;\n"
        "    }\n"
        "}\n"
        "#define wf_note_mac_mut(eng, mid, id) wf_note_mac_mut_loc((eng), (mid), (id), (uint32_t)__LINE__)",
        "base.h wf_note_mac_mut",
    )
    t = must_replace(
        t,
        "    WfPreEntry entries[BUSTER_WF_PRE_MAX_ENTRIES];\n};",
        "    WfPreEntry entries[BUSTER_WF_PRE_MAX_ENTRIES];\n};\n\n#include \"probe_preamble.h\"",
        "base.h include probe_preamble.h",
    )
    t = must_replace(
        t,
        "static inline uint32_t wf_perf_push(WfEngine* eng, uint32_t new_stage)\n"
        "{\n"
        "    uint32_t result = WF_STG_COUNT;\n"
        "#if BUSTER_WF_ENABLE_TRACE",
        "static inline uint32_t wf_perf_push(WfEngine* eng, uint32_t new_stage)\n"
        "{\n"
        "    return probe_p_stg_push(eng, new_stage);\n"
        "}\n"
        "static inline uint32_t wf_perf_push_unused(WfEngine* eng, uint32_t new_stage)\n"
        "{\n"
        "    uint32_t result = WF_STG_COUNT;\n"
        "#if BUSTER_WF_ENABLE_TRACE",
        "base.h wf_perf_push",
    )
    t = must_replace(
        t,
        "static inline void wf_perf_pop(WfEngine* eng, uint32_t prev_stage)\n"
        "{\n"
        "#if BUSTER_WF_ENABLE_TRACE",
        "static inline void wf_perf_pop(WfEngine* eng, uint32_t prev_stage)\n"
        "{\n"
        "    probe_p_stg_pop(eng, prev_stage);\n"
        "}\n"
        "static inline void wf_perf_pop_unused(WfEngine* eng, uint32_t prev_stage)\n"
        "{\n"
        "#if BUSTER_WF_ENABLE_TRACE",
        "base.h wf_perf_pop",
    )
    # Mark unused helpers to satisfy -Werror
    t = t.replace("static inline uint32_t wf_perf_push_unused", "static inline __attribute__((unused)) uint32_t wf_perf_push_unused")
    t = t.replace("static inline void wf_perf_pop_unused", "static inline __attribute__((unused)) void wf_perf_pop_unused")
    base_h.write_text(t)

    # 2. Tag first_pmut_line in c_wavefront_pp.c & c_wavefront_lower.c
    for rel in ("src/buster/compiler/c_wavefront_pp.c", "src/buster/compiler/c_wavefront_lower.c"):
        p = dst_src / rel
        txt = p.read_text()
        lines = txt.splitlines(keepends=True)
        out_lines = []
        for idx, line in enumerate(lines, start=1):
            if "eng->pre_mut_mask |=" in line:
                indent = line[: len(line) - len(line.lstrip())]
                rhs = line.split("|=", 1)[1].strip().rstrip(";")
                out_lines.append(
                    f"{indent}if (g_pp_first_pmut_line_raw == 0u) {{ g_pp_first_pmut_line_raw = {idx}u; g_pp_first_pmut_bit_raw = (uint32_t)({rhs}); }}\n"
                )
            out_lines.append(line)
        p.write_text("".join(out_lines))

    # 3. Instrument c_wavefront.c: wf_engine_reset_warm, wf_pre_block_scan_ex, wf_pre_restore_cold, wf_compile_unit_pooled
    wf_c = dst_src / "src/buster/compiler/c_wavefront.c"
    t = wf_c.read_text()

    # 3a. wf_engine_reset_warm
    t = must_replace(
        t,
        "static void wf_engine_reset_warm(WfEngine* eng)\n{\n    eng->warm_reset_count += 1u;",
        "static void wf_engine_reset_warm(WfEngine* eng)\n{\n"
        "    const bool _pp_log_rst = g_pp.enabled && !g_pp.pmu_only && g_pp.in_main_reset;\n"
        "    if (g_pp.in_main_reset) probe_p_pmu_begin(0);\n"
        "    const uint64_t _pp_rt0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "    uint64_t _pp_r_mac = 0u, _pp_r_bits = 0u, _pp_r_memb = 0u, _pp_r_dirty = 0u, _pp_r_sec = 0u, _pp_r_pah = 0u, _pp_r_snap = 0u;\n"
        "    const int32_t _pp_prev_ent_id = (eng->last_pre_ent != NULL && eng->pre_pool != NULL) ? (int32_t)(eng->last_pre_ent - eng->pre_pool->entries) : -1;\n"
        "    const uint32_t _pp_pmut = eng->pre_mut_mask;\n"
        "    const bool _pp_pmac_dirty = eng->pre_mac_dirty;\n"
        "    const uint32_t _pp_pre_hwm_mac = eng->pre_hwm_macro;\n"
        "    const uint32_t _pp_pre_hwm_hdr = eng->pre_hwm_hdr;\n"
        "    const uint32_t _pp_old_mac_cnt = eng->macro_count;\n"
        "    const uint32_t _pp_ident_cnt = eng->ident_count;\n"
        "    const uint32_t _pp_bind_dc = eng->bind_dirty_count;\n"
        "    const uint32_t _pp_sym_dc = eng->sym_dirty_count;\n"
        "    const uint32_t _pp_tag_dc = eng->tag_dirty_count;\n"
        "    const uint32_t _pp_ty_dc = eng->ty_extra_dirty_count;\n"
        "    const uint32_t _pp_proto_cnt = eng->lazy_proto_count;\n"
        "    const uint32_t _pp_arr_cnt = eng->arr_count;\n"
        "    const uint32_t _pp_hdr_cnt = eng->hdr_cache_count;\n"
        "    const uint32_t _pp_hdr_ang_cnt = eng->hdr_ang_count;\n"
        "    const uint32_t _pp_memb_dc = eng->memb_dirty_count;\n"
        "    const uint32_t _pp_ro_z = eng->rodata_used, _pp_da_z = eng->data_used, _pp_td_z = eng->tdata_used;\n"
        "    uint32_t _pp_snap_mc = 0u, _pp_memb_l1_bits = 0u;\n"
        "    uint64_t _pp_bind_clr_b = 0u, _pp_sym_clr_b = 0u, _pp_tag_clr_b = 0u, _pp_ty_clr_b = 0u;\n"
        "    eng->warm_reset_count += 1u;",
        "reset_warm entry",
    )
    t = must_replace(
        t,
        "            const uint32_t snap_mc = use_snap ? snap->macro_count : 0u;",
        "            const uint32_t snap_mc = use_snap ? snap->macro_count : 0u;\n"
        "            _pp_snap_mc = snap_mc;",
        "reset_warm snap_mc",
    )
    t = must_replace(
        t,
        "            if (old_mac_cnt >= m_start)\n            {\n                WfMacFast* const restrict mfid = eng->mac_fast_id;",
        "            const uint64_t _pp_tm0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "            if (old_mac_cnt >= m_start)\n            {\n                WfMacFast* const restrict mfid = eng->mac_fast_id;",
        "reset_warm mac_scatter start",
    )
    t = must_replace(
        t,
        "                        moi[mid_id] = 0u;\n                        memset(&mfid[mid_id], 0, sizeof(WfMacFast));\n                    }\n                }\n            }\n            memset(imb, 0, bit_words);",
        "                        moi[mid_id] = 0u;\n                        memset(&mfid[mid_id], 0, sizeof(WfMacFast));\n                    }\n                }\n            }\n"
        "            const uint64_t _pp_tb0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "            if (_pp_log_rst) _pp_r_mac += _pp_tb0 - _pp_tm0;\n"
        "            memset(imb, 0, bit_words);",
        "reset_warm mac_scatter end / bitsets start",
    )
    t = must_replace(
        t,
        "                memset(eng->pp_plan_dep_bits, 0, bit_words);\n            }\n        }\n        else if (eng->has_defines)",
        "                memset(eng->pp_plan_dep_bits, 0, bit_words);\n            }\n"
        "            if (_pp_log_rst) _pp_r_bits += probe_p_cycles() - _pp_tb0;\n"
        "        }\n        else if (eng->has_defines)",
        "reset_warm bitsets end",
    )
    t = must_replace(
        t,
        "    if (eng->struct_field_count != 0u || eng->memb_dirty_count != 0u)\n    {",
        "    const uint64_t _pp_tmb0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "    if (eng->struct_field_count != 0u || eng->memb_dirty_count != 0u)\n    {",
        "reset_warm members start",
    )
    t = must_replace(
        t,
        "                    while (bits != 0u)\n                    {\n                        ml1[base + (uint32_t)__builtin_ctzll(bits)].full_key = 0u;",
        "                    if (_pp_log_rst) _pp_memb_l1_bits += (uint32_t)__builtin_popcountll(bits);\n"
        "                    while (bits != 0u)\n                    {\n                        ml1[base + (uint32_t)__builtin_ctzll(bits)].full_key = 0u;",
        "reset_warm memb_l1 popcount",
    )
    t = must_replace(
        t,
        "        eng->memb_dirty_count = 0u;\n    }\n    if (!eng->failed && eng->bind_dirty_count <= 4096u)",
        "        eng->memb_dirty_count = 0u;\n    }\n"
        "    const uint64_t _pp_td0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "    if (_pp_log_rst) _pp_r_memb += _pp_td0 - _pp_tmb0;\n"
        "    _pp_bind_clr_b = (!eng->failed && eng->bind_dirty_count <= 4096u) ? ((uint64_t)eng->bind_dirty_count * sizeof(WfBind)) : ((uint64_t)nclear * sizeof(WfBind));\n"
        "    _pp_sym_clr_b = (eng->sym_dirty_count <= 2048u) ? ((uint64_t)eng->sym_dirty_count * sizeof(uint32_t)) : ((uint64_t)nclear * sizeof(uint32_t));\n"
        "    _pp_ty_clr_b = (!eng->failed && eng->ty_extra_dirty_count <= 4096u) ? ((uint64_t)eng->ty_extra_dirty_count) : ((uint64_t)nclear);\n"
        "    _pp_tag_clr_b = (eng->tag_dirty_count <= 1024u) ? ((uint64_t)eng->tag_dirty_count * sizeof(uint32_t)) : ((uint64_t)nclear * sizeof(uint32_t));\n"
        "    if (!eng->failed && eng->bind_dirty_count <= 4096u)",
        "reset_warm dirty lists start",
    )
    t = must_replace(
        t,
        "    eng->tag_dirty_count = 0u;\n\n    eng->struct_field_count = 0u;",
        "    eng->tag_dirty_count = 0u;\n"
        "    if (_pp_log_rst) _pp_r_dirty += probe_p_cycles() - _pp_td0;\n\n    eng->struct_field_count = 0u;",
        "reset_warm dirty lists end",
    )
    t = must_replace(
        t,
        "    if (eng->rodata_used != 0u)\n    {\n        memset(eng->rodata, 0, eng->rodata_used);",
        "    const uint64_t _pp_ts0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "    if (eng->rodata_used != 0u)\n    {\n        memset(eng->rodata, 0, eng->rodata_used);",
        "reset_warm sections start",
    )
    t = must_replace(
        t,
        "    if (eng->tdata_used != 0u)\n    {\n        memset(eng->tdata, 0, eng->tdata_used);\n    }",
        "    if (eng->tdata_used != 0u)\n    {\n        memset(eng->tdata, 0, eng->tdata_used);\n    }\n"
        "    if (_pp_log_rst) _pp_r_sec += probe_p_cycles() - _pp_ts0;",
        "reset_warm sections end",
    )
    t = must_replace(
        t,
        "    if (eng->lazy_proto_count != 0u)\n    {",
        "    const uint64_t _pp_tpah0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "    if (eng->lazy_proto_count != 0u)\n    {",
        "reset_warm proto_arr_hdr start",
    )
    t = must_replace(
        t,
        "    if (use_snap)\n    {\n        const uint32_t nid = snap->ident_count + 1u;",
        "    const uint64_t _pp_tsnp0 = _pp_log_rst ? probe_p_cycles() : 0u;\n"
        "    if (_pp_log_rst) _pp_r_pah += _pp_tsnp0 - _pp_tpah0;\n"
        "    if (use_snap)\n    {\n        const uint32_t nid = snap->ident_count + 1u;",
        "reset_warm snap start",
    )
    t = must_replace(
        t,
        "    eng->tile->alt_kind = eng->tile->buf1_kind;\n    eng->tile->alt_data = eng->tile->buf1_data;\n}\n\nstatic void wf_unmap_source",
        "    eng->tile->alt_kind = eng->tile->buf1_kind;\n    eng->tile->alt_data = eng->tile->buf1_data;\n"
        "    if (_pp_log_rst)\n"
        "    {\n"
        "        const uint64_t _pp_rt1 = probe_p_cycles();\n"
        "        _pp_r_snap += _pp_rt1 - _pp_tsnp0;\n"
        "        const uint64_t _pp_rtot = _pp_rt1 - _pp_rt0;\n"
        "        g_pp.rst_total = _pp_rtot; g_pp.rst_mac_scatter = _pp_r_mac; g_pp.rst_bitsets = _pp_r_bits;\n"
        "        g_pp.rst_members = _pp_r_memb; g_pp.rst_dirty_lists = _pp_r_dirty; g_pp.rst_sections = _pp_r_sec;\n"
        "        g_pp.rst_proto_arr_hdr = _pp_r_pah; g_pp.rst_predef_snap = _pp_r_snap;\n"
        "        if (g_pp.f_resets != NULL)\n"
        "        {\n"
        "            const uint32_t _m_clr = (_pp_old_mac_cnt > _pp_snap_mc) ? (_pp_old_mac_cnt - _pp_snap_mc) : 0u;\n"
        "            const uint32_t _m_post = (_pp_pre_hwm_mac > 0u && _pp_old_mac_cnt >= _pp_pre_hwm_mac) ? (_pp_old_mac_cnt - _pp_pre_hwm_mac) : _m_clr;\n"
        "            const uint32_t _b_post = (_pp_prev_ent_id >= 0 && _pp_bind_dc >= g_pp.pre_bind_dirty_hwm) ? (_pp_bind_dc - g_pp.pre_bind_dirty_hwm) : _pp_bind_dc;\n"
        "            const uint32_t _s_post = (_pp_prev_ent_id >= 0 && _pp_sym_dc >= g_pp.pre_sym_dirty_hwm) ? (_pp_sym_dc - g_pp.pre_sym_dirty_hwm) : _pp_sym_dc;\n"
        "            const uint32_t _t_post = (_pp_prev_ent_id >= 0 && _pp_tag_dc >= g_pp.pre_tag_dirty_hwm) ? (_pp_tag_dc - g_pp.pre_tag_dirty_hwm) : _pp_tag_dc;\n"
        "            const uint32_t _ty_post = (_pp_prev_ent_id >= 0 && _pp_ty_dc >= g_pp.pre_ty_extra_dirty_hwm) ? (_pp_ty_dc - g_pp.pre_ty_extra_dirty_hwm) : _pp_ty_dc;\n"
        "            const uint32_t _pr_post = (_pp_prev_ent_id >= 0 && _pp_proto_cnt >= g_pp.pre_lazy_proto_hwm) ? (_pp_proto_cnt - g_pp.pre_lazy_proto_hwm) : _pp_proto_cnt;\n"
        "            const uint32_t _ar_post = (_pp_prev_ent_id >= 0 && _pp_arr_cnt >= g_pp.pre_arr_hwm) ? (_pp_arr_cnt - g_pp.pre_arr_hwm) : _pp_arr_cnt;\n"
        "            const uint32_t _hd_post = (_pp_prev_ent_id >= 0 && _pp_hdr_cnt >= _pp_pre_hwm_hdr) ? (_pp_hdr_cnt - _pp_pre_hwm_hdr) : _pp_hdr_cnt;\n"
        "            const uint32_t _mb_post = (_pp_prev_ent_id >= 0 && _pp_memb_dc >= g_pp.pre_memb_dirty_hwm) ? (_pp_memb_dc - g_pp.pre_memb_dirty_hwm) : _pp_memb_dc;\n"
        "            fprintf(g_pp.f_resets, \"%u\\t%u\\t%u\\t%u\\t%d\\t0x%x\\t%u\\t%u\\t%u\\t0x%x\\t%u\\t%u\\t%zu\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%llu\\t%u\\t%u\\t%u\\t%llu\\t%u\\t%u\\t%u\\t%llu\\t%u\\t%u\\t%u\\t%llu\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%zu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\n\",\n"
        "                    g_pp.cur_unit_idx, persist_idents ? 1u : 0u, use_snap ? 1u : 0u, snap_mac_clean ? 1u : 0u,\n"
        "                    (int)_pp_prev_ent_id, _pp_pmut, _pp_pmac_dirty ? 1u : 0u,\n"
        "                    g_pp_first_mac_mut_line_raw, g_pp_first_pmut_line_raw, g_pp_first_pmut_bit_raw, g_pp.prev_hoist_cnt,\n"
        "                    _pp_ident_cnt, bit_words,\n"
        "                    _pp_old_mac_cnt, _pp_snap_mc, _pp_pre_hwm_mac, _m_clr, _m_post,\n"
        "                    _pp_bind_dc, g_pp.pre_bind_dirty_hwm, _b_post, (unsigned long long)_pp_bind_clr_b,\n"
        "                    _pp_sym_dc, g_pp.pre_sym_dirty_hwm, _s_post, (unsigned long long)_pp_sym_clr_b,\n"
        "                    _pp_tag_dc, g_pp.pre_tag_dirty_hwm, _t_post, (unsigned long long)_pp_tag_clr_b,\n"
        "                    _pp_ty_dc, g_pp.pre_ty_extra_dirty_hwm, _ty_post, (unsigned long long)_pp_ty_clr_b,\n"
        "                    _pp_proto_cnt, g_pp.pre_lazy_proto_hwm, _pr_post,\n"
        "                    _pp_arr_cnt, g_pp.pre_arr_hwm, _ar_post,\n"
        "                    _pp_hdr_cnt, _pp_hdr_ang_cnt, _pp_pre_hwm_hdr, g_pp.pre_hdr_ang_hwm, _hd_post,\n"
        "                    _pp_memb_dc, g_pp.pre_memb_dirty_hwm, _mb_post, _pp_memb_l1_bits,\n"
        "                    _pp_ro_z, _pp_da_z, _pp_td_z, use_snap ? sizeof(snap->defined_bloom) : (size_t)0u,\n"
        "                    (unsigned long long)_pp_rtot, (unsigned long long)_pp_r_mac, (unsigned long long)_pp_r_bits,\n"
        "                    (unsigned long long)_pp_r_memb, (unsigned long long)_pp_r_dirty, (unsigned long long)_pp_r_sec,\n"
        "                    (unsigned long long)_pp_r_pah, (unsigned long long)_pp_r_snap);\n"
        "        }\n"
        "    }\n"
        "    if (g_pp.in_main_reset) probe_p_pmu_end(0);\n"
        "}\n\nstatic void wf_unmap_source",
        "reset_warm exit",
    )

    # 3b. wf_pre_block_scan_ex stop_reason
    t = must_replace(
        t,
        "    bool quoted = false;\n    bool more = true;",
        "    bool quoted = false;\n    bool more = true;\n    const char* _pp_stop = \"eof\";",
        "scan_ex stop init",
    )
    t = must_replace(
        t,
        "            else\n            {\n                more = false;\n            }\n        }\n        else\n        {\n            more = false;\n        }\n    }",
        "            else\n            {\n                _pp_stop = \"other_pp\";\n                more = false;\n            }\n        }\n        else\n        {\n            _pp_stop = \"c_code\";\n            more = false;\n        }\n    }\n    g_pp.cur_scan_stop = _pp_stop;",
        "scan_ex stop other/c_code",
    )
    t = must_replace(
        t,
        "                        if (vc == '\\\\' || vc == '#' || vc == '\"' || vc == '\\'' ||\n"
        "                            (vc == '_' && ve + 1u < lim && s[ve + 1u] == '_'))\n"
        "                        {\n"
        "                            okl = false;\n"
        "                            break;\n"
        "                        }",
        "                        if (vc == '\\\\' || vc == '#' || vc == '\"' || vc == '\\'' ||\n"
        "                            (vc == '_' && ve + 1u < lim && s[ve + 1u] == '_'))\n"
        "                        {\n"
        "                            _pp_stop = \"define_complex\";\n"
        "                            okl = false;\n"
        "                            break;\n"
        "                        }",
        "scan_ex stop define_complex",
    )
    t = must_replace(
        t,
        "                okl = okl && nlen >= 1u && nlen <= 128u && p < lim &&\n"
        "                      (s[p] == ' ' || s[p] == '\\t' || s[p] == '\\r' || s[p] == '\\n' || s[p] == '/');",
        "                okl = okl && nlen >= 1u && nlen <= 128u && p < lim &&\n"
        "                      (s[p] == ' ' || s[p] == '\\t' || s[p] == '\\r' || s[p] == '\\n' || s[p] == '/');\n"
        "                if (!okl) _pp_stop = (p < lim && s[p] == '(') ? \"define_fnlike\" : \"define_bad\";",
        "scan_ex stop define_fnlike",
    )

    # 3c. wf_pre_restore_cold full copy/skip + common-prefix + sub-phase timings + PMU
    t = must_replace(
        t,
        "static void wf_pre_restore_cold(WfEngine* eng, const WfPrePool* pool, const WfPreEntry* ent)\n{\n    const bool same_ent = (eng->last_pre_ent == ent && eng->last_pre_gen == pool->generation);",
        "static void wf_pre_restore_cold(WfEngine* eng, const WfPrePool* pool, const WfPreEntry* ent)\n{\n"
        "    const bool _pp_log_rs = g_pp.enabled && !g_pp.pmu_only;\n"
        "    const WfPreEntry* const _pp_prev_e = eng->last_pre_ent;\n"
        "    const int32_t _pp_prev_id = (_pp_prev_e != NULL) ? (int32_t)(_pp_prev_e - pool->entries) : -1;\n"
        "    const int32_t _pp_cur_id = (int32_t)(ent - pool->entries);\n"
        "    uint32_t _pp_pl = 0u, _pp_cl = 0u, _pp_cpl = 0u, _pp_cpb = 0u;\n"
        "    int32_t _pp_lca_id = -1;\n"
        "    if (_pp_log_rs) probe_p_compute_common_prefix(pool, _pp_prev_e, ent, &_pp_pl, &_pp_cl, &_pp_cpl, &_pp_cpb, &_pp_lca_id);\n"
        "    probe_p_pmu_begin(1);\n"
        "    const uint64_t _pp_rs_t0 = _pp_log_rs ? probe_p_cycles() : 0u;\n"
        "    uint64_t _pp_d_cp = 0u, _pp_d_sk = 0u, _pp_s_cp = 0u, _pp_s_sk = 0u;\n"
        "    uint64_t _pp_sp_mac = 0u, _pp_sp_bind = 0u, _pp_sp_sym = 0u, _pp_sp_tag = 0u, _pp_sp_proto = 0u, _pp_sp_bits = 0u, _pp_sp_oth = 0u;\n"
        "    uint64_t _pp_hdr_n = 0u, _pp_arr_n = 0u, _pp_msets = 0u, _pp_frecs = 0u;\n"
        "    uint64_t _pp_c_dense = 0u, _pp_c_hdr = 0u, _pp_c_arr = 0u, _pp_c_sp_mac = 0u, _pp_c_sp_bind = 0u, _pp_c_sp_oth = 0u, _pp_c_oth = 0u;\n"
        "    const bool same_ent = (eng->last_pre_ent == ent && eng->last_pre_gen == pool->generation);",
        "restore entry",
    )
    t = must_replace(
        t,
        "            if (!skip_tab)\n            {\n                if (__builtin_expect(tab == WF_PT_HDR_CACHE, 0))\n                {",
        "            if (skip_tab) { if (_pp_log_rs) _pp_d_sk += r->len; }\n"
        "            if (!skip_tab)\n            {\n                if (__builtin_expect(tab == WF_PT_HDR_CACHE, 0))\n                {\n"
        "                    const uint64_t _pp_th0 = _pp_log_rs ? probe_p_cycles() : 0u;",
        "restore table skip/hdr start",
    )
    t = must_replace(
        t,
        "                    if (!hdr_cache_clean)\n                    {\n                        memcpy(wf_pre_table_base(eng, tab) + r->arg, pay, r->len);\n                    }",
        "                    if (!hdr_cache_clean)\n                    {\n                        if (_pp_log_rs) _pp_d_cp += r->len;\n                        memcpy(wf_pre_table_base(eng, tab) + r->arg, pay, r->len);\n                    }\n"
        "                    else if (_pp_log_rs) _pp_d_sk += r->len;",
        "restore hdr_cache copy/skip",
    )
    t = must_replace(
        t,
        "                        if (hc[ci].req_angled)\n                        {\n                            wf_hdr_ang_put(eng, ci, hc[ci].req_hash);\n                        }\n                    }\n                }\n                else\n                {\n                    memcpy(wf_pre_table_base(eng, tab) + r->arg, pay, r->len);",
        "                        if (hc[ci].req_angled)\n                        {\n                            wf_hdr_ang_put(eng, ci, hc[ci].req_hash);\n                        }\n                    }\n"
        "                    if (_pp_log_rs) { _pp_hdr_n += (c1 - c0); _pp_c_hdr += probe_p_cycles() - _pp_th0; }\n"
        "                }\n                else\n                {\n"
        "                    const uint64_t _pp_tdn0 = _pp_log_rs ? probe_p_cycles() : 0u;\n"
        "                    if (_pp_log_rs) _pp_d_cp += r->len;\n"
        "                    memcpy(wf_pre_table_base(eng, tab) + r->arg, pay, r->len);",
        "restore hdr end / dense start",
    )
    t = must_replace(
        t,
        "                        }\n                    }\n                }\n            }\n        }\n        else if (r->kind == WF_PRE_K_ARR)",
        "                        }\n                    }\n"
        "                    if (_pp_log_rs) _pp_c_dense += probe_p_cycles() - _pp_tdn0;\n"
        "                }\n            }\n        }\n        else if (r->kind == WF_PRE_K_ARR)",
        "restore dense end",
    )
    t = must_replace(
        t,
        "        else if (r->kind == WF_PRE_K_ARR)\n        {\n            uint16_t* const slots = eng->arr_ht_slots;",
        "        else if (r->kind == WF_PRE_K_ARR)\n        {\n"
        "            const uint64_t _pp_ta0 = _pp_log_rs ? probe_p_cycles() : 0u;\n"
        "            uint16_t* const slots = eng->arr_ht_slots;",
        "restore arr start",
    )
    t = must_replace(
        t,
        "            for (uint32_t i = 2u; i <= r->arg; i += 1u)\n            {\n                ht[slots[i]] = (uint16_t)i;\n            }\n        }",
        "            for (uint32_t i = 2u; i <= r->arg; i += 1u)\n            {\n                ht[slots[i]] = (uint16_t)i;\n            }\n"
        "            if (_pp_log_rs) { _pp_arr_n += (r->arg >= 2u ? r->arg - 1u : 0u); if (!same_ent) _pp_d_cp += r->len; else _pp_d_sk += r->len; _pp_c_arr += probe_p_cycles() - _pp_ta0; }\n        }",
        "restore arr end",
    )
    t = must_replace(
        t,
        "        else if (r->kind == WF_PRE_K_FIELD)\n        {",
        "        else if (r->kind == WF_PRE_K_FIELD)\n        {\n            const uint64_t _pp_tf0 = _pp_log_rs ? probe_p_cycles() : 0u;",
        "restore field start",
    )
    t = must_replace(
        t,
        "            else\n            {\n                memcpy(dst, pay, r->len);\n            }\n        }\n        else if (r->kind == WF_PRE_K_SPARSE)",
        "            else\n            {\n                memcpy(dst, pay, r->len);\n            }\n"
        "            if (_pp_log_rs) { _pp_frecs += 1u; _pp_c_oth += probe_p_cycles() - _pp_tf0; }\n        }\n        else if (r->kind == WF_PRE_K_SPARSE)",
        "restore field end",
    )
    t = must_replace(
        t,
        "        else if (r->kind == WF_PRE_K_SPARSE)\n        {\n            uint8_t* const restrict base = wf_pre_table_base(eng, r->tab);",
        "        else if (r->kind == WF_PRE_K_SPARSE)\n        {\n"
        "            const uint64_t _pp_tsp0 = _pp_log_rs ? probe_p_cycles() : 0u;\n"
        "            uint8_t* const restrict base = wf_pre_table_base(eng, r->tab);",
        "restore sparse start",
    )
    t = must_replace(
        t,
        "                else\n                {\n                    for (uint32_t i = 0u; i < n; i += 1u)\n                    {\n                        b[ids[i]] = v[i];\n                    }\n                }\n            }\n        }\n        else if (r->kind == WF_PRE_K_SET)",
        "                else\n                {\n                    for (uint32_t i = 0u; i < n; i += 1u)\n                    {\n                        b[ids[i]] = v[i];\n                    }\n                }\n            }\n"
        "            if (_pp_log_rs)\n"
        "            {\n"
        "                const uint64_t _dt = probe_p_cycles() - _pp_tsp0;\n"
        "                if (r->tab == WF_PT_MAC_OF_IDENT) { _pp_sp_mac += n; _pp_c_sp_mac += _dt; }\n"
        "                else if (r->tab == WF_PT_BINDS) { _pp_sp_bind += n; _pp_c_sp_bind += _dt; }\n"
        "                else {\n"
        "                    _pp_c_sp_oth += _dt;\n"
        "                    if (r->tab == WF_PT_SYM_IDX) _pp_sp_sym += n;\n"
        "                    else if (r->tab == WF_PT_TAG_STRUCT) _pp_sp_tag += n;\n"
        "                    else if (r->tab == WF_PT_FN_PROTO) _pp_sp_proto += n;\n"
        "                    else if (r->tab == WF_PT_IS_MACRO_BITS || r->tab == WF_PT_IS_DEFINED_BITS || r->tab == WF_PT_DEFINED_BLOOM || r->tab == WF_PT_PLAN_DEP_BITS) _pp_sp_bits += n;\n"
        "                    else _pp_sp_oth += n;\n"
        "                }\n"
        "            }\n"
        "        }\n        else if (r->kind == WF_PRE_K_SET)",
        "restore sparse end",
    )
    t = must_replace(
        t,
        "        else if (r->kind == WF_PRE_K_SET)\n        {\n            memcpy(&eng->members[r->arg], pay, sizeof(WfMemberSet));\n        }\n        else if (!same_ent)\n        {\n            memcpy(eng->src_arena + r->arg, pay, r->len);\n        }",
        "        else if (r->kind == WF_PRE_K_SET)\n        {\n            const uint64_t _pp_tsm0 = _pp_log_rs ? probe_p_cycles() : 0u;\n            memcpy(&eng->members[r->arg], pay, sizeof(WfMemberSet));\n            if (_pp_log_rs) { _pp_msets += 1u; _pp_c_oth += probe_p_cycles() - _pp_tsm0; }\n        }\n        else if (!same_ent)\n        {\n            const uint64_t _pp_tsrc0 = _pp_log_rs ? probe_p_cycles() : 0u;\n            memcpy(eng->src_arena + r->arg, pay, r->len);\n            if (_pp_log_rs) { _pp_s_cp += r->len; _pp_c_oth += probe_p_cycles() - _pp_tsrc0; }\n        }\n        else if (_pp_log_rs) { _pp_s_sk += r->len; }",
        "restore set/src",
    )
    t = must_replace(
        t,
        "    eng->pre_mut_mask = 0u;\n    eng->pre_mac_dirty = false;\n}",
        "    eng->pre_mut_mask = 0u;\n    eng->pre_mac_dirty = false;\n"
        "    probe_p_pmu_end(1);\n"
        "    if (_pp_log_rs)\n"
        "    {\n"
        "        const uint64_t _pp_rs_dt = probe_p_cycles() - _pp_rs_t0;\n"
        "        if (g_pp.in_cap_chain_restore) g_pp.cyc_cap_chain_restore += _pp_rs_dt;\n"
        "        else\n"
        "        {\n"
        "            g_pp.cyc_restore += _pp_rs_dt;\n"
        "            g_pp.last_prev_lines = _pp_pl; g_pp.last_cur_lines = _pp_cl;\n"
        "            g_pp.last_cp_lines = _pp_cpl; g_pp.last_cp_bytes = _pp_cpb; g_pp.last_lca_ready_id = _pp_lca_id;\n"
        "            g_pp.cur_same_ent = same_ent; g_pp.cur_pre_mac_clean = pre_mac_clean; g_pp.cur_pmut = pmut;\n"
        "        }\n"
        "        if (g_pp.f_restores != NULL)\n"
        "        {\n"
        "            fprintf(g_pp.f_restores, \"%u\\t%u\\t%d\\t%d\\t%u\\t%u\\t0x%x\\t%u\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%u\\t%u\\t%u\\t%u\\t%d\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\n\",\n"
        "                    g_pp.cur_unit_idx, g_pp.in_cap_chain_restore ? 1u : 0u,\n"
        "                    (int)_pp_cur_id, (int)_pp_prev_id, same_ent ? 1u : 0u, pre_mac_clean ? 1u : 0u, pmut,\n"
        "                    ent->snap_len, (unsigned long long)_pp_d_cp, (unsigned long long)_pp_d_sk,\n"
        "                    (unsigned long long)_pp_s_cp, (unsigned long long)_pp_s_sk,\n"
        "                    (unsigned long long)_pp_sp_mac, (unsigned long long)_pp_sp_bind,\n"
        "                    (unsigned long long)_pp_sp_sym, (unsigned long long)_pp_sp_tag,\n"
        "                    (unsigned long long)_pp_sp_proto, (unsigned long long)_pp_sp_bits,\n"
        "                    (unsigned long long)_pp_sp_oth, (unsigned long long)_pp_hdr_n,\n"
        "                    (unsigned long long)_pp_arr_n, (unsigned long long)_pp_msets, (unsigned long long)_pp_frecs,\n"
        "                    _pp_pl, _pp_cl, _pp_cpl, _pp_cpb, (int)_pp_lca_id,\n"
        "                    (unsigned long long)_pp_rs_dt, (unsigned long long)_pp_c_dense,\n"
        "                    (unsigned long long)_pp_c_hdr, (unsigned long long)_pp_c_arr,\n"
        "                    (unsigned long long)_pp_c_sp_mac, (unsigned long long)_pp_c_sp_bind,\n"
        "                    (unsigned long long)_pp_c_sp_oth, (unsigned long long)_pp_c_oth);\n"
        "        }\n"
        "    }\n"
        "}",
        "restore exit",
    )

    # 3d. wf_compile_unit_pooled hooks
    t = must_replace(
        t,
        "        uint32_t skip = wf_pre_block_scan_ex(eng, pool, eng->src, eng->src_len, canon, &blen, &quoted, &bounds, hoists, &hoist_cnt);",
        "        g_pp.cur_prev_ent_id = (eng->last_pre_ent != NULL) ? (int32_t)(eng->last_pre_ent - pool->entries) : -1;\n"
        "        const uint64_t _pp_sc0 = (g_pp.enabled && !g_pp.pmu_only) ? probe_p_cycles() : 0u;\n"
        "        uint32_t skip = wf_pre_block_scan_ex(eng, pool, eng->src, eng->src_len, canon, &blen, &quoted, &bounds, hoists, &hoist_cnt);\n"
        "        if (g_pp.enabled && !g_pp.pmu_only) g_pp.cyc_scan = probe_p_cycles() - _pp_sc0;\n"
        "        g_pp.cur_scan_blen = blen; g_pp.cur_scan_lines = bounds.count; g_pp.cur_hoist_cnt = hoist_cnt; g_pp.cur_quoted = quoted;",
        "pooled scan_ex timing",
    )
    t = must_replace(
        t,
        "                    if (can_chain)\n                    {\n                        wf_pre_restore_cold(eng, pool, ready_ent);\n                        eng->pre_skip = ready_ent->block_len;\n                    }",
        "                    if (can_chain)\n                    {\n"
        "                        g_pp.cur_did_chain = true;\n"
        "                        g_pp.cur_chain_parent_id = (int32_t)(ready_ent - pool->entries);\n"
        "                        g_pp.in_cap_chain_restore = true;\n"
        "                        wf_pre_restore_cold(eng, pool, ready_ent);\n"
        "                        g_pp.in_cap_chain_restore = false;\n"
        "                        eng->pre_skip = ready_ent->block_len;\n"
        "                    }",
        "pooled chain restore",
    )
    t = must_replace(
        t,
        "                    eng->pre_capturing = track_touched;\n"
        "                    const bool built = wf_compile_memory(eng, false);\n"
        "                    eng->pre_capturing = false;\n"
        "                    const char* const why = built ? wf_pre_capture_cold(eng, pool, seen_ent) : \"the preamble did not compile alone\";",
        "                    eng->pre_capturing = track_touched;\n"
        "                    g_pp.in_cap_compile = true;\n"
        "                    const uint64_t _pp_cc0 = (g_pp.enabled && !g_pp.pmu_only) ? probe_p_cycles() : 0u;\n"
        "                    const bool built = wf_compile_memory(eng, false);\n"
        "                    const uint64_t _pp_cc1 = (g_pp.enabled && !g_pp.pmu_only) ? probe_p_cycles() : 0u;\n"
        "                    g_pp.in_cap_compile = false;\n"
        "                    eng->pre_capturing = false;\n"
        "                    const char* const why = built ? wf_pre_capture_cold(eng, pool, seen_ent) : \"the preamble did not compile alone\";\n"
        "                    if (g_pp.enabled && !g_pp.pmu_only) { g_pp.cyc_cap_compile += _pp_cc1 - _pp_cc0; g_pp.cyc_cap_pack += probe_p_cycles() - _pp_cc1; }\n"
        "                    if (why == NULL) g_pp.cur_did_capture = true;\n"
        "                    else { g_pp.cur_did_capture_refused = true; g_pp.cur_refusal_reason = why; }",
        "pooled capture timing",
    )
    t = must_replace(
        t,
        "            if (ready_ent != NULL && ready_idx >= 0)\n            {\n                ent = ready_ent;\n                skip = bounds.lines[ready_idx].skip;\n            }",
        "            if (ready_ent != NULL && ready_idx >= 0)\n            {\n                ent = ready_ent;\n                skip = bounds.lines[ready_idx].skip;\n"
        "                g_pp.cur_matched_lines = (uint32_t)(ready_idx + 1);\n"
        "            }",
        "pooled matched_lines",
    )
    t = must_replace(
        t,
        "                            if (wf_pre_bloom_has(touched, hoists[hi].hash, hoists[hi].len))\n"
        "                            {\n"
        "                                wf_pre_bloom_add(pool->hdr_tested_bloom, hoists[hi].hash, hoists[hi].len);\n"
        "                                hoist_ok = false;\n"
        "                            }",
        "                            if (wf_pre_bloom_has(touched, hoists[hi].hash, hoists[hi].len))\n"
        "                            {\n"
        "                                if (g_pp.cur_hoist_failed_name[0] == '\\0')\n"
        "                                {\n"
        "                                    const uint32_t _cl = hoists[hi].len < 120u ? hoists[hi].len : 120u;\n"
        "                                    memcpy(g_pp.cur_hoist_failed_name, eng->src + hoists[hi].off, _cl);\n"
        "                                    g_pp.cur_hoist_failed_name[_cl] = '\\0';\n"
        "                                }\n"
        "                                wf_pre_bloom_add(pool->hdr_tested_bloom, hoists[hi].hash, hoists[hi].len);\n"
        "                                hoist_ok = false;\n"
        "                            }",
        "pooled hoist fail name",
    )
    t = must_replace(
        t,
        "                    for (uint32_t hi = 0u; hi < hoist_cnt; hi += 1u)\n"
        "                    {\n"
        "                        wf_register_define_empty(eng, eng->src + hoists[hi].off, hoists[hi].len);\n"
        "                    }\n"
        "                    eng->pre_skip = skip;\n"
        "                    ent->hits += 1u;\n"
        "                    pool->restored += 1u;\n"
        "                    action = ent->block_len < blen ? \"prefix\" : \"restored\";",
        "                    g_pp.cur_cap_live = (!did_restore) ? false : (cap_ent != NULL && ent == cap_ent);\n"
        "                    for (uint32_t hi = 0u; hi < hoist_cnt; hi += 1u)\n"
        "                    {\n"
        "                        wf_register_define_empty(eng, eng->src + hoists[hi].off, hoists[hi].len);\n"
        "                    }\n"
        "                    probe_p_note_post_pre_hwms(eng, hoist_cnt);\n"
        "                    g_pp_first_mac_mut_line_raw = 0u; g_pp_first_pmut_line_raw = 0u; g_pp_first_pmut_bit_raw = 0u;\n"
        "                    eng->pre_skip = skip;\n"
        "                    ent->hits += 1u;\n"
        "                    pool->restored += 1u;\n"
        "                    action = ent->block_len < blen ? \"prefix\" : \"restored\";",
        "pooled post_pre_hwms",
    )
    t = must_replace(
        t,
        "        if (eng->pre_trace)\n        {\n            fprintf(stderr, \"preamble: %s %s entry=%d state=%u\\n\"",
        "        g_pp.cur_action = action;\n"
        "        g_pp.cur_ent_id = (ent != NULL) ? (int32_t)(ent - pool->entries) : -1;\n"
        "        g_pp.cur_did_restore = did_restore;\n"
        "        g_pp.cur_hoist_ok = (strcmp(action, \"hoist-touched\") != 0);\n"
        "        if (g_pp.enabled && !g_pp.pmu_only) { uint32_t _ho[BUSTER_WF_PRE_MAX_HOIST], _hl[BUSTER_WF_PRE_MAX_HOIST]; for (uint32_t _i = 0u; _i < hoist_cnt; _i += 1u) { _ho[_i] = hoists[_i].off; _hl[_i] = hoists[_i].len; } probe_p_scan_leading_dirs(eng->src, eng->src_len, path, _ho, _hl, hoist_cnt); }\n"
        "        if (eng->pre_trace)\n        {\n            fprintf(stderr, \"preamble: %s %s entry=%d state=%u\\n\"",
        "pooled record action + scan_leading_dirs",
    )
    t = must_replace(
        t,
        "        eng->pre_mac_dirty = true;\n    }\n    if (ok)\n    {\n        ok = wf_compile_memory(eng, timed);\n    }",
        "        eng->pre_mac_dirty = true;\n"
        "        g_pp.cur_action = \"pool-off\";\n"
        "        if (g_pp.enabled && !g_pp.pmu_only) probe_p_scan_leading_dirs(eng->src, eng->src_len, path, NULL, NULL, 0u);\n"
        "    }\n    if (ok)\n    {\n"
        "        const uint64_t _pp_cm0 = (g_pp.enabled && !g_pp.pmu_only) ? probe_p_cycles() : 0u;\n"
        "        ok = wf_compile_memory(eng, timed);\n"
        "        if (g_pp.enabled && !g_pp.pmu_only) g_pp.cyc_compile = probe_p_cycles() - _pp_cm0;\n"
        "    }",
        "pooled compile_memory timing",
    )
    wf_c.write_text(t)

    # 4. Patch wf_cc.c: init, per-unit reset/logging, finish
    wf_cc = dst_src / "tools/wavefront/wf_cc.c"
    t = wf_cc.read_text()
    t = must_replace(
        t,
        '    cli->tool = "buster-wf-cc";',
        '    probe_p_init();\n    cli->tool = "buster-wf-cc";',
        "wf_cc init",
    )
    t = must_replace(
        t,
        "                for (uint32_t fi = 0u; fi < in_count; fi += 1u)\n                {\n                    if (fi != 0u)\n                    {\n                        wf_engine_reset_warm(&eng);\n                    }",
        "                for (uint32_t fi = 0u; fi < in_count; fi += 1u)\n                {\n"
        "                    g_pp.cur_unit_idx = fi;\n"
        "                    g_pp.tsc_unit_start = (g_pp.enabled && !g_pp.pmu_only) ? probe_p_rdtscp() : 0u;\n"
        "                    memset(g_pp.stg_cyc, 0, sizeof(g_pp.stg_cyc));\n"
        "                    g_pp.hdr_fe_cyc = 0u; g_pp.cur_full_hdr_end = 0u;\n"
        "                    g_pp.rst_total = 0u; g_pp.rst_mac_scatter = 0u; g_pp.rst_bitsets = 0u; g_pp.rst_members = 0u;\n"
        "                    g_pp.rst_dirty_lists = 0u; g_pp.rst_sections = 0u; g_pp.rst_proto_arr_hdr = 0u; g_pp.rst_predef_snap = 0u;\n"
        "                    g_pp.cyc_scan = 0u; g_pp.cyc_cap_chain_restore = 0u; g_pp.cyc_cap_compile = 0u; g_pp.cyc_cap_pack = 0u;\n"
        "                    g_pp.cyc_restore = 0u; g_pp.cyc_compile = 0u; g_pp.cyc_write_elf = 0u;\n"
        "                    g_pp.cur_prev_ent_id = -1; g_pp.cur_ent_id = -1; g_pp.cur_same_ent = false; g_pp.cur_pre_mac_clean = false;\n"
        "                    g_pp.cur_pmut = 0u; g_pp.cur_cap_live = false; g_pp.cur_did_restore = false; g_pp.cur_did_capture = false;\n"
        "                    g_pp.cur_did_capture_refused = false; g_pp.cur_refusal_reason = \"-\"; g_pp.cur_did_chain = false;\n"
        "                    g_pp.cur_chain_parent_id = -1; g_pp.cur_scan_blen = 0u; g_pp.cur_scan_lines = 0u; g_pp.cur_matched_lines = 0u;\n"
        "                    g_pp.cur_hoist_cnt = 0u; g_pp.cur_hoist_ok = true; g_pp.cur_quoted = false; g_pp.cur_action = \"-\";\n"
        "                    g_pp.cur_scan_stop = \"-\"; g_pp.cur_hoist_failed_name[0] = '\\0';\n"
        "                    g_pp.last_prev_lines = 0u; g_pp.last_cur_lines = 0u; g_pp.last_cp_lines = 0u; g_pp.last_cp_bytes = 0u; g_pp.last_lca_ready_id = -1;\n"
        "                    if (fi != 0u)\n                    {\n"
        "                        g_pp.in_main_reset = true;\n"
        "                        wf_engine_reset_warm(&eng);\n"
        "                        g_pp.in_main_reset = false;\n"
        "                    }",
        "wf_cc unit start + reset",
    )
    t = must_replace(
        t,
        "                    if (!built || !wf_write_elf_file(&eng, dst_o) || (cli->dep_write && !wf_cli_write_depfile(cli, &eng, in_files[fi], dst_o)))",
        "                    const uint64_t _pp_we0 = (g_pp.enabled && !g_pp.pmu_only) ? probe_p_cycles() : 0u;\n"
        "                    const bool _pp_wrote = built && wf_write_elf_file(&eng, dst_o);\n"
        "                    if (g_pp.enabled && !g_pp.pmu_only) g_pp.cyc_write_elf = probe_p_cycles() - _pp_we0;\n"
        "                    if (!_pp_wrote || (cli->dep_write && !wf_cli_write_depfile(cli, &eng, in_files[fi], dst_o)))",
        "wf_cc write_elf timing",
    )
    t = must_replace(
        t,
        "                        done = true;\n                        break;\n                    }\n                }",
        "                        done = true;\n                        break;\n                    }\n"
        "                    if (g_pp.enabled && !g_pp.pmu_only && g_pp.f_units != NULL)\n"
        "                    {\n"
        "                        const uint64_t _tsc_u = probe_p_rdtscp() - g_pp.tsc_unit_start;\n"
        "                        const uint32_t _trail = (g_pp.cur_scan_lines >= g_pp.cur_matched_lines) ? (g_pp.cur_scan_lines - g_pp.cur_matched_lines) : 0u;\n"
        "                        fprintf(g_pp.f_units, \"%u\\t%s\\t%llu\\t%s\\t%d\\t%d\\t%u\\t%u\\t0x%x\\t%u\\t%u\\t%u\\t%u\\t%s\\t%u\\t%d\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%s\\t%u\\t%u\\t%u\\t%u\\t%u\\t%u\\t%llu\\t%u\\t%u\\t%u\\t%u\\t%d\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\t%llu\\n\",\n"
        "                                fi, in_files[fi], (unsigned long long)eng.src_len, g_pp.cur_action,\n"
        "                                (int)g_pp.cur_ent_id, (int)g_pp.cur_prev_ent_id, g_pp.cur_same_ent ? 1u : 0u,\n"
        "                                g_pp.cur_pre_mac_clean ? 1u : 0u, g_pp.cur_pmut, g_pp.cur_cap_live ? 1u : 0u,\n"
        "                                g_pp.cur_did_restore ? 1u : 0u, g_pp.cur_did_capture ? 1u : 0u,\n"
        "                                g_pp.cur_did_capture_refused ? 1u : 0u, g_pp.cur_refusal_reason,\n"
        "                                g_pp.cur_did_chain ? 1u : 0u, (int)g_pp.cur_chain_parent_id,\n"
        "                                g_pp.cur_scan_blen, g_pp.cur_scan_lines, g_pp.cur_matched_lines, _trail,\n"
        "                                g_pp.cur_quoted ? 1u : 0u, g_pp.cur_hoist_cnt, g_pp.cur_hoist_ok ? 1u : 0u, g_pp.cur_scan_stop,\n"
        "                                g_pp.raw_n_dirs, g_pp.raw_n_includes, g_pp.raw_n_lead_def_empty, g_pp.raw_n_lead_def_val,\n"
        "                                g_pp.raw_n_lead_def_complex, g_pp.raw_n_lead_other_pp, (unsigned long long)g_pp.cur_full_hdr_end,\n"
        "                                g_pp.last_prev_lines, g_pp.last_cur_lines, g_pp.last_cp_lines, g_pp.last_cp_bytes, (int)g_pp.last_lca_ready_id,\n"
        "                                (unsigned long long)g_pp.rst_total, (unsigned long long)g_pp.rst_mac_scatter, (unsigned long long)g_pp.rst_bitsets,\n"
        "                                (unsigned long long)g_pp.rst_members, (unsigned long long)g_pp.rst_dirty_lists, (unsigned long long)g_pp.rst_sections,\n"
        "                                (unsigned long long)g_pp.rst_proto_arr_hdr, (unsigned long long)g_pp.rst_predef_snap,\n"
        "                                (unsigned long long)g_pp.cyc_scan, (unsigned long long)g_pp.cyc_cap_chain_restore,\n"
        "                                (unsigned long long)g_pp.cyc_cap_compile, (unsigned long long)g_pp.cyc_cap_pack,\n"
        "                                (unsigned long long)g_pp.cyc_restore, (unsigned long long)g_pp.cyc_compile, (unsigned long long)g_pp.cyc_write_elf,\n"
        "                                (unsigned long long)g_pp.stg_cyc[0], (unsigned long long)g_pp.stg_cyc[1], (unsigned long long)g_pp.stg_cyc[2],\n"
        "                                (unsigned long long)g_pp.stg_cyc[3], (unsigned long long)g_pp.stg_cyc[4], (unsigned long long)g_pp.stg_cyc[5],\n"
        "                                (unsigned long long)g_pp.stg_cyc[6], (unsigned long long)g_pp.stg_cyc[7], (unsigned long long)g_pp.stg_cyc[8],\n"
        "                                (unsigned long long)g_pp.hdr_fe_cyc, (unsigned long long)_tsc_u);\n"
        "                    }\n"
        "                }",
        "wf_cc unit end log",
    )
    t = must_replace(
        t,
        "                    _exit(0);\n                }",
        "                    probe_p_finish();\n                    _exit(0);\n                }",
        "wf_cc finish",
    )
    wf_cc.write_text(t)
    print("OK: patched probe-preamble cleanly into", dst_src)


if __name__ == "__main__":
    main()
