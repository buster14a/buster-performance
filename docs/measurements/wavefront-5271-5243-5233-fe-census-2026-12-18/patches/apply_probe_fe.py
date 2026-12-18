#!/usr/bin/env python3
"""Apply read-only front-end census probe (#5271, #5243, #5233) to a disposable src-probe tree."""
import os
import sys

def replace_once(path, old, new):
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    cnt = text.count(old)
    if cnt != 1:
        raise RuntimeError(f"{path}: expected 1 match, got {cnt} for:\n{old[:200]}")
    text = text.replace(old, new, 1)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)

def main():
    if len(sys.argv) != 2:
        sys.exit("usage: apply_probe_fe.py <src_probe_root>")
    root = sys.argv[1]
    base_h = os.path.join(root, "src/buster/compiler/c_wavefront_base.h")
    lex_c = os.path.join(root, "src/buster/compiler/c_wavefront_lex.c")
    intern_c = os.path.join(root, "src/buster/compiler/c_wavefront_intern.c")
    pp_c = os.path.join(root, "src/buster/compiler/c_wavefront_pp.c")
    wf_cc = os.path.join(root, "tools/wavefront/wf_cc.c")

    # 1. Include probe_fe.h in c_wavefront_base.h and hook wf_census_mac_stop
    replace_once(
        base_h,
        "static inline void wf_census_mac_stop(WfEngine* eng, uint32_t plan_kind, uint32_t toks_out)\n{",
        '#include "probe_fe.h"\n\nstatic inline void wf_census_mac_stop(WfEngine* eng, uint32_t plan_kind, uint32_t toks_out)\n{\n'
        "    if (eng->batch_ident_persist && eng->has_macros && plan_kind != WF_CMAC_HDR_REPLAY)\n"
        "    {\n"
        "        wf_fe_probe.mm_pp_expanded_top += 1u;\n"
        "    }"
    )

    # 2. Hook wf_handle_directive in c_wavefront_lex.c (#5271)
    replace_once(
        lex_c,
        "    const uint8_t* const src = eng->src;\n    bool running = true;\n    while (running)\n    {",
        "    const uint8_t* const src = eng->src;\n    wf_fe_note_dir_enter();\n    bool running = true;\n    while (running)\n    {\n        wf_fe_note_dir_iter();"
    )
    replace_once(
        lex_c,
        "                        if (eng->pp_if_depth > 0u)\n                        {\n                            eng->pp_if_depth -= 1u;\n                        }\n                        handled = true;\n                    }\n                    break;",
        "                        if (eng->pp_if_depth > 0u)\n                        {\n                            eng->pp_if_depth -= 1u;\n                        }\n                        wf_fe_note_dir_other(0u);\n                        handled = true;\n                    }\n                    break;"
    )
    replace_once(
        lex_c,
        "                        pos = wf_warp_inactive_if(eng, after_line, len, false);\n                        handled = true;\n                    }\n                    break;",
        "                        pos = wf_warp_inactive_if(eng, after_line, len, false);\n                        wf_fe_note_dir_other(1u);\n                        handled = true;\n                    }\n                    break;"
    )
    replace_once(
        lex_c,
        "                case (uint16_t)('d' | ('e' << 8)):\n                    if (__builtin_expect(memcmp(src + hp + 2u, \"fine\", 4u) == 0 && (src[hp + 6u] == ' ' || src[hp + 6u] == '\\t'), 1))\n                    {\n                        if (eng->tile->count > eng->lex_start_count)\n                        {\n                            eng->lex_stopped_at_dir = true;\n                            stop_lex = true;\n                            handled = true;\n                        }",
        "                case (uint16_t)('d' | ('e' << 8)):\n                    if (__builtin_expect(memcmp(src + hp + 2u, \"fine\", 4u) == 0 && (src[hp + 6u] == ' ' || src[hp + 6u] == '\\t'), 1))\n                    {\n                        if (eng->tile->count > eng->lex_start_count)\n                        {\n                            wf_fe_note_def_stop_lex();\n                            eng->lex_stopped_at_dir = true;\n                            stop_lex = true;\n                            handled = true;\n                        }"
    )
    replace_once(
        lex_c,
        "                                    if (nlen == nl_off)\n                                    {\n                                        wf_register_define_empty(eng, src + q, nlen);",
        "                                    if (nlen == nl_off)\n                                    {\n                                        wf_fe_note_def_exec(src, eng->tile->count, 0u);\n                                        wf_register_define_empty(eng, src + q, nlen);"
    )
    replace_once(
        lex_c,
        "                                        if (vp_off >= nl_off || (src[q + vp_off] == '/' && wf_tail_mask_ws_or_cmt(src + q, v, m_ws, m_sl, vp_off, nl_off)))\n                                        {\n                                            wf_register_define_empty(eng, src + q, nlen);",
        "                                        if (vp_off >= nl_off || (src[q + vp_off] == '/' && wf_tail_mask_ws_or_cmt(src + q, v, m_ws, m_sl, vp_off, nl_off)))\n                                        {\n                                            wf_fe_note_def_exec(src, eng->tile->count, 0u);\n                                            wf_register_define_empty(eng, src + q, nlen);"
    )
    replace_once(
        lex_c,
        "                                                if (fast_ok)\n                                                {\n                                                    wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);",
        "                                                if (fast_ok)\n                                                {\n                                                    wf_fe_note_def_exec(src, eng->tile->count, 1u);\n                                                    wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);"
    )
    replace_once(
        lex_c,
        "                                    if (!handled && __builtin_expect(line_ok, 1))\n                                    {\n                                        wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);",
        "                                    if (!handled && __builtin_expect(line_ok, 1))\n                                    {\n                                        wf_fe_note_def_exec(src, eng->tile->count, 2u);\n                                        wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);"
    )
    replace_once(
        lex_c,
        "                                            if (fast_ok)\n                                            {\n                                                wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);",
        "                                            if (fast_ok)\n                                            {\n                                                wf_fe_note_def_exec(src, eng->tile->count, 3u);\n                                                wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);"
    )
    replace_once(
        lex_c,
        "                                if (!handled)\n                                {\n                                    wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);",
        "                                if (!handled)\n                                {\n                                    wf_fe_note_def_exec(src, eng->tile->count, 4u);\n                                    wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);"
    )
    replace_once(
        lex_c,
        "                            if (!handled)\n                            {\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 1u);",
        "                            if (!handled)\n                            {\n                                wf_fe_note_def_exec(src, eng->tile->count, 5u);\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 1u);"
    )
    replace_once(
        lex_c,
        "                                        handled = true;\n                                    }\n                                }\n                            }\n                            if (!handled)\n                            {\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 2u + is_ndef);\n                                stop_lex = eng->lex_stopped_at_dir || eng->failed;\n                                handled = true;\n                            }",
        "                                        wf_fe_note_dir_other(2u);\n                                        handled = true;\n                                    }\n                                }\n                            }\n                            if (!handled)\n                            {\n                                wf_fe_note_dir_other(2u);\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 2u + is_ndef);\n                                stop_lex = eng->lex_stopped_at_dir || eng->failed;\n                                handled = true;\n                            }"
    )
    replace_once(
        lex_c,
        "                                stop_lex = eng->lex_stopped_at_dir; // an #elif in the skip can stop the lex (#5317)\n                            }\n                        }\n                        handled = true;\n                    }\n                    break;",
        "                                stop_lex = eng->lex_stopped_at_dir; // an #elif in the skip can stop the lex (#5317)\n                            }\n                        }\n                        wf_fe_note_dir_other(3u);\n                        handled = true;\n                    }\n                    break;"
    )
    replace_once(
        lex_c,
        "                                        wf_unregister_define(eng, src + q, nlen);\n                                        pos = q + nl_off + 1u;\n                                        handled = true;",
        "                                        wf_unregister_define(eng, src + q, nlen);\n                                        wf_fe_note_dir_other(4u);\n                                        pos = q + nl_off + 1u;\n                                        handled = true;"
    )
    replace_once(
        lex_c,
        "        if (!handled)\n        {\n            pos = wf_handle_directive_slow_cold(eng, pos, 0u, 0u, 0u);\n            stop_lex = eng->lex_stopped_at_dir || eng->failed;\n        }",
        "        if (!handled)\n        {\n            wf_fe_note_dir_other(5u);\n            pos = wf_handle_directive_slow_cold(eng, pos, 0u, 0u, 0u);\n            stop_lex = eng->lex_stopped_at_dir || eng->failed;\n        }"
    )
    replace_once(
        lex_c,
        "        else\n        {\n            running = src[pos] == '#';\n        }\n    }\n    return pos;\n}",
        "        else\n        {\n            running = src[pos] == '#';\n        }\n    }\n    wf_fe_note_dir_exit();\n    return pos;\n}"
    )

    # 3. Hook wf_intern_l2 probe depth (#5233 C1)
    replace_once(
        intern_c,
        "    uint32_t set_idx = hash & BUSTER_WF_L2_MASK;\n    uint32_t found_id = 0u;\n\n    for (uint32_t probe = 0u; probe < BUSTER_WF_L2_SETS && found_id == 0u; probe += 1u)",
        "    uint32_t set_idx = hash & BUSTER_WF_L2_MASK;\n    uint32_t found_id = 0u;\n    uint32_t pr_probes = 0u;\n    bool pr_found = false;\n\n    for (uint32_t probe = 0u; probe < BUSTER_WF_L2_SETS && found_id == 0u; probe += 1u)\n    {\n        pr_probes = probe + 1u;"
    )
    replace_once(
        intern_c,
        "    for (uint32_t probe = 0u; probe < BUSTER_WF_L2_SETS && found_id == 0u; probe += 1u)\n    {\n        pr_probes = probe + 1u;\n    {\n        WfL2Set* const set = l2_base + set_idx;",
        "    for (uint32_t probe = 0u; probe < BUSTER_WF_L2_SETS && found_id == 0u; probe += 1u)\n    {\n        pr_probes = probe + 1u;\n        WfL2Set* const set = l2_base + set_idx;"
    )
    replace_once(
        intern_c,
        "    for (uint32_t probe = 0u; probe < BUSTER_WF_L2_SETS && found_id == 0u; probe += 1u)\n    {\n        pr_probes = probe + 1u;\n        WfL2Set* const set = l2_base + set_idx;\n        const __m256i h8 = _mm256_load_si256((const __m256i*)set->hash);\n        uint32_t eq = (uint32_t)_mm256_cmpeq_epi32_mask(h8, vhash);\n        while (eq != 0u)\n        {\n            const uint32_t w = (uint32_t)__builtin_ctz(eq);\n            eq &= eq - 1u;\n            const uint32_t il = set->id_len[w];\n            const uint32_t cid = il & 0xfffffu;\n            const uint32_t clen = il >> 20;\n            if (clen == len || (__builtin_expect(len >= 4095u, 0) && clen == 4095u && eng->ident_str_len[cid] == len))\n            {\n                if (wf_eq_bytes(wf_ident_ptr(eng, cid), p, len))\n                {\n                    found_id = cid;\n                    break;\n                }",
        "    for (uint32_t probe = 0u; probe < BUSTER_WF_L2_SETS && found_id == 0u; probe += 1u)\n    {\n        pr_probes = probe + 1u;\n        WfL2Set* const set = l2_base + set_idx;\n        const __m256i h8 = _mm256_load_si256((const __m256i*)set->hash);\n        uint32_t eq = (uint32_t)_mm256_cmpeq_epi32_mask(h8, vhash);\n        while (eq != 0u)\n        {\n            const uint32_t w = (uint32_t)__builtin_ctz(eq);\n            eq &= eq - 1u;\n            const uint32_t il = set->id_len[w];\n            const uint32_t cid = il & 0xfffffu;\n            const uint32_t clen = il >> 20;\n            if (clen == len || (__builtin_expect(len >= 4095u, 0) && clen == 4095u && eng->ident_str_len[cid] == len))\n            {\n                if (wf_eq_bytes(wf_ident_ptr(eng, cid), p, len))\n                {\n                    found_id = cid;\n                    pr_found = true;\n                    break;\n                }"
    )
    replace_once(
        intern_c,
        "    if (!done)\n    {\n        if (__builtin_expect(found_id == 0u, 0))",
        "    wf_fe_note_l2_probe(pr_probes, pr_found);\n    if (!done)\n    {\n        if (__builtin_expect(found_id == 0u, 0))"
    )

    # 4. Hook wf_register_define & wf_register_define_empty name tier & new/redef (#5271)
    replace_once(
        intern_c,
        "static void wf_register_define(WfEngine* eng, const uint8_t* name, uint32_t name_len, uint8_t val_kind, uint32_t val_data)\n{\n    bool done = false;",
        "static void wf_register_define(WfEngine* eng, const uint8_t* name, uint32_t name_len, uint8_t val_kind, uint32_t val_data)\n{\n    const uint32_t pr_prev_id = eng->ident_count;\n    bool done = false;"
    )
    replace_once(
        intern_c,
        "    if (id >= 1u && id < BUSTER_WF_MAX_IDENTS)\n    {\n        uint32_t mid = eng->macro_of_ident[id];\n        if (mid == 0u)\n        {\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                (void)wf_grow_macro_tables_cold(eng, eng->macro_count + 2u);\n            }\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                wf_fail_cold(eng, \"macro table capacity exceeded\");\n                done = true;\n            }\n            else\n            {\n                mid = eng->macro_count + 1u;\n                eng->macro_count = mid;\n                eng->macro_of_ident[id] = (uint16_t)mid;\n                eng->macro_ident_id[mid] = id;\n            }\n        }\n        if (!done)\n        {\n            const bool always_plain =",
        "    if (id >= 1u && id < BUSTER_WF_MAX_IDENTS)\n    {\n        uint32_t mid = eng->macro_of_ident[id];\n        wf_fe_note_def_reg(name_len, mid == 0u, id > pr_prev_id);\n        if (mid == 0u)\n        {\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                (void)wf_grow_macro_tables_cold(eng, eng->macro_count + 2u);\n            }\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                wf_fail_cold(eng, \"macro table capacity exceeded\");\n                done = true;\n            }\n            else\n            {\n                mid = eng->macro_count + 1u;\n                eng->macro_count = mid;\n                eng->macro_of_ident[id] = (uint16_t)mid;\n                eng->macro_ident_id[mid] = id;\n            }\n        }\n        if (!done)\n        {\n            const bool always_plain ="
    )
    replace_once(
        intern_c,
        "static void wf_register_define_empty(WfEngine* eng, const uint8_t* name, uint32_t name_len)\n{\n    bool done = false;",
        "static void wf_register_define_empty(WfEngine* eng, const uint8_t* name, uint32_t name_len)\n{\n    const uint32_t pr_prev_id = eng->ident_count;\n    bool done = false;"
    )
    replace_once(
        intern_c,
        "    if (id >= 1u && id < BUSTER_WF_MAX_IDENTS)\n    {\n        uint32_t mid = eng->macro_of_ident[id];\n        if (mid == 0u)\n        {\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                (void)wf_grow_macro_tables_cold(eng, eng->macro_count + 2u);\n            }\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                wf_fail_cold(eng, \"macro table capacity exceeded\");\n                done = true;\n            }\n            else\n            {\n                mid = eng->macro_count + 1u;\n                eng->macro_count = mid;\n                eng->macro_of_ident[id] = (uint16_t)mid;\n                eng->macro_ident_id[mid] = id;\n            }\n        }\n        if (!done)\n        {\n            eng->macros[mid] = (WfMacro){\n                .ident_id = id,\n                .mac_kind = WF_MAC_EMPTY,",
        "    if (id >= 1u && id < BUSTER_WF_MAX_IDENTS)\n    {\n        uint32_t mid = eng->macro_of_ident[id];\n        wf_fe_note_def_reg(name_len, mid == 0u, id > pr_prev_id);\n        if (mid == 0u)\n        {\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                (void)wf_grow_macro_tables_cold(eng, eng->macro_count + 2u);\n            }\n            if (__builtin_expect(eng->macro_count + 1u >= eng->macro_cap, 0))\n            {\n                wf_fail_cold(eng, \"macro table capacity exceeded\");\n                done = true;\n            }\n            else\n            {\n                mid = eng->macro_count + 1u;\n                eng->macro_count = mid;\n                eng->macro_of_ident[id] = (uint16_t)mid;\n                eng->macro_ident_id[mid] = id;\n            }\n        }\n        if (!done)\n        {\n            eng->macros[mid] = (WfMacro){\n                .ident_id = id,\n                .mac_kind = WF_MAC_EMPTY,"
    )
    replace_once(
        pp_c,
        "        if (id != 0u && id < BUSTER_WF_MAX_IDENTS)\n        {\n            const bool is_new_ident = (id > prev_id_cnt);",
        "        if (id != 0u && id < BUSTER_WF_MAX_IDENTS)\n        {\n            const bool is_new_ident = (id > prev_id_cnt);\n            wf_fe_note_def_reg(name_len, eng->macro_of_ident[id] == 0u, is_new_ident);"
    )

    # 5. Hook wf_intern_batch_t1s_4w (#5243)
    replace_once(
        intern_c,
        "    const uint16_t* p = idxs;\n    const uint16_t* const pe = idxs + count;\n#pragma clang loop vectorize(disable) unroll(disable)\n    for (; p < pe; p += 1u)\n    {\n        const uint32_t idx = *p;\n        const uint32_t o = datas[idx];\n        const uint64_t k = wf_load_key8_src(src + o, lens[idx]);\n        const uint32_t sidx = (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> rsh);\n        const WfT1Set8* const st = t1s_sets + sidx;\n        const __mmask8 m = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k),\n                                                   _mm256_set1_epi64x((long long)k));\n        if (__builtin_expect(m != 0u, 1))\n        {\n            const __m256i vdk = _mm256_maskz_compress_epi64(m, _mm256_load_si256((const __m256i*)st->dk));\n            const uint64_t dk = (uint64_t)_mm_cvtsi128_si64(_mm256_castsi256_si128(vdk));\n            datas[idx] = (uint32_t)dk;\n            kinds[idx] = (uint8_t)(dk >> 32);\n        }\n        else\n        {\n            wf_intern_t1s_miss_ctx(&ctx, idx, o, k, sidx);\n            t1s_sets = ctx.eng->t1s_sets;\n            rsh = 64u - ctx.eng->t1s_shift;\n        }\n    }\n    ctx.eng->stats.l1_hits += (ctx.count - ctx.total_misses);",
        """    wf_fe_probe.t1s_calls += 1u;
    wf_fe_probe.t1s_total_idents += count;
    {
        uint32_t cb = 3u;
        if (count < 4u) { cb = 0u; }
        else if (count < 8u) { cb = 1u; }
        else if (count < 16u) { cb = 2u; }
        wf_fe_probe.t1s_cnt_calls[cb] += 1u;
        wf_fe_probe.t1s_cnt_idents[cb] += count;
        if (count > wf_fe_probe.t1s_cnt_max) { wf_fe_probe.t1s_cnt_max = count; }
        wf_fe_probe.t1s_rem4_idents += (count & 3u);
        wf_fe_probe.t1s_rem8_idents += (count & 7u);
    }
    uint32_t pr_pos = 0u;
    uint32_t pr_m4 = 0u;
    uint32_t pr_m8 = 0u;
    const uint16_t* p = idxs;
    const uint16_t* const pe = idxs + count;
#pragma clang loop vectorize(disable) unroll(disable)
    for (; p < pe; p += 1u)
    {
        const uint32_t idx = *p;
        const uint32_t o = datas[idx];
        const uint64_t k = wf_load_key8_src(src + o, lens[idx]);
        const uint32_t sidx = (uint32_t)((k * UINT64_C(0x9e3779b97f4a7c15)) >> rsh);
        const WfT1Set8* const st = t1s_sets + sidx;
        const __mmask8 m = _mm256_cmpeq_epi64_mask(_mm256_load_si256((const __m256i*)st->k),
                                                   _mm256_set1_epi64x((long long)k));
        if (__builtin_expect(m != 0u, 1))
        {
            const __m256i vdk = _mm256_maskz_compress_epi64(m, _mm256_load_si256((const __m256i*)st->dk));
            const uint64_t dk = (uint64_t)_mm_cvtsi128_si64(_mm256_castsi256_si128(vdk));
            datas[idx] = (uint32_t)dk;
            kinds[idx] = (uint8_t)(dk >> 32);
        }
        else
        {
            pr_m4 += 1u;
            pr_m8 += 1u;
            wf_intern_t1s_miss_ctx(&ctx, idx, o, k, sidx);
            t1s_sets = ctx.eng->t1s_sets;
            rsh = 64u - ctx.eng->t1s_shift;
        }
        pr_pos += 1u;
        if ((pr_pos & 3u) == 0u)
        {
            wf_fe_probe.t1s_m4_full_groups += 1u;
            wf_fe_probe.t1s_m4_hist[pr_m4] += 1u;
            pr_m4 = 0u;
        }
        if ((pr_pos & 7u) == 0u)
        {
            wf_fe_probe.t1s_m8_full_groups += 1u;
            wf_fe_probe.t1s_m8_hist[pr_m8] += 1u;
            pr_m8 = 0u;
        }
    }
    if ((count & 3u) != 0u)
    {
        wf_fe_probe.t1s_m4_tail_groups += 1u;
        wf_fe_probe.t1s_m4_tail_hist[pr_m4] += 1u;
    }
    if ((count & 7u) != 0u)
    {
        wf_fe_probe.t1s_m8_tail_groups += 1u;
        wf_fe_probe.t1s_m8_tail_hist[pr_m8] += 1u;
    }
    wf_fe_probe.t1s_total_misses += ctx.total_misses;
    ctx.eng->stats.l1_hits += (ctx.count - ctx.total_misses);"""
    )

    # 6. Hook wf_intern_batch_t1l & wf_pp_intern_baked_zmm56 (#5233 C1)
    replace_once(
        intern_c,
        "    for (uint32_t j = 0u; j < nm; j += 1u)\n    {\n        const uint32_t idx = idxs[j];\n        const uint32_t l = lens[idx];\n        const uint32_t o = datas[idx];\n        m_off[j] = o;\n        if (__builtin_expect(l <= 56u, 1))",
        "    wf_fe_probe.t1l_batch_calls += 1u;\n    wf_fe_probe.t1l_batch_lookups += nm;\n    for (uint32_t j = 0u; j < nm; j += 1u)\n    {\n        const uint32_t idx = idxs[j];\n        const uint32_t l = lens[idx];\n        const uint32_t o = datas[idx];\n        m_off[j] = o;\n        if (l <= 56u) { wf_fe_probe.t1l_batch_le56 += 1u; } else { wf_fe_probe.t1l_batch_gt56 += 1u; }\n        if (__builtin_expect(l <= 56u, 1))"
    )
    replace_once(
        intern_c,
        "        const uint32_t miss = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk), vmask56_gen) != 0);\n        l2_j[nl2] = (uint8_t)j;\n        nl2 += miss;\n    }\n\n    eng->stats.l1_hits += (nm - nl2);",
        """        const uint32_t miss = (uint32_t)(_mm512_test_epi64_mask(_mm512_xor_si512(ve, vk), vmask56_gen) != 0);
        if (miss && lens[idx] <= 56u)
        {
            wf_fe_probe.t1l_batch_misses_le56 += 1u;
            if ((el->gen & 0x7fffu) == eng->t1_gen)
            {
                wf_fe_probe.t1l_batch_samegen_coll += 1u;
            }
            for (uint32_t p2 = 0u; p2 < nl2; p2 += 1u)
            {
                const uint32_t pj = l2_j[p2];
                const uint32_t pidx = idxs[pj];
                if (m_hash[pj] == m_hash[j] && lens[pidx] == lens[idx] &&
                    memcmp(src + m_off[pj], src + m_off[j], lens[idx]) == 0)
                {
                    wf_fe_probe.t1l_batch_samebatch_dup += 1u;
                    break;
                }
            }
        }
        l2_j[nl2] = (uint8_t)j;
        nl2 += miss;
    }

    wf_fe_probe.t1l_batch_hits += (nm - nl2);
    wf_fe_probe.t1l_batch_misses += nl2;
    eng->stats.l1_hits += (nm - nl2);"""
    )
    replace_once(
        intern_c,
        "            const uint64_t dk = wf_intern_l2(eng, src + m_off[jq], l, h, 1u);",
        "            wf_fe_probe.l2_caller_tag = 1u;\n            const uint64_t dk = wf_intern_l2(eng, src + m_off[jq], l, h, 1u);\n            wf_fe_probe.l2_caller_tag = 0u;"
    )
    replace_once(
        pp_c,
        "    if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el0), vk_g), vm) == 0, 1))\n    {\n        ret = wf_pp_finish_baked(eng, (uint64_t)el0->data | ((uint64_t)el0->kind << 32));\n    }\n    else\n    {\n        uint8_t padded[64] __attribute__((aligned(64)));\n        _mm512_store_si512((void*)padded, vk);\n        const uint64_t res = wf_intern_l2(eng, padded, len, hash, 1u);",
        "    wf_fe_probe.t1l_pp_calls += 1u;\n    if (__builtin_expect(_mm512_test_epi64_mask(_mm512_xor_si512(_mm512_load_si512((const void*)el0), vk_g), vm) == 0, 1))\n    {\n        wf_fe_probe.t1l_pp_hits += 1u;\n        ret = wf_pp_finish_baked(eng, (uint64_t)el0->data | ((uint64_t)el0->kind << 32));\n    }\n    else\n    {\n        wf_fe_probe.t1l_pp_misses += 1u;\n        uint8_t padded[64] __attribute__((aligned(64)));\n        _mm512_store_si512((void*)padded, vk);\n        wf_fe_probe.l2_caller_tag = 2u;\n        const uint64_t res = wf_intern_l2(eng, padded, len, hash, 1u);\n        wf_fe_probe.l2_caller_tag = 0u;"
    )

    # 7. Hook wf_intern_chunk64, wf_intern_block, wf_parse_ints_batch (#5233 C2)
    replace_once(
        intern_c,
        "        if (e8 - b8 > 32u)\n        {\n            const __m512i v = _mm512_maskz_compress_epi8(k_le8, vi64);",
        "        if (e8 - b8 > 32u)\n        {\n            wf_fe_probe.c64_id8_gt32 += 1u;\n            const __m512i v = _mm512_maskz_compress_epi8(k_le8, vi64);"
    )
    replace_once(
        intern_c,
        "        if (e24 - b24 > 32u)\n        {\n            const __m512i v = _mm512_maskz_compress_epi8(k_id24, vi64);",
        "        if (e24 - b24 > 32u)\n        {\n            wf_fe_probe.c64_id24_gt32 += 1u;\n            const __m512i v = _mm512_maskz_compress_epi8(k_id24, vi64);"
    )
    replace_once(
        intern_c,
        "    const __mmask64 k_i1 = _mm512_mask_cmpeq_epi8_mask(k_int, vl, vident);\n    const __mmask64 k_r1 = _kandn_mask64(k_i1, k_int);\n    *nint1 = wf_emit_idx_zmm32(tile->intern_int1_idxs, *nint1, k_i1, vi64, vbase);\n    if (__builtin_expect(k_r1 != 0u, 0))\n    {\n        const __mmask64 k_i2 = _mm512_mask_cmpeq_epi8_mask(k_r1, vl, vint);\n        const __mmask64 k_r2 = _kandn_mask64(k_i2, k_r1);\n        *nint2 = wf_emit_idx_zmm32(tile->intern_int2_idxs, *nint2, k_i2, vi64, vbase);\n        const __mmask64 k_i3 = _mm512_mask_cmpeq_epi8_mask(k_r2, vl, v3);\n        const __mmask64 k_i4 = _kandn_mask64(k_i3, k_r2);\n        *nint3 = wf_emit_idx_zmm32(tile->intern_int3_idxs, *nint3, k_i3, vi64, vbase);\n        *nint4p = wf_emit_idx_zmm32(tile->intern_int4p_idxs, *nint4p, k_i4, vi64, vbase);\n    }",
        """    wf_fe_probe.c64_chunks_total += 1u;
    if (k_int != 0u) { wf_fe_probe.c64_chunks_any_int += 1u; }
    const __mmask64 k_i1 = _mm512_mask_cmpeq_epi8_mask(k_int, vl, vident);
    const __mmask64 k_r1 = _kandn_mask64(k_i1, k_int);
    if (k_i1 != 0u) { wf_fe_probe.c64_chunks_i1 += 1u; wf_fe_probe.c64_tok_int1 += (uint64_t)__builtin_popcountll((uint64_t)k_i1); }
    *nint1 = wf_emit_idx_zmm32(tile->intern_int1_idxs, *nint1, k_i1, vi64, vbase);
    if (__builtin_expect(k_r1 != 0u, 0))
    {
        wf_fe_probe.c64_chunks_r1 += 1u;
        const __mmask64 k_i2 = _mm512_mask_cmpeq_epi8_mask(k_r1, vl, vint);
        const __mmask64 k_r2 = _kandn_mask64(k_i2, k_r1);
        if (k_i2 != 0u) { wf_fe_probe.c64_chunks_i2 += 1u; wf_fe_probe.c64_tok_int2 += (uint64_t)__builtin_popcountll((uint64_t)k_i2); }
        *nint2 = wf_emit_idx_zmm32(tile->intern_int2_idxs, *nint2, k_i2, vi64, vbase);
        const __mmask64 k_i3 = _mm512_mask_cmpeq_epi8_mask(k_r2, vl, v3);
        const __mmask64 k_i4 = _kandn_mask64(k_i3, k_r2);
        if (k_i3 != 0u) { wf_fe_probe.c64_chunks_i3 += 1u; wf_fe_probe.c64_tok_int3 += (uint64_t)__builtin_popcountll((uint64_t)k_i3); }
        if (k_i4 != 0u) { wf_fe_probe.c64_chunks_i4 += 1u; wf_fe_probe.c64_tok_int4p += (uint64_t)__builtin_popcountll((uint64_t)k_i4); }
        *nint3 = wf_emit_idx_zmm32(tile->intern_int3_idxs, *nint3, k_i3, vi64, vbase);
        *nint4p = wf_emit_idx_zmm32(tile->intern_int4p_idxs, *nint4p, k_i4, vi64, vbase);
    }"""
    )
    replace_once(
        intern_c,
        "            if ((nums | braces | commas) == UINT64_MAX && (i + 64u >= count || kinds[i + 64u] != WF_TOK_DOT) &&\n                wf_intern_decimal_block(eng->src, datas + i, lens + i, nums))\n            {\n                continue;\n            }",
        "            if ((nums | braces | commas) == UINT64_MAX && (i + 64u >= count || kinds[i + 64u] != WF_TOK_DOT) &&\n                wf_intern_decimal_block(eng->src, datas + i, lens + i, nums))\n            {\n                wf_fe_probe.c64_chunks_total += 1u;\n                wf_fe_probe.c64_dec_blk_taken += 1u;\n                wf_fe_probe.c64_dec_blk_ints += (uint64_t)__builtin_popcountll(nums);\n                continue;\n            }"
    )
    replace_once(
        intern_c,
        "static void wf_parse_ints_batch(WfEngine* eng, uint32_t seg_base, uint32_t nint1, uint32_t nint2, uint32_t nint3, uint32_t nint4p)\n{",
        "static void wf_parse_ints_batch(WfEngine* eng, uint32_t seg_base, uint32_t nint1, uint32_t nint2, uint32_t nint3, uint32_t nint4p)\n{\n    wf_fe_probe.ints_batch_calls += 1u;"
    )
    replace_once(
        intern_c,
        "                const uint32_t next_k4 = wf_parse_hex16_burst(src, lens, datas, int4p_idxs, k4, nint4p);\n                if (next_k4 > k4)\n                {\n                    k4 = next_k4;\n                    continue;\n                }",
        "                const uint32_t next_k4 = wf_parse_hex16_burst(src, lens, datas, int4p_idxs, k4, nint4p);\n                if (next_k4 > k4)\n                {\n                    wf_fe_probe.ints_hex16_toks += (next_k4 - k4);\n                    k4 = next_k4;\n                    continue;\n                }"
    )
    replace_once(
        intern_c,
        "            wf_parse_int_slow_ext(eng, tile, seg_base + idx, p, tlen);",
        "            wf_fe_probe.ints_slow_ext_calls += 1u;\n            wf_parse_int_slow_ext(eng, tile, seg_base + idx, p, tlen);"
    )

    # 8. Hook wf_intern_mark_batch_macros_cold & PP non-expansion (#5233 C3)
    replace_once(
        intern_c,
        """    uint32_t i = start_count;
    while (i < count)
    {
        const uint32_t rem = count - i;
        const __mmask64 rm = rem >= 64u ? ~(__mmask64)0 : ((UINT64_C(1) << rem) - 1u);
        const __m512i vk = _mm512_loadu_si512((const void*)(kinds + i));
        uint64_t m = (uint64_t)_mm512_mask_cmpeq_epi8_mask(rm, vk, v_id);
        if (__builtin_expect(kw_mac, 0))
        {
            m |= (uint64_t)_mm512_mask_cmplt_epu8_mask(rm, _mm512_sub_epi8(vk, v_kw0), v_kw_span);
        }
        if (__builtin_expect(m != 0u, 1))
        {
            uint64_t hit64 = 0u;
            uint64_t rem_m = m;
            while (rem_m != 0u)
            {
                const uint32_t b = (uint32_t)__builtin_ctzll(rem_m);
                rem_m &= rem_m - 1u;
                const uint32_t id = datas[i + b];
                hit64 |= ((mac_bits[id >> 6] >> (id & 63u)) & 1u) << b;
            }
            if (__builtin_expect(hit64 != 0u, 0))
            {
                _mm512_storeu_si512((void*)(kinds + i), _mm512_mask_mov_epi8(vk, (__mmask64)hit64, v_mac64));
            }
        }
        i += 64u;
    }""",
        """    wf_fe_probe.mm_calls += 1u;
    if (!eng->has_defines) { wf_fe_probe.mm_calls_no_unit_defines += 1u; }
    if (count > start_count) { wf_fe_probe.mm_toks_scanned += (count - start_count); }
    uint64_t pr_call_marked = 0u;
    uint32_t i = start_count;
    while (i < count)
    {
        wf_fe_probe.mm_chunks64 += 1u;
        const uint32_t rem = count - i;
        const __mmask64 rm = rem >= 64u ? ~(__mmask64)0 : ((UINT64_C(1) << rem) - 1u);
        const __m512i vk = _mm512_loadu_si512((const void*)(kinds + i));
        uint64_t m = (uint64_t)_mm512_mask_cmpeq_epi8_mask(rm, vk, v_id);
        if (__builtin_expect(kw_mac, 0))
        {
            m |= (uint64_t)_mm512_mask_cmplt_epu8_mask(rm, _mm512_sub_epi8(vk, v_kw0), v_kw_span);
        }
        if (__builtin_expect(m != 0u, 1))
        {
            wf_fe_probe.mm_chunks_with_id += 1u;
            wf_fe_probe.mm_id_toks_checked += (uint64_t)__builtin_popcountll(m);
            uint64_t hit64 = 0u;
            uint64_t rem_m = m;
            while (rem_m != 0u)
            {
                const uint32_t b = (uint32_t)__builtin_ctzll(rem_m);
                rem_m &= rem_m - 1u;
                const uint32_t id = datas[i + b];
                hit64 |= ((mac_bits[id >> 6] >> (id & 63u)) & 1u) << b;
            }
            if (__builtin_expect(hit64 != 0u, 0))
            {
                wf_fe_probe.mm_chunks_hit += 1u;
                const uint64_t hcnt = (uint64_t)__builtin_popcountll(hit64);
                wf_fe_probe.mm_toks_marked += hcnt;
                pr_call_marked += hcnt;
                uint64_t hm = hit64;
                while (hm != 0u)
                {
                    const uint32_t b = (uint32_t)__builtin_ctzll(hm);
                    hm &= hm - 1u;
                    const uint32_t id = datas[i + b];
                    const uint32_t mid = eng->macro_of_ident[id];
                    bool is_func = false;
                    if (mid != 0u)
                    {
                        const WfMacro* const mm = &eng->macros[mid];
                        if (mm->mac_kind == WF_MAC_FUNC) { is_func = true; }
                        else if (mm->mac_kind == WF_MAC_LAZY && mm->tok_count > 0u && eng->src != NULL && eng->src[mm->tok_start] == '(') { is_func = true; }
                    }
                    if (!is_func)
                    {
                        wf_fe_probe.mm_marked_obj += 1u;
                    }
                    else if (i + b + 1u < count && kinds[i + b + 1u] == WF_TOK_LPAREN)
                    {
                        wf_fe_probe.mm_marked_func_lparen += 1u;
                    }
                    else
                    {
                        wf_fe_probe.mm_marked_func_nolparen += 1u;
                    }
                }
                _mm512_storeu_si512((void*)(kinds + i), _mm512_mask_mov_epi8(vk, (__mmask64)hit64, v_mac64));
            }
        }
        i += 64u;
    }
    if (pr_call_marked == 0u) { wf_fe_probe.mm_calls_zero_marked += 1u; }"""
    )
    replace_once(
        pp_c,
        "                if (!next_is_mac && ctx->out_n < out_cap)\n                {\n                    const uint32_t on = ctx->out_n;\n                    out_k[on] = wf_pp_base_kind_for_id(mac->ident_id);",
        "                if (!next_is_mac && ctx->out_n < out_cap)\n                {\n                    if (ctx->active_cnt == 0u && eng->batch_ident_persist && eng->has_macros) { wf_fe_probe.mm_pp_not_expanded_func += 1u; }\n                    const uint32_t on = ctx->out_n;\n                    out_k[on] = wf_pp_base_kind_for_id(mac->ident_id);"
    )
    replace_once(
        pp_c,
        "    if (__builtin_expect(mid == 0u, 0))\n    {\n        const uint8_t sk = WF_TOK_IDENT;",
        "    if (__builtin_expect(mid == 0u, 0))\n    {\n        if (eng->batch_ident_persist && eng->has_macros) { wf_fe_probe.mm_pp_not_expanded_other += 1u; }\n        const uint8_t sk = WF_TOK_IDENT;"
    )
    replace_once(
        pp_c,
        "#else\n    (void)n_burst;\n    (void)n_burst_toks;\n    (void)n_single;\n    (void)n_empty;\n#endif\n    return ((uint64_t)out_n << 32) | (uint64_t)in_i;",
        "#else\n    if (eng->batch_ident_persist && eng->has_macros) { wf_fe_probe.mm_pp_expanded_tag7 += (uint64_t)n_burst + (uint64_t)n_single + (uint64_t)n_empty; }\n    (void)n_burst_toks;\n#endif\n    return ((uint64_t)out_n << 32) | (uint64_t)in_i;"
    )

    # 9. Dump probe stats at end of wf_cc.c right before _exit(0)
    replace_once(
        wf_cc,
        "                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    _exit(0);",
        "                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    wf_fe_probe_dump(stderr);\n                    _exit(0);"
    )

    print("apply_probe_fe.py: OK")

if __name__ == "__main__":
    main()
