#!/usr/bin/env python3
"""Apply strictly read-only passive macro-stop taxonomy probe to a disposable copy of buster."""
import pathlib, sys

root = pathlib.Path(sys.argv[1])
probe_h = sys.argv[2]

def patch_file(rel, reps):
    p = root / rel
    txt = p.read_text()
    for name, old, new in reps:
        cnt = txt.count(old)
        if cnt != 1:
            raise RuntimeError(f"{rel}: pattern '{name}' matched {cnt} times (expected 1)")
        txt = txt.replace(old, new, 1)
    p.write_text(txt)
    print(f"Patched {rel} ({len(reps)} sites)")

# 1. c_wavefront.c: include probe_5489.h + unit boundary flush
patch_file("src/buster/compiler/c_wavefront.c", [
    ("include_probe_h",
     '#include <buster/compiler/c_wavefront_lex.c>',
     f'#include "{probe_h}"\n#include <buster/compiler/c_wavefront_lex.c>'),
    ("unit_start_flush",
     'static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);',
     'static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    if (g_p5489.units_compiled > 0u) p5489_flush_unit(eng);\n    g_p5489.units_compiled += 1u;\n    wf_prepare_unit_cold(eng);'),
])

# 2. tools/wavefront/wf_cc.c: dump probe stats before _exit(0)
patch_file("tools/wavefront/wf_cc.c", [
    ("dump_before_exit",
     '                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    _exit(0);',
     '                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    { const char* pout = getenv("BUSTER_WF_PROBE_OUT"); if (pout != NULL && pout[0] != 0) p5489_dump(&eng, pout); }\n                    _exit(0);'),
])

# 3. src/buster/compiler/c_wavefront_pp.c: full passive Part 2 instrumentation
patch_file("src/buster/compiler/c_wavefront_pp.c", [
    # --- Stage boundary tracking for WF_STG_PP ---
    ("raw_enter",
     'static __attribute__((noinline)) uint32_t wf_pp_expand_raw_to_tile(\n    WfEngine* eng, uint8_t* src_k, const uint32_t* src_d, uint32_t src_end,\n    uint32_t src_base, uint32_t start_count, uint32_t out_n, bool is_eof)\n{',
     'static __attribute__((noinline)) uint32_t wf_pp_expand_raw_to_tile(\n    WfEngine* eng, uint8_t* src_k, const uint32_t* src_d, uint32_t src_end,\n    uint32_t src_base, uint32_t start_count, uint32_t out_n, bool is_eof)\n{\n    g_p5489.in_pp_depth += 1u;'),
    ("raw_exit",
     '    if (BUSTER_UNLIKELY(eng->pp_pragma_pending))\n    {\n        out_n = wf_pp_pragma_ops_cold(eng, out_n);\n    }\n    return out_n;\n}',
     '    if (BUSTER_UNLIKELY(eng->pp_pragma_pending))\n    {\n        out_n = wf_pp_pragma_ops_cold(eng, out_n);\n    }\n    g_p5489.in_pp_depth -= 1u;\n    return out_n;\n}'),
    ("tile_enter",
     'static uint32_t wf_pp_expand_tile(WfEngine* eng, uint32_t start_count, bool is_eof)\n{',
     'static uint32_t wf_pp_expand_tile(WfEngine* eng, uint32_t start_count, bool is_eof)\n{\n    g_p5489.in_pp_depth += 1u;'),
    ("tile_exit",
     '    if (BUSTER_UNLIKELY(eng->pp_pragma_pending))\n    {\n        res = wf_pp_pragma_ops_cold(eng, res);\n    }\n    return res;\n}',
     '    if (BUSTER_UNLIKELY(eng->pp_pragma_pending))\n    {\n        res = wf_pp_pragma_ops_cold(eng, res);\n    }\n    g_p5489.in_pp_depth -= 1u;\n    return res;\n}'),

    # --- 2(a): Lazy defines, lazy parses, template compiles, revalidation ---
    ("lazy_def_count",
     '                m.mac_kind = WF_MAC_LAZY;\n                m.tok_start = (uint32_t)after_name;\n                m.tok_count = (uint32_t)raw_len;',
     '                m.mac_kind = WF_MAC_LAZY;\n                m.tok_start = (uint32_t)after_name;\n                m.tok_count = (uint32_t)raw_len;\n                g_p5489.lazy_defined_total += 1u;'),
    ("parse_body_enter",
     '    WfMacro* const slot = &eng->macros[mid];\n    const uint32_t id = slot->ident_id;\n    const uint64_t def_hash = (eng->batch_ident_persist && eng->hdr_pool != NULL && mid < BUSTER_WF_MAX_MACROS)\n                                  ? eng->macro_def_hash[mid]\n                                  : 0u;\n    bool aborted = false;\n    if (def_hash != 0u && wf_pp_batch_pmac_lookup_cold(eng, mid, id, def_hash))\n    {\n        aborted = true;\n    }',
     '    WfMacro* const slot = &eng->macros[mid];\n    const uint32_t id = slot->ident_id;\n    const uint32_t p5489_rl = slot->tok_count;\n    const bool p5489_in_pp = (g_p5489.in_pp_depth > 0u);\n    if (mid > 0u && mid < P5489_MAX_MAC) { p5489_flush_mid(mid); if (mid + 1u > g_p5489.mid_hi) g_p5489.mid_hi = mid + 1u; }\n    g_p5489.lazy_parsed_total += 1u;\n    if (p5489_in_pp) g_p5489.lazy_parsed_in_pp += 1u; else g_p5489.lazy_parsed_in_lex += 1u;\n    const uint64_t def_hash = (eng->batch_ident_persist && eng->hdr_pool != NULL && mid < BUSTER_WF_MAX_MACROS)\n                                  ? eng->macro_def_hash[mid]\n                                  : 0u;\n    bool aborted = false;\n    bool p5489_bhit = false;\n    bool p5489_bs = false;\n    if (def_hash != 0u && wf_pp_batch_pmac_lookup_cold(eng, mid, id, def_hash))\n    {\n        aborted = true;\n        p5489_bhit = true;\n        g_p5489.lazy_parsed_batch_hit += 1u;\n        if (mid > 0u && mid < P5489_MAX_MAC) {\n            g_p5489.mid_flags[mid] = (uint8_t)(1u | (p5489_in_pp ? 2u : 0u) | 4u);\n            g_p5489.mid_kind[mid] = slot->mac_kind;\n            g_p5489.mid_raw_len[mid] = p5489_rl;\n            g_p5489.mid_ntok[mid] = slot->tok_count;\n        }\n        if (slot->mac_kind < 8u) g_p5489.lazy_kind_cnt[slot->mac_kind] += 1u;\n    }'),
    ("parse_body_bs",
     '    if (!aborted && raw_len > 0u && wf_pp_has_backslash_avx512(work, (uint32_t)raw_len))\n    {',
     '    if (!aborted && raw_len > 0u && wf_pp_has_backslash_avx512(work, (uint32_t)raw_len))\n    {\n        p5489_bs = true;\n        g_p5489.lazy_parsed_has_bs += 1u;'),
    ("parse_body_done",
     '            *slot = m;\n            wf_pp_sync_mac_fast(eng, mid, slot);',
     '            *slot = m;\n            g_p5489.lazy_parsed_raw_bytes += p5489_rl;\n            g_p5489.lazy_parsed_ntok += ntok;\n            if (m.mac_kind < 8u) g_p5489.lazy_kind_cnt[m.mac_kind] += 1u;\n            if (mid > 0u && mid < P5489_MAX_MAC) {\n                g_p5489.mid_flags[mid] = (uint8_t)(1u | (p5489_in_pp ? 2u : 0u) | (p5489_bs ? 128u : 0u));\n                g_p5489.mid_kind[mid] = m.mac_kind;\n                g_p5489.mid_raw_len[mid] = p5489_rl;\n                g_p5489.mid_ntok[mid] = ntok;\n            }\n            (void)p5489_bhit;\n            wf_pp_sync_mac_fast(eng, mid, slot);'),

    # Revalidation churn
    ("reval_enter",
     'static bool wf_pp_plan_revalidate_cold(WfEngine* eng, uint32_t mid, WfMacro* mac, uint32_t mac_gen)\n{\n    bool ok = false;\n    if (mac->cached_mode != 0u && mac->cached_gen != 0u && mid != 0u && mid < BUSTER_WF_MAX_MACROS)\n    {\n        const uint32_t sl = eng->macro_pdep[mid];\n        if (sl != UINT32_MAX)',
     'static bool wf_pp_plan_revalidate_cold(WfEngine* eng, uint32_t mid, WfMacro* mac, uint32_t mac_gen)\n{\n    bool ok = false;\n    g_p5489.tmpl_reval_calls += 1u;\n    if (mac->cached_mode != 0u && mac->cached_gen != 0u && mid != 0u && mid < BUSTER_WF_MAX_MACROS)\n    {\n        const uint32_t sl = eng->macro_pdep[mid];\n        if (sl == UINT32_MAX) g_p5489.tmpl_reval_fail_pdep_max += 1u;\n        if (sl != UINT32_MAX)'),
    ("reval_loop",
     '                for (uint32_t i = 0u; i < n; i += 1u)\n                {\n                    if (vers[deps[i].id] != deps[i].ver)\n                    {\n                        match = false;\n                        break;\n                    }\n                }',
     '                for (uint32_t i = 0u; i < n; i += 1u)\n                {\n                    g_p5489.tmpl_reval_dep_checks += 1u;\n                    if (vers[deps[i].id] != deps[i].ver)\n                    {\n                        g_p5489.tmpl_reval_fail_ver_mismatch += 1u;\n                        match = false;\n                        break;\n                    }\n                }'),
    ("reval_ok",
     '                    wf_pp_set_mac_fast(eng, mid, mac->ident_id, eng->mac_fast[mid]);\n                }\n                ok = true;',
     '                    wf_pp_set_mac_fast(eng, mid, mac->ident_id, eng->mac_fast[mid]);\n                }\n                g_p5489.tmpl_reval_ok += 1u;\n                ok = true;'),

    # Template compile outcomes
    ("compile_tmpl_enter",
     'static __attribute__((noinline)) void wf_pp_compile_tmpl_cold(\n    WfEngine* eng, uint32_t mid, WfMacro* mac, uint32_t mac_gen)\n{\n    wf_pp_sync_mac_fast(eng, mid, mac);',
     'static __attribute__((noinline)) void wf_pp_compile_tmpl_cold(\n    WfEngine* eng, uint32_t mid, WfMacro* mac, uint32_t mac_gen)\n{\n    g_p5489.tmpl_compile_total += 1u;\n    if (g_p5489.in_pp_depth > 0u) g_p5489.tmpl_compile_in_pp += 1u;\n    if (mac->cached_mode != 0u) g_p5489.tmpl_recompile_calls += 1u;\n    if (mid > 0u && mid < P5489_MAX_MAC) { g_p5489.mid_flags[mid] |= 8u; g_p5489.mid_tmpl_cnt[mid] += 1u; }\n    uint8_t p5489_cpath = 0u;\n    wf_pp_sync_mac_fast(eng, mid, mac);'),
    ("compile_tmpl_bhit",
     '    if (use_batch_cache && wf_pp_batch_tmpl_lookup_cold(eng, mid, mac, mac_gen, def_hash))\n    {\n        done = true;\n        cache_hit = true;\n    }',
     '    if (use_batch_cache && wf_pp_batch_tmpl_lookup_cold(eng, mid, mac, mac_gen, def_hash))\n    {\n        done = true;\n        cache_hit = true;\n        p5489_cpath = 1u;\n        g_p5489.tmpl_compile_batch_hit += 1u;\n    }'),
    ("compile_tmpl_oversize",
     '        mac->cached_gen = mac_gen;\n        mac->cached_mode = 8u;\n        done = true;\n    }\n\n    if (!done && (mac->flags & BUSTER_WF_MAC_HAS_PASTE) == 0u && mac->mac_kind != WF_MAC_SINGLE)',
     '        mac->cached_gen = mac_gen;\n        mac->cached_mode = 8u;\n        done = true;\n        p5489_cpath = 2u;\n        g_p5489.tmpl_compile_oversize_cm8 += 1u;\n    }\n\n    if (!done && (mac->flags & BUSTER_WF_MAC_HAS_PASTE) == 0u && mac->mac_kind != WF_MAC_SINGLE)'),
    ("compile_tmpl_xlist",
     '                    mac->cached_gen = mac_gen;\n                    mac->cached_mode = 8u;\n                    done = true;\n                }\n            }\n        }\n    }\n\n    if (!done)\n    {\n        wf_pp_compile_tmpl_complex_cold(eng, mid, mac, mac_gen);\n    }',
     '                    mac->cached_gen = mac_gen;\n                    mac->cached_mode = 8u;\n                    done = true;\n                    p5489_cpath = 3u;\n                    g_p5489.tmpl_compile_xlist_cm8 += 1u;\n                    if (mid > 0u && mid < P5489_MAX_MAC) g_p5489.mid_flags[mid] |= 64u;\n                }\n            }\n        }\n    }\n\n    if (!done)\n    {\n        p5489_cpath = 4u;\n        g_p5489.tmpl_compile_complex += 1u;\n        if (mid > 0u && mid < P5489_MAX_MAC) g_p5489.mid_flags[mid] |= 16u;\n        wf_pp_compile_tmpl_complex_cold(eng, mid, mac, mac_gen);\n    }\n    else if (p5489_cpath == 0u)\n    {\n        g_p5489.tmpl_compile_clean += 1u;\n        if (mid > 0u && mid < P5489_MAX_MAC) g_p5489.mid_flags[mid] |= 32u;\n    }'),

    # --- 2(b): wf_pp_collect_args_soa complete taxonomy ---
    ("ca_enter",
     '    uint32_t ai = start_i;\n    uint32_t argc = 0u;\n    uint32_t dp = 1u;\n    uint16_t mac_mask = 0u;\n    bool closed = false;\n    arg_s[0] = ai;',
     '    uint32_t ai = start_i;\n    uint32_t argc = 0u;\n    uint32_t dp = 1u;\n    uint16_t mac_mask = 0u;\n    bool closed = false;\n    arg_s[0] = ai;\n    g_p5489.ca_calls += 1u;\n    if (src_is_body) g_p5489.ca_from_body += 1u; else g_p5489.ca_from_raw += 1u;\n    if (is_var) g_p5489.ca_variadic += 1u;\n    g_p5489.ca_param_hist[param_count < 8u ? param_count : 8u] += 1u;\n    uint32_t p5489_max_dp = 1u;\n    uint32_t p5489_ev_cnt = 0u;\n    bool p5489_first_chunk = true;\n    bool p5489_took_fast = false;'),
    ("ca_fast_branch",
     '            if (BUSTER_LIKELY(((m_lp | m_id) & before_rp) == 0u))\n            {\n                uint64_t cb = m_cm & before_rp;\n                while (cb != 0u)\n                {',
     '            if (BUSTER_LIKELY(((m_lp | m_id) & before_rp) == 0u))\n            {\n                p5489_took_fast = true;\n                g_p5489.ca_fast_path_taken += 1u;\n                uint64_t cb = m_cm & before_rp;\n                while (cb != 0u)\n                {\n                    g_p5489.ca_fast_cb_iters += 1u;'),
    ("ca_scalar_reason",
     '        uint64_t m_ev = m_lp | m_rp | m_cm | m_id;\n        while (m_ev != 0u)\n        {',
     '        if (p5489_first_chunk) {\n            p5489_first_chunk = false;\n            g_p5489.ca_scalar_path_taken += 1u;\n            if (m_rp == 0u) g_p5489.ca_scalar_reason_gt64 += 1u;\n            else {\n                const uint64_t brp = (UINT64_C(1) << (uint32_t)__builtin_ctzll(m_rp)) - 1u;\n                const bool has_lp = (m_lp & brp) != 0u;\n                const bool has_id = (m_id & brp) != 0u;\n                if (has_lp && has_id) g_p5489.ca_scalar_reason_lp_and_id += 1u;\n                else if (has_lp) g_p5489.ca_scalar_reason_lp_only += 1u;\n                else if (src_is_body) g_p5489.ca_scalar_reason_id_only_body += 1u;\n                else g_p5489.ca_scalar_reason_id_only_raw += 1u;\n            }\n        }\n        uint64_t m_ev = m_lp | m_rp | m_cm | m_id;\n        while (m_ev != 0u)\n        {\n            g_p5489.ca_scalar_ev_iters += 1u;\n            p5489_ev_cnt += 1u;'),
    ("ca_ev_types",
     '            if ((m_lp & bit) != 0u)\n            {\n                dp += 1u;\n            }\n            else if ((m_rp & bit) != 0u)\n            {\n                dp -= 1u;\n                if (dp == 0u)\n                {\n                    ai = pos;\n                    closed = true;\n                    break;\n                }\n            }\n            else if ((m_cm & bit) != 0u)\n            {',
     '            if ((m_lp & bit) != 0u)\n            {\n                dp += 1u;\n                g_p5489.ca_scalar_ev_lp += 1u;\n                if (dp > p5489_max_dp) p5489_max_dp = dp;\n            }\n            else if ((m_rp & bit) != 0u)\n            {\n                dp -= 1u;\n                g_p5489.ca_scalar_ev_rp += 1u;\n                if (dp == 0u)\n                {\n                    ai = pos;\n                    closed = true;\n                    break;\n                }\n            }\n            else if ((m_cm & bit) != 0u)\n            {\n                g_p5489.ca_scalar_ev_cm += 1u;'),
    ("ca_ev_id",
     '            else if (!src_is_body || wf_pp_id_is_macro_bit(eng, src_d[pos]))\n            {\n                if (argc < 16u)\n                {\n                    mac_mask |= (uint16_t)(1u << argc);\n                }\n            }',
     '            else if (!src_is_body || wf_pp_id_is_macro_bit(eng, src_d[pos]))\n            {\n                g_p5489.ca_scalar_ev_id_mac += 1u;\n                if (argc < 16u)\n                {\n                    mac_mask |= (uint16_t)(1u << argc);\n                }\n            }\n            else { g_p5489.ca_scalar_ev_id_nonmac += 1u; }'),
    ("ca_exit",
     '        *out_arg_mac_mask = mac_mask;\n        *out_rparen_i = ai;\n    }\n    return arity_ok;\n}',
     '        *out_arg_mac_mask = mac_mask;\n        *out_rparen_i = ai;\n        const uint32_t span = ai - start_i;\n        g_p5489.ca_span_toks_sum += span;\n        g_p5489.ca_span_hist[p5489_span_bucket(span)] += 1u;\n        const uint32_t narg = (argc == 0u && ai == start_i) ? 0u : (argc + 1u);\n        g_p5489.ca_argc_hist[narg < 8u ? narg : 8u] += 1u;\n        const uint32_t nrec = narg < 16u ? narg : 16u;\n        for (uint32_t k = 0u; k < nrec; k += 1u) {\n            g_p5489.ca_arg_total += 1u;\n            g_p5489.ca_arglen_hist[p5489_arglen_bucket(arg_e[k] - arg_s[k])] += 1u;\n        }\n        g_p5489.ca_maxdp_hist[p5489_max_dp <= 4u ? (p5489_max_dp - 1u) : 4u] += 1u;\n        if (span < 64u) {\n            if (p5489_max_dp == 1u) {\n                if (mac_mask == 0u) { g_p5489.ca_avx_fits64_flat_nomac += 1u; g_p5489.ca_avx_ev_in_fits64_flat_nomac += p5489_ev_cnt; }\n                else { g_p5489.ca_avx_fits64_flat_withmac += 1u; g_p5489.ca_avx_ev_in_fits64_flat_withmac += p5489_ev_cnt; }\n            } else {\n                g_p5489.ca_avx_fits64_nested += 1u; g_p5489.ca_avx_ev_in_fits64_nested += p5489_ev_cnt;\n            }\n        } else {\n            g_p5489.ca_avx_gt64 += 1u; g_p5489.ca_avx_ev_in_gt64 += p5489_ev_cnt;\n        }\n        if (!arity_ok) g_p5489.ca_arity_fail += 1u;\n    }\n    if (!closed) { g_p5489.ca_unclosed += 1u; g_p5489.ca_maxdp_hist[5] += 1u; }\n    (void)p5489_took_fast;\n    return arity_ok;\n}'),

    # --- 2(c): Fast tags 1-6 (for mid use counting), Tag 7, Tag 8, slow_stop, exec_mac_soa, tmpl_slow, paste, str, hs, xlist, stream, spill, defer ---
    ("raw_t23_inwin",
     '                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                m_left &= m_left - 1u;\n                                continue;',
     '                                g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                m_left &= m_left - 1u;\n                                continue;'),
    ("raw_t1_disp",
     '                        case 1u:\n                            wf_census_mac_stop(eng, WF_CMAC_EMPTY, 0u);',
     '                        case 1u:\n                            g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                            wf_census_mac_stop(eng, WF_CMAC_EMPTY, 0u);'),
    ("raw_t23_disp",
     '                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                out_n += 1u;\n                                in_i += 1u;\n                                handled = true;',
     '                                g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                out_n += 1u;\n                                in_i += 1u;\n                                handled = true;'),
    ("raw_t4_disp",
     '                                    wf_census_mac_stop(eng, WF_CMAC_FUNC_EMPTY, 0u);\n                                    in_i = after;\n                                    handled = true;',
     '                                    g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                                    wf_census_mac_stop(eng, WF_CMAC_FUNC_EMPTY, 0u);\n                                    in_i = after;\n                                    handled = true;'),
    ("raw_t5_disp",
     '                                        wf_census_mac_stop(eng, WF_CMAC_FUNC_D1B, fn);\n                                        in_i = after;\n                                        handled = true;',
     '                                        g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                                        wf_census_mac_stop(eng, WF_CMAC_FUNC_D1B, fn);\n                                        in_i = after;\n                                        handled = true;'),
    ("raw_t6_disp",
     '                                    wf_census_mac_stop(eng, WF_CMAC_OBJ_FLAT, fn);\n                                    in_i += 1u;\n                                    handled = true;',
     '                                    g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                                    wf_census_mac_stop(eng, WF_CMAC_OBJ_FLAT, fn);\n                                    in_i += 1u;\n                                    handled = true;'),
    ("raw_t7_disp",
     '                                const uint64_t r7 = wf_pp_tag7_burst_cold(eng, in_i, out_n, mac_id, mf64);\n                                const uint32_t next_i = (uint32_t)r7;\n                                if (next_i != in_i)',
     '                                g_p5489.stop_tag7_calls += 1u;\n                                const uint64_t r7 = wf_pp_tag7_burst_cold(eng, in_i, out_n, mac_id, mf64);\n                                const uint32_t next_i = (uint32_t)r7;\n                                if (next_i == in_i) g_p5489.stop_tag7_fallthrough += 1u;\n                                if (next_i != in_i)'),
    ("raw_t8_disp",
     '                                const uint64_t r8 = wf_pp_tag8_patch_fast(eng, in_i, out_n, mf64);\n                                const uint32_t next_i = (uint32_t)r8;\n                                if (BUSTER_LIKELY(next_i != in_i))',
     '                                g_p5489.stop_tag8_calls += 1u;\n                                const uint64_t r8 = wf_pp_tag8_patch_fast(eng, in_i, out_n, mf64);\n                                const uint32_t next_i = (uint32_t)r8;\n                                if (next_i == in_i) g_p5489.stop_tag8_fallthrough += 1u;\n                                else p5489_note_use(eng->macro_of_ident[mac_id]);\n                                if (BUSTER_LIKELY(next_i != in_i))'),
    ("tile_t2_use",
     '                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                    }\n                    else if (tag == 3u)',
     '                        g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                    }\n                    else if (tag == 3u)'),
    ("tile_t3_use",
     '                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                        }\n                        else\n                        {\n                            detach_pos = pos;',
     '                            g_p5489.stop_tag1_6_total += 1u; p5489_note_use(eng->macro_of_ident[mac_id]);\n                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                        }\n                        else\n                        {\n                            detach_pos = pos;'),

    # Tag 7 internal breakdown
    ("t7_b4_plain",
     '                        n_burst += 4u;\n                        n_burst_toks += 8u;\n                        gap = 0u;\n                        continue;\n                    }\n                    if (mac_m == 0x4444u)',
     '                        g_p5489.stop_tag7_burst4_plain += 4u; for (uint32_t p7i=0;p7i<4;p7i++) p5489_note_use(eng->macro_of_ident[sm_id]);\n                        n_burst += 4u;\n                        n_burst_toks += 8u;\n                        gap = 0u;\n                        continue;\n                    }\n                    if (mac_m == 0x4444u)'),
    ("t7_b4_tag2",
     '                                n_burst += 4u;\n                                n_burst_toks += 8u;\n                                gap = 0u;\n                                continue;\n                            }\n                        }\n                    }\n                    break;',
     '                                g_p5489.stop_tag7_burst4_tag2 += 4u; for (uint32_t p7i=0;p7i<4;p7i++) p5489_note_use(eng->macro_of_ident[sm_id]);\n                                n_burst += 4u;\n                                n_burst_toks += 8u;\n                                gap = 0u;\n                                continue;\n                            }\n                        }\n                    }\n                    break;'),
    ("t7_scalar1",
     '                n_burst += 1u;\n                in_i += 4u;\n                gap = 0u;\n                continue;\n            }\n            if (gap >= 8u || out_n >= out_cap)',
     '                g_p5489.stop_tag7_scalar_1 += 1u; p5489_note_use(eng->macro_of_ident[sm_id]);\n                n_burst += 1u;\n                in_i += 4u;\n                gap = 0u;\n                continue;\n            }\n            if (gap >= 8u || out_n >= out_cap)'),
    ("t7_gap_end",
     '        out_k[out_n] = rk;\n        out_d[out_n] = src_d[in_i];\n        out_n += 1u;\n        in_i += 1u;\n        gap += 1u;\n    }\n#if BUSTER_WF_ENABLE_TRACE',
     '        g_p5489.stop_tag7_gap_lit += 1u;\n        out_k[out_n] = rk;\n        out_d[out_n] = src_d[in_i];\n        out_n += 1u;\n        in_i += 1u;\n        gap += 1u;\n    }\n    g_p5489.stop_tag7_gap_single += n_single;\n    g_p5489.stop_tag7_gap_empty += n_empty;\n#if BUSTER_WF_ENABLE_TRACE'),

    # Tag 8 internal breakdown
    ("t8_hit",
     '            wf_census_mac_stop(eng, WF_CMAC_FUNC_D2_PLAIN, tbn);\n            ret = ((uint64_t)(out_n + tbn) << 32) | (uint64_t)(need_end + 1u);',
     '            if (is_2p) g_p5489.stop_tag8_hit_2p += 1u; else g_p5489.stop_tag8_hit_1p += 1u;\n            if (tbn > 16u) g_p5489.stop_tag8_hit_gt16 += 1u;\n            if (src_k[in_i + 2u] == WF_TOK_MACRO_IDENT || (is_2p && src_k[in_i + 4u] == WF_TOK_MACRO_IDENT)) g_p5489.stop_tag8_hit_mac_arg += 1u;\n            g_p5489.stop_tag8_out_toks += tbn;\n            wf_census_mac_stop(eng, WF_CMAC_FUNC_D2_PLAIN, tbn);\n            ret = ((uint64_t)(out_n + tbn) << 32) | (uint64_t)(need_end + 1u);'),

    # slow_stop_cold breakdown
    ("slow_stop_enter",
     '    if (BUSTER_UNLIKELY(mid == 0u))\n    {',
     '    g_p5489.stop_slow_calls += 1u;\n    if (spilled && mid != 0u) g_p5489.stop_slow_spilled_direct += 1u;\n    if (BUSTER_UNLIKELY(mid == 0u))\n    {\n        g_p5489.stop_slow_mid0 += 1u;'),
    ("slow_stop_ok_defer",
     '        if (next_i != UINT32_MAX)\n        {\n            out_n = ctx.out_n;',
     '        if (next_i != UINT32_MAX)\n        {\n            g_p5489.stop_slow_soa_ok += 1u;\n            out_n = ctx.out_n;'),
    ("slow_stop_defer_raw",
     '        else if (ctx.need_defer)\n        {\n            st->defer_raw = true;',
     '        else if (ctx.need_defer)\n        {\n            g_p5489.stop_slow_defer_raw += 1u;\n            st->defer_raw = true;'),
    ("slow_stop_prosser",
     '        if (seg_defer > 0u)\n        {\n            st->defer_stk_cnt = seg_defer;',
     '        if (seg_defer > 0u) g_p5489.stop_slow_prosser_defer += 1u;\n        else { g_p5489.stop_slow_prosser += 1u; g_p5489.stop_slow_prosser_in_toks += (next_i > in_i ? (next_i - in_i) : 0u); g_p5489.stop_slow_prosser_out_toks += (out_n >= on0_e ? (out_n - on0_e) : 0u); }\n        if (seg_defer > 0u)\n        {\n            st->defer_stk_cnt = seg_defer;'),

    # exec_mac_soa outcomes + failure reasons
    ("em_enter",
     '    bool done = (BUSTER_UNLIKELY(ctx->active_cnt >= 16u) != 0);\n    WfMacro* mac = NULL;\n\n    if (!done)\n    {\n        mac = wf_pp_get_macro(eng, mid);\n        if (BUSTER_UNLIKELY(wf_pp_is_active_id(ctx, mac->ident_id)))\n        {\n            done = true;\n        }\n    }',
     '    g_p5489.exec_active_depth_hist[ctx->active_cnt < 5u ? ctx->active_cnt : 5u] += 1u;\n    const uint32_t p5489_d = ctx->active_cnt == 0u ? 0u : 1u;\n    uint32_t p5489_fb = 0u;\n    bool done = (BUSTER_UNLIKELY(ctx->active_cnt >= 16u) != 0);\n    if (done) p5489_fb = 1u;\n    WfMacro* mac = NULL;\n\n    if (!done)\n    {\n        mac = wf_pp_get_macro(eng, mid);\n        if (BUSTER_UNLIKELY(wf_pp_is_active_id(ctx, mac->ident_id)))\n        {\n            p5489_fb = 2u;\n            done = true;\n        }\n    }'),
    ("em_empty",
     '        res_next = in_i + 1u;\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_SINGLE)',
     '        g_p5489.em_empty[p5489_d] += 1u; p5489_note_use(mid);\n        res_next = in_i + 1u;\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_SINGLE)'),
    ("em_single",
     '                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_DYNAMIC)',
     '                g_p5489.em_single[p5489_d] += 1u; p5489_note_use(mid);\n                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n        else if (mac->mac_kind == WF_MAC_SINGLE) p5489_fb = 3u;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_DYNAMIC)'),
    ("em_dyn",
     '            res_next = in_i + 1u;\n        }\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_FUNC)',
     '            g_p5489.em_dyn[p5489_d] += 1u; p5489_note_use(mid);\n            res_next = in_i + 1u;\n        }\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_FUNC)'),
    ("em_fnocall1",
     '                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n        else\n        {\n            const uint8_t nk = src_k[in_i + 1u];',
     '                g_p5489.em_func_nocall[p5489_d] += 1u;\n                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n        else\n        {\n            const uint8_t nk = src_k[in_i + 1u];'),
    ("em_fnocall2",
     '                    res_next = in_i + 1u;\n                }\n                done = true;\n            }\n            else if (mac->tok_count == 0u)',
     '                    g_p5489.em_func_nocall[p5489_d] += 1u;\n                    res_next = in_i + 1u;\n                }\n                done = true;\n            }\n            else if (mac->tok_count == 0u)'),
    ("em_fempty",
     '                    res_next = after;\n                }\n                done = true;\n            }\n        }\n    }\n\n    uint8_t cm = 0u;',
     '                    g_p5489.em_func_empty[p5489_d] += 1u; p5489_note_use(mid);\n                    res_next = after;\n                }\n                done = true;\n            }\n        }\n    }\n\n    uint8_t cm = 0u;'),
    ("em_overlap",
     '            if (BUSTER_UNLIKELY(ctx->active_cnt != 0u && !wf_pp_plan_active_disjoint(eng, mid, ctx->active_ids, ctx->active_cnt)))\n            {\n                done = true;\n            }\n        }\n        else if (cm == 7u)\n        {\n            if (BUSTER_UNLIKELY(ctx->active_cnt != 0u &&\n                                 (eng->pp_tmpls[mac->param_start].dep_bloom & ctx->active_bloom) != 0u &&\n                                 !wf_pp_plan_active_disjoint(eng, mid, ctx->active_ids, ctx->active_cnt)))\n            {\n                done = true;\n            }',
     '            if (BUSTER_UNLIKELY(ctx->active_cnt != 0u && !wf_pp_plan_active_disjoint(eng, mid, ctx->active_ids, ctx->active_cnt)))\n            {\n                p5489_fb = 4u; done = true;\n            }\n        }\n        else if (cm == 7u)\n        {\n            if (BUSTER_UNLIKELY(ctx->active_cnt != 0u &&\n                                 (eng->pp_tmpls[mac->param_start].dep_bloom & ctx->active_bloom) != 0u &&\n                                 !wf_pp_plan_active_disjoint(eng, mid, ctx->active_ids, ctx->active_cnt)))\n            {\n                p5489_fb = 4u; done = true;\n            }'),
    ("em_cm5",
     '                res_next = next_i;\n            }\n        }\n        done = true;\n    }\n\n    if (!done && (cm == 4u || cm == 7u))',
     '                if (mac->mac_kind == WF_MAC_FUNC) g_p5489.em_cm5_func[p5489_d] += 1u; else g_p5489.em_cm5_obj[p5489_d] += 1u;\n                p5489_note_use(mid);\n                res_next = next_i;\n            }\n        }\n        done = true;\n    }\n\n    if (!done && (cm == 4u || cm == 7u))'),
    ("em_cm4",
     '                res_next = rparen_i + 1u;\n            }\n        }\n        else\n        {\n            const WfPpTmpl* const tmpl = &eng->pp_tmpls[mac->param_start];',
     '                g_p5489.em_cm4_empty[p5489_d] += 1u; p5489_note_use(mid);\n                res_next = rparen_i + 1u;\n            }\n            else p5489_fb = 5u;\n        }\n        else\n        {\n            const WfPpTmpl* const tmpl = &eng->pp_tmpls[mac->param_start];'),
    ("em_cm7_obj",
     '            if (mac->mac_kind != WF_MAC_FUNC)\n            {\n                res_next = wf_pp_exec_tmpl_slow_cold(\n                    ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, in_i + 1u, NULL, NULL, 0u);\n            }',
     '            if (mac->mac_kind != WF_MAC_FUNC)\n            {\n                res_next = wf_pp_exec_tmpl_slow_cold(\n                    ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, in_i + 1u, NULL, NULL, 0u);\n                if (res_next != UINT32_MAX) { g_p5489.em_cm7_obj[p5489_d] += 1u; p5489_note_use(mid); } else p5489_fb = 8u;\n            }'),
    ("em_cm7_fast_loop",
     '                        for (uint32_t pc = 0u; pc < bc_len; pc += 1u)\n                        {\n                            const uint32_t ins = bc[pc];\n                            if ((ins >> BUSTER_WF_BC_OP_SHIFT) == BUSTER_WF_BC_LIT)\n                            {',
     '                        for (uint32_t pc = 0u; pc < bc_len; pc += 1u)\n                        {\n                            const uint32_t ins = bc[pc];\n                            g_p5489.em_cm7_fast_bc_ops += 1u;\n                            if ((ins >> BUSTER_WF_BC_OP_SHIFT) == BUSTER_WF_BC_LIT)\n                            {\n                                g_p5489.em_cm7_fast_bc_lit += 1u;'),
    ("em_cm7_fast_arg",
     '                            else\n                            {\n                                const uint32_t pid = ins & 15u;',
     '                            else\n                            {\n                                g_p5489.em_cm7_fast_bc_arg += 1u;\n                                const uint32_t pid = ins & 15u;'),
    ("em_cm7_fast_done",
     '                            ctx->out_n = on;\n                            res_next = next_i;\n                        }\n                    }\n                    else\n                    {\n                        res_next = wf_pp_exec_tmpl_slow_cold(\n                            ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, next_i, arg_s, arg_e, arg_mac_mask);\n                    }',
     '                            g_p5489.em_cm7_fast[p5489_d] += 1u; g_p5489.em_cm7_fast_out_toks += (on - on0); p5489_note_use(mid);\n                            ctx->out_n = on;\n                            res_next = next_i;\n                        }\n                        else p5489_fb = 7u;\n                    }\n                    else\n                    {\n                        const uint32_t p5489_so0 = ctx->out_n;\n                        res_next = wf_pp_exec_tmpl_slow_cold(\n                            ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, next_i, arg_s, arg_e, arg_mac_mask);\n                        if (res_next != UINT32_MAX) { g_p5489.em_cm7_slow[p5489_d] += 1u; g_p5489.em_cm7_slow_out_toks += (ctx->out_n - p5489_so0); p5489_note_use(mid); } else p5489_fb = 8u;\n                    }'),
    ("em_cm7_arity_fail",
     '                    if (rparen_i == UINT32_MAX && ctx->active_cnt == 0u && !ctx->p2->is_eof)\n                    {\n                        ctx->need_defer = true;\n                    }\n                }\n                else\n                {\n                    const uint32_t next_i = rparen_i + 1u;',
     '                    p5489_fb = 6u;\n                    if (rparen_i == UINT32_MAX && ctx->active_cnt == 0u && !ctx->p2->is_eof)\n                    {\n                        ctx->need_defer = true;\n                    }\n                }\n                else\n                {\n                    const uint32_t next_i = rparen_i + 1u;'),
    ("em_xobj",
     '            ctx->out_n = on;\n            res_next = in_i + 1u;\n        }\n        done = true;\n    }\n\n    // Direct-SoA 1-param streaming',
     '            g_p5489.em_cm38_xobj[p5489_d] += 1u; g_p5489.em_cm38_xobj_out_toks += (on - on0); p5489_note_use(mid);\n            ctx->out_n = on;\n            res_next = in_i + 1u;\n        }\n        else p5489_fb = 9u;\n        done = true;\n    }\n\n    // Direct-SoA 1-param streaming'),
    ("em_xfunc1_and_ret",
     '            ctx->out_n = on;\n            res_next = xn;\n        }\n        else if (xd)\n        {\n            ctx->need_defer = true;\n        }\n    }\n\n    return res_next;\n}',
     '            g_p5489.em_cm38_xfunc1[p5489_d] += 1u; g_p5489.em_cm38_xfunc1_out_toks += (on - ctx->out_n); p5489_note_use(mid);\n            ctx->out_n = on;\n            res_next = xn;\n        }\n        else if (xd)\n        {\n            ctx->need_defer = true;\n        }\n        else p5489_fb = 10u;\n        done = true;\n    }\n    if (res_next == UINT32_MAX && p5489_d == 0u && !ctx->need_defer) {\n        if (!done && (cm == 3u || cm == 8u)) g_p5489.fb_cm38_unhandled += 1u;\n        else if (p5489_fb == 1u) g_p5489.fb_active_limit += 1u;\n        else if (p5489_fb == 2u) g_p5489.fb_active_id += 1u;\n        else if (p5489_fb == 3u) g_p5489.fb_single_chain += 1u;\n        else if (p5489_fb == 4u) g_p5489.fb_plan_active_overlap += 1u;\n        else if (p5489_fb == 5u) g_p5489.fb_cm4_arity_or_mac += 1u;\n        else if (p5489_fb == 6u) g_p5489.fb_cm7_arity += 1u;\n        else if (p5489_fb == 7u) g_p5489.fb_cm7_fast_fail += 1u;\n        else if (p5489_fb == 8u) g_p5489.fb_cm7_slow_fail += 1u;\n        else if (p5489_fb == 9u) g_p5489.fb_cm38_xobj_fail += 1u;\n        else if (p5489_fb == 10u) g_p5489.fb_cm38_xfunc1_fail += 1u;\n        else g_p5489.fb_other += 1u;\n    }\n\n    return res_next;\n}'),

    # Inside wf_pp_exec_tmpl_slow_cold
    ("ts_enter",
     '    WfSoaArgs sa;\n    bool prep_ok = true;\n    uint32_t res_next = UINT32_MAX;\n\n    if (mac->mac_kind == WF_MAC_FUNC)',
     '    WfSoaArgs sa;\n    bool prep_ok = true;\n    uint32_t res_next = UINT32_MAX;\n    g_p5489.ts_calls += 1u;\n    if (mac->mac_kind != WF_MAC_FUNC) g_p5489.ts_obj += 1u;\n    else {\n        const uint32_t sf = tmpl->flags & (BUSTER_WF_TMPL_DYN | BUSTER_WF_TMPL_PASTE | BUSTER_WF_TMPL_STR | BUSTER_WF_TMPL_CALL_OBJ | BUSTER_WF_TMPL_PARAM_CALL);\n        if (sf == 0u) g_p5489.ts_prescan_only += 1u;\n        if (sf & BUSTER_WF_TMPL_PASTE) g_p5489.ts_has_paste += 1u;\n        if (sf & BUSTER_WF_TMPL_STR) g_p5489.ts_has_str += 1u;\n        if (sf & BUSTER_WF_TMPL_DYN) g_p5489.ts_has_dyn += 1u;\n        if (sf & BUSTER_WF_TMPL_CALL_OBJ) g_p5489.ts_has_call_obj += 1u;\n        if (sf & BUSTER_WF_TMPL_PARAM_CALL) g_p5489.ts_has_param_call += 1u;\n    }\n\n    if (mac->mac_kind == WF_MAC_FUNC)'),
    ("ts_exp_range",
     '                if (!wf_pp_expand_range_soa(ctx, src_k, src_d, sa.arg_s[p], sa.arg_e[p], src_is_body,\n                                            pk_buf, pd_buf, &ee, 16320u))',
     '                g_p5489.ts_expand_range_calls += 1u;\n                if (!wf_pp_expand_range_soa(ctx, src_k, src_d, sa.arg_s[p], sa.arg_e[p], src_is_body,\n                                            pk_buf, pd_buf, &ee, 16320u))'),
    ("ts_ops",
     '                    case BUSTER_WF_BC_STR_RAW:\n                    {',
     '                    case BUSTER_WF_BC_STR_RAW:\n                    {\n                        g_p5489.ts_bc_str_raw += 1u;'),
    ("ts_ops2",
     '                    case BUSTER_WF_BC_STR_EXP:\n                    {',
     '                    case BUSTER_WF_BC_STR_EXP:\n                    {\n                        g_p5489.ts_bc_str_exp += 1u;'),
    ("ts_ops3",
     '                    case BUSTER_WF_BC_DYN:\n                    {',
     '                    case BUSTER_WF_BC_DYN:\n                    {\n                        g_p5489.ts_bc_dyn += 1u;'),
    ("ts_ops4",
     '                    case BUSTER_WF_BC_CALL_OBJ:\n                    {',
     '                    case BUSTER_WF_BC_CALL_OBJ:\n                    {\n                        g_p5489.ts_bc_call_obj += 1u;'),
    ("ts_ops5",
     '                    case BUSTER_WF_BC_PASTE:\n                        exec_ok = wf_pp_exec_paste_bc_cold(',
     '                    case BUSTER_WF_BC_PASTE:\n                        g_p5489.ts_bc_paste_calls += 1u;\n                        exec_ok = wf_pp_exec_paste_bc_cold('),
    ("ts_rollback",
     '        if (!exec_ok)\n        {\n            ctx->out_n = on0;\n        }',
     '        if (!exec_ok)\n        {\n            g_p5489.ts_rollback += 1u;\n            ctx->out_n = on0;\n        }'),

    # Paste, stringify, hide-set, stream, xlist, defer, spill strictly in WF_STG_PP
    ("paste_cold",
     'static WfPpTok wf_pp_paste_pair_cold(WfEngine* eng, const WfPpTok* lhs, const WfPpTok* rhs)\n{',
     'static WfPpTok wf_pp_paste_pair_cold(WfEngine* eng, const WfPpTok* lhs, const WfPpTok* rhs)\n{\n    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_paste_cold_calls += 1u;'),
    ("str_cold",
     'static WfPpTok wf_pp_stringify_cold(WfEngine* eng, const WfPpTok* toks, uint32_t count, uint32_t src_off, uint8_t flags)\n{',
     'static WfPpTok wf_pp_stringify_cold(WfEngine* eng, const WfPpTok* toks, uint32_t count, uint32_t src_off, uint8_t flags)\n{\n    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_str_cold_calls += 1u;'),
    ("hs_uadd",
     'static void wf_pp_hs_union_add(WfEngine* eng, uint32_t base_off, uint8_t base_len, uint32_t add_id,\n                               uint32_t* out_off, uint8_t* out_len)\n{',
     'static void wf_pp_hs_union_add(WfEngine* eng, uint32_t base_off, uint8_t base_len, uint32_t add_id,\n                               uint32_t* out_off, uint8_t* out_len)\n{\n    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_hs_union_add += 1u;'),
    ("hs_utwo",
     'static void wf_pp_hs_union_two(WfEngine* eng, uint32_t a_off, uint8_t a_len, uint32_t b_off, uint8_t b_len,\n                               uint32_t* out_off, uint8_t* out_len)\n{',
     'static void wf_pp_hs_union_two(WfEngine* eng, uint32_t a_off, uint8_t a_len, uint32_t b_off, uint8_t b_len,\n                               uint32_t* out_off, uint8_t* out_len)\n{\n    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_hs_union_two += 1u;'),
    ("hs_iadd",
     'static void wf_pp_hs_intersect_add(WfEngine* eng, uint32_t a_off, uint8_t a_len, uint32_t b_off, uint8_t b_len,\n                                   uint32_t add_id, uint32_t* out_off, uint8_t* out_len)\n{',
     'static void wf_pp_hs_intersect_add(WfEngine* eng, uint32_t a_off, uint8_t a_len, uint32_t b_off, uint8_t b_len,\n                                   uint32_t add_id, uint32_t* out_off, uint8_t* out_len)\n{\n    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_hs_intersect_add += 1u;'),
    ("stream_enter",
     '    WfPpStreamArgs* const a = &eng->pp_stream_args;\n    a->in_toks = in_toks;',
     '    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_stream_calls += 1u; else g_p5489.lex_stream_calls += 1u;\n    WfPpStreamArgs* const a = &eng->pp_stream_args;\n    a->in_toks = in_toks;'),
    ("stream_deep",
     '    if (__builtin_expect(result == UINT32_MAX, 0))\n    {\n        result = wf_pp_expand_stream_deep_cold(eng);',
     '    if (__builtin_expect(result == UINT32_MAX, 0))\n    {\n        if (g_p5489.in_pp_depth > 0u) g_p5489.pp_stream_deep_calls += 1u;\n        result = wf_pp_expand_stream_deep_cold(eng);'),
    ("xlist_enter",
     '    WfEngine* const eng = ctx->eng;\n    bool ret = false;\n    bool fallback = false;\n    bool done = false;\n    uint32_t fallback_i = start_i;',
     '    g_p5489.pp_xlist_calls += 1u;\n    WfEngine* const eng = ctx->eng;\n    bool ret = false;\n    bool fallback = false;\n    bool done = false;\n    uint32_t fallback_i = start_i;'),
    ("xlist_fb",
     '    if (fallback)\n    {\n        ret = wf_pp_expand_range_soa(ctx, src_k, src_d, fallback_i, end_i, true, out_k, out_d, io_out_n, out_cap);',
     '    if (fallback)\n    {\n        g_p5489.pp_xlist_fallback_range += 1u;\n        ret = wf_pp_expand_range_soa(ctx, src_k, src_d, fallback_i, end_i, true, out_k, out_d, io_out_n, out_cap);'),
    ("xlist_row",
     '                if (BUSTER_LIKELY(prescan_mask == 0u && is_simple2))\n                {\n                    for (uint32_t pc = 0u; pc < bc_len; pc += 1u)',
     '                g_p5489.pp_xlist_rows += 1u; p5489_note_use(x_mid);\n                if (BUSTER_LIKELY(prescan_mask == 0u && is_simple2))\n                {\n                    g_p5489.pp_xlist_rows_fast += 1u;\n                    for (uint32_t pc = 0u; pc < bc_len; pc += 1u)'),
    ("xlist_row_slow",
     '                else\n                {\n                    const uint32_t saved_depth = ctx->scr_depth;\n                    uint8_t* pk_buf = NULL;',
     '                else\n                {\n                    g_p5489.pp_xlist_rows_slow += 1u;\n                    const uint32_t saved_depth = ctx->scr_depth;\n                    uint8_t* pk_buf = NULL;'),
    ("xlist1_enter",
     '    WfEngine* const eng = ctx->eng;\n    bool ret = false;\n    uint32_t arg_s[16];',
     '    g_p5489.pp_xlist1_calls += 1u;\n    WfEngine* const eng = ctx->eng;\n    bool ret = false;\n    uint32_t arg_s[16];'),
    ("spill_run",
     'static uint32_t wf_pp_spill_run_cold(\n    WfEngine* eng, uint32_t in_i, uint32_t n, uint32_t out_n)\n{',
     'static uint32_t wf_pp_spill_run_cold(\n    WfEngine* eng, uint32_t in_i, uint32_t n, uint32_t out_n)\n{\n    g_p5489.pp_spill_run_calls += 1u; g_p5489.pp_spill_run_toks += n;'),
    ("emit_spill",
     'static void wf_pp_emit_or_spill_soa_cold(\n    WfEngine* eng, uint8_t* out_k, uint32_t* out_d, uint32_t* io_out_n, uint32_t max_tile, bool* io_spilled,\n    const uint8_t* src_k, const uint32_t* src_d, uint32_t n)\n{',
     'static void wf_pp_emit_or_spill_soa_cold(\n    WfEngine* eng, uint8_t* out_k, uint32_t* out_d, uint32_t* io_out_n, uint32_t max_tile, bool* io_spilled,\n    const uint8_t* src_k, const uint32_t* src_d, uint32_t n)\n{\n    g_p5489.pp_emit_spill_calls += 1u;'),
])

# Also add exact entry hooks for wf_pp_paste_pair_fast, wf_pp_stringify_soa_cold, wf_pp_finish_defer_cold
p = root / "src/buster/compiler/c_wavefront_pp.c"
txt = p.read_text()
def hook_fn_body(sig_start, inject):
    global txt
    idx = txt.find(sig_start)
    if idx == -1:
        raise RuntimeError(f"Could not find {sig_start}")
    brace = txt.find("{", idx)
    txt = txt[:brace+1] + "\n" + inject + txt[brace+1:]

hook_fn_body("static __attribute__((noinline)) bool wf_pp_paste_pair_fast(",
             "    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_paste_fast_calls += 1u;")
hook_fn_body("static __attribute__((noinline)) uint32_t wf_pp_stringify_soa_cold(",
             "    if (g_p5489.in_pp_depth > 0u) g_p5489.pp_str_soa_calls += 1u;")
hook_fn_body("static uint32_t wf_pp_finish_defer_cold(",
             "    g_p5489.pp_finish_defer_calls += 1u;")

# Count successful wf_pp_paste_pair_fast returns (return ok;)
pf_idx = txt.find("static __attribute__((noinline)) bool wf_pp_paste_pair_fast(")
pf_ret = txt.find("    return ok;\n}", pf_idx)
if pf_ret == -1:
    raise RuntimeError("Could not find return ok in wf_pp_paste_pair_fast")
txt = txt[:pf_ret] + "    if (ok && g_p5489.in_pp_depth > 0u) g_p5489.pp_paste_fast_ok += 1u;\n" + txt[pf_ret:]

p.write_text(txt)
print("All probe_5489 hooks applied cleanly!")
