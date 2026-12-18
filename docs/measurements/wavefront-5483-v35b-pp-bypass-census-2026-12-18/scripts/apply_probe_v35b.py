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

# 1. c_wavefront_pp.c: include probe header right after top of file? Better: include in c_wavefront.c right after c_wavefront_base.h!
patch_file("src/buster/compiler/c_wavefront.c", [
    ("include_probe_h",
     '#include <buster/compiler/c_wavefront_lex.c>',
     f'#include "{probe_h}"\n#include <buster/compiler/c_wavefront_lex.c>'),
    ("compile_unit_count",
     'static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);\n    uint32_t fill = 0u;',
     'static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);\n    g_v35b.units_compiled += 1u;\n    g_v35b.cur_tile_rounds = 0u; g_v35b.cur_tile_raw_toks = 0u; g_v35b.cur_tile_mac_toks = 0u; g_v35b.cur_tile_resize_toks = 0u; g_v35b.cur_tile_hdr_replays = 0u; g_v35b.cur_tile_had_defer_in = false;\n    uint32_t fill = 0u;'),
    ("hdr_cont",
     '                fill = wf_hdr_cont_advance_cold(eng, fill);',
     '                const uint32_t v35b_c0 = fill;\n                fill = wf_hdr_cont_advance_cold(eng, fill);\n                g_v35b.hdr_cont_calls += 1u;\n                if (fill > v35b_c0) g_v35b.hdr_cont_toks_out += (fill - v35b_c0);\n                g_v35b.cur_tile_hdr_replays += 1u;'),
    ("hdr_replay",
     '                fill = wf_hdr_apply_replay_cold(eng, rv, fill);',
     '                const uint32_t v35b_r0 = fill;\n                fill = wf_hdr_apply_replay_cold(eng, rv, fill);\n                g_v35b.hdr_replay_calls += 1u;\n                if (fill > v35b_r0) g_v35b.hdr_replay_toks_out += (fill - v35b_r0);\n                g_v35b.cur_tile_hdr_replays += 1u;'),
    ("finish_tile_before_struct",
     '        const uint32_t ps_st = wf_perf_push(eng, WF_STG_STRUCT);\n        const uint64_t t2 = timed ? wf_now_ns() : 0u;\n        tile->count = lower_end;',
     '        v35b_finish_tile(lower_end);\n        const uint32_t ps_st = wf_perf_push(eng, WF_STG_STRUCT);\n        const uint64_t t2 = timed ? wf_now_ns() : 0u;\n        tile->count = lower_end;'),
    ("tile_grow",
     '                    cur_target = (fill + 16384u < defer_cap) ? (fill + 16384u) : defer_cap;\n                    continue;',
     '                    g_v35b.tile_grow_events += 1u;\n                    cur_target = (fill + 16384u < defer_cap) ? (fill + 16384u) : defer_cap;\n                    continue;'),
    ("carry_lower",
     '            const uint32_t rem_lower = lower_end - consumed;\n            if (rem_lower > 0u)',
     '            const uint32_t rem_lower = lower_end - consumed;\n            if (rem_lower > 0u) { g_v35b.carry_lower_events += 1u; g_v35b.carry_lower_toks += rem_lower; }\n            if (defer_n > 0u) { g_v35b.carry_defer_events += 1u; g_v35b.carry_defer_toks += defer_n; g_v35b.cur_tile_had_defer_in = true; }\n            if (rem_lower > 0u)'),
])

# 2. c_wavefront_lex.c: count wf_handle_directive
patch_file("src/buster/compiler/c_wavefront_lex.c", [
    ("dir_entry",
     'static uint64_t wf_handle_directive(WfEngine* eng, uint64_t pos)\n{',
     'static uint64_t wf_handle_directive(WfEngine* eng, uint64_t pos)\n{\n    g_v35b.dir_calls += 1u;'),
])

# 3. c_wavefront_pp.c: full passive PP & #5222 instrumentation
patch_file("src/buster/compiler/c_wavefront_pp.c", [
    ("inc_impl",
     'static uint64_t wf_pp_handle_include_impl_cold(WfEngine* eng, uint64_t q, uint64_t next, bool is_next)\n{',
     'static uint64_t wf_pp_handle_include_impl_cold(WfEngine* eng, uint64_t q, uint64_t next, bool is_next)\n{\n    g_v35b.inc_impl_calls += 1u;'),
    ("if_eval_cold",
     'static int64_t wf_pp_eval_if_cold(WfEngine* eng, uint64_t p, uint64_t end)\n{',
     'static int64_t wf_pp_eval_if_cold(WfEngine* eng, uint64_t p, uint64_t end)\n{\n    g_v35b.if_eval_cold_calls += 1u;'),
    # Slow-stop top-level breakdowns inside wf_pp_exec_mac_soa (only when ctx->active_cnt == 0u!)
    ("soa_empty",
     '        res_next = in_i + 1u;\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_SINGLE)',
     '        if (ctx->active_cnt == 0u) { g_v35b.mac_slow_empty[0] += 1u; g_v35b.mac_slow_empty[1] += 1u; }\n        res_next = in_i + 1u;\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_SINGLE)'),
    ("soa_single",
     '                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_DYNAMIC)',
     '                if (ctx->active_cnt == 0u) { g_v35b.mac_slow_single[0] += 1u; g_v35b.mac_slow_single[1] += 1u; g_v35b.mac_slow_single[2] += inc; }\n                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_DYNAMIC)'),
    ("soa_dyn",
     '            res_next = in_i + 1u;\n        }\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_FUNC)',
     '            if (ctx->active_cnt == 0u) { g_v35b.mac_slow_dyn[0] += 1u; g_v35b.mac_slow_dyn[1] += 1u; g_v35b.mac_slow_dyn[2] += 1u; }\n            res_next = in_i + 1u;\n        }\n        done = true;\n    }\n\n    if (!done && mac->mac_kind == WF_MAC_FUNC)'),
    ("soa_func_nocall",
     '                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n        else\n        {\n            const uint8_t nk = src_k[in_i + 1u];',
     '                if (ctx->active_cnt == 0u) { g_v35b.mac_slow_func_nocall[0] += 1u; g_v35b.mac_slow_func_nocall[1] += 1u; g_v35b.mac_slow_func_nocall[2] += 1u; }\n                res_next = in_i + 1u;\n            }\n            done = true;\n        }\n        else\n        {\n            const uint8_t nk = src_k[in_i + 1u];'),
    ("soa_func_nocall2",
     '                    res_next = in_i + 1u;\n                }\n                done = true;\n            }\n            else if (mac->tok_count == 0u)',
     '                    if (ctx->active_cnt == 0u) { g_v35b.mac_slow_func_nocall[0] += 1u; g_v35b.mac_slow_func_nocall[1] += 1u; g_v35b.mac_slow_func_nocall[2] += 1u; }\n                    res_next = in_i + 1u;\n                }\n                done = true;\n            }\n            else if (mac->tok_count == 0u)'),
    ("soa_func_empty",
     '                    res_next = after;\n                }\n                done = true;\n            }\n        }\n    }\n\n    uint8_t cm = 0u;',
     '                    if (ctx->active_cnt == 0u) { g_v35b.mac_slow_func_empty[0] += 1u; g_v35b.mac_slow_func_empty[1] += (after - in_i); }\n                    res_next = after;\n                }\n                done = true;\n            }\n        }\n    }\n\n    uint8_t cm = 0u;'),
    ("soa_cm5",
     '                res_next = next_i;\n            }\n        }\n        done = true;\n    }\n\n    if (!done && (cm == 4u || cm == 7u))',
     '                if (ctx->active_cnt == 0u) { if (mac->mac_kind == WF_MAC_FUNC) { g_v35b.mac_slow_cm5_func[0] += 1u; g_v35b.mac_slow_cm5_func[1] += (next_i - in_i); g_v35b.mac_slow_cm5_func[2] += fn; } else { g_v35b.mac_slow_cm5_obj[0] += 1u; g_v35b.mac_slow_cm5_obj[1] += 1u; g_v35b.mac_slow_cm5_obj[2] += fn; } }\n                res_next = next_i;\n            }\n        }\n        done = true;\n    }\n\n    if (!done && (cm == 4u || cm == 7u))'),
    ("soa_cm4",
     '                res_next = rparen_i + 1u;\n            }\n        }\n        else\n        {\n            const WfPpTmpl* const tmpl = &eng->pp_tmpls[mac->param_start];',
     '                if (ctx->active_cnt == 0u) { g_v35b.mac_slow_cm4_empty[0] += 1u; g_v35b.mac_slow_cm4_empty[1] += (rparen_i + 1u - in_i); }\n                res_next = rparen_i + 1u;\n            }\n        }\n        else\n        {\n            const WfPpTmpl* const tmpl = &eng->pp_tmpls[mac->param_start];'),
    ("soa_cm7_obj",
     '            if (mac->mac_kind != WF_MAC_FUNC)\n            {\n                res_next = wf_pp_exec_tmpl_slow_cold(\n                    ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, in_i + 1u, NULL, NULL, 0u);\n            }',
     '            if (mac->mac_kind != WF_MAC_FUNC)\n            {\n                const uint32_t v35b_o0 = ctx->out_n;\n                res_next = wf_pp_exec_tmpl_slow_cold(\n                    ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, in_i + 1u, NULL, NULL, 0u);\n                if (ctx->active_cnt == 0u && res_next != UINT32_MAX) { g_v35b.mac_slow_cm7_obj[0] += 1u; g_v35b.mac_slow_cm7_obj[1] += (res_next - in_i); g_v35b.mac_slow_cm7_obj[2] += (ctx->out_n - v35b_o0); }\n            }'),
    ("soa_cm7_fast",
     '                            ctx->out_n = on;\n                            res_next = next_i;\n                        }\n                    }\n                    else\n                    {\n                        res_next = wf_pp_exec_tmpl_slow_cold(',
     '                            if (ctx->active_cnt == 0u) { g_v35b.mac_slow_cm7_fast[0] += 1u; g_v35b.mac_slow_cm7_fast[1] += (next_i - in_i); g_v35b.mac_slow_cm7_fast[2] += (on - on0); }\n                            ctx->out_n = on;\n                            res_next = next_i;\n                        }\n                    }\n                    else\n                    {\n                        const uint32_t v35b_s0 = ctx->out_n;\n                        res_next = wf_pp_exec_tmpl_slow_cold('),
    ("soa_cm7_slow_end",
     '                            ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, next_i, arg_s, arg_e, arg_mac_mask);\n                    }',
     '                            ctx, mid, mac, tmpl, src_k, src_d, src_end_flags, next_i, arg_s, arg_e, arg_mac_mask);\n                        if (ctx->active_cnt == 0u && res_next != UINT32_MAX) { g_v35b.mac_slow_cm7_slow[0] += 1u; g_v35b.mac_slow_cm7_slow[1] += (res_next - in_i); g_v35b.mac_slow_cm7_slow[2] += (ctx->out_n - v35b_s0); }\n                    }'),
    ("soa_cm38_xobj",
     '            ctx->out_n = on;\n            res_next = in_i + 1u;\n        }\n        done = true;\n    }\n\n    // Direct-SoA 1-param streaming',
     '            if (ctx->active_cnt == 0u) { g_v35b.mac_slow_cm38_xobj[0] += 1u; g_v35b.mac_slow_cm38_xobj[1] += 1u; g_v35b.mac_slow_cm38_xobj[2] += (on - on0); }\n            ctx->out_n = on;\n            res_next = in_i + 1u;\n        }\n        done = true;\n    }\n\n    // Direct-SoA 1-param streaming'),
    ("soa_cm38_xfunc",
     '            ctx->out_n = on;\n            res_next = xn;\n        }\n        else if (xd)',
     '            if (ctx->active_cnt == 0u) { g_v35b.mac_slow_cm38_xfunc[0] += 1u; g_v35b.mac_slow_cm38_xfunc[1] += (xn - in_i); g_v35b.mac_slow_cm38_xfunc[2] += (on - ctx->out_n); }\n            ctx->out_n = on;\n            res_next = xn;\n        }\n        else if (xd)'),
    ("slow_stop_mid0",
     '    if (BUSTER_UNLIKELY(mid == 0u))\n    {',
     '    if (BUSTER_UNLIKELY(mid == 0u))\n    {\n        g_v35b.mac_slow_mid0[0] += 1u; g_v35b.mac_slow_mid0[1] += 1u; g_v35b.mac_slow_mid0[2] += 1u;'),
    ("slow_stop_prosser",
     '        if (seg_defer > 0u)\n        {\n            st->defer_stk_cnt = seg_defer;',
     '        if (seg_defer > 0u) { g_v35b.mac_slow_defer += 1u; }\n        else { g_v35b.mac_slow_prosser[0] += 1u; g_v35b.mac_slow_prosser[1] += (next_i > in_i ? (next_i - in_i) : 0u); g_v35b.mac_slow_prosser[2] += (out_n >= on0_e ? (out_n - on0_e) : 0u); }\n        if (seg_defer > 0u)\n        {\n            st->defer_stk_cnt = seg_defer;'),
    ("slow_stop_defer_raw",
     '        else if (ctx.need_defer)\n        {\n            st->defer_raw = true;',
     '        else if (ctx.need_defer)\n        {\n            g_v35b.mac_slow_defer += 1u;\n            st->defer_raw = true;'),

    # wf_pp_expand_raw_to_tile hooks
    ("raw_entry",
     '    WfTile* const tile = eng->tile;\n    uint8_t* const out_k = tile->kind;\n    uint32_t* const out_d = tile->data;\n    bool finished = false;\n    if (BUSTER_LIKELY(src_end != 0u))',
     '    WfTile* const tile = eng->tile;\n    uint8_t* const out_k = tile->kind;\n    uint32_t* const out_d = tile->data;\n    const uint32_t v35b_out0 = out_n;\n    bool finished = false;\n    if (BUSTER_LIKELY(src_end != 0u))'),
    ("raw_observe",
     '        if (BUSTER_UNLIKELY(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on) != 0u))\n        {\n            out_n = wf_pp_expand_raw_rec_cold(eng, src_k, src_d, src_end, out_k, out_d, out_n);\n            finished = true;\n        }',
     '        g_v35b.raw_calls += 1u;\n        g_v35b.raw_toks_in += src_end;\n        if (g_v35b.in_expand_tile_detach) { g_v35b.raw_from_detach_calls += 1u; }\n        else { v35b_observe_round(eng, src_k, src_d, src_end, true, start_count); }\n        if (BUSTER_UNLIKELY(((uint8_t)eng->hdr_rec_active | eng->pp_dep_capture_on) != 0u))\n        {\n            g_v35b.raw_rec_calls += 1u;\n            g_v35b.raw_rec_toks_in += src_end;\n            out_n = wf_pp_expand_raw_rec_cold(eng, src_k, src_d, src_end, out_k, out_d, out_n);\n            finished = true;\n        }'),
    ("raw_win_loop",
     '                uint32_t target = 0u;\n                uint32_t mac_id = 0u;\n                uint64_t mf64 = 0u;\n                if (BUSTER_LIKELY(out_n + win_len <= out_cap_eff))',
     '                uint32_t target = 0u;\n                uint32_t mac_id = 0u;\n                uint64_t mf64 = 0u;\n                g_v35b.win_total += 1u;\n                if (win_len == 64u) g_v35b.win_full64 += 1u; else g_v35b.win_tail += 1u;\n                bool v35b_from_fast = false;\n                uint32_t v35b_hard_b = 0u;\n                if (BUSTER_LIKELY(out_n + win_len <= out_cap_eff))'),
    ("raw_fast_arm",
     '                    _mm512_storeu_si512((void*)(out_k + out_n), vk);\n                    _mm512_storeu_si512((void*)(out_d + out_n), _mm512_loadu_si512((const void*)(src_d + win_base)));',
     '                    v35b_from_fast = true;\n                    g_v35b.win_fast_arm += 1u;\n                    g_v35b.win_spec_len_sum += win_len;\n                    g_v35b.win_spec_64_sum += 64u;\n                    const bool v35b_was_clean = (m_left == 0u);\n                    uint32_t v35b_t23_w = 0u;\n                    _mm512_storeu_si512((void*)(out_k + out_n), vk);\n                    _mm512_storeu_si512((void*)(out_d + out_n), _mm512_loadu_si512((const void*)(src_d + win_base)));'),
    ("raw_t23_inwin",
     '                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                m_left &= m_left - 1u;\n                                continue;',
     '                                wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                                v35b_t23_w += 1u;\n                                g_v35b.mac_tag23_inwin[0] += 1u; g_v35b.mac_tag23_inwin[1] += 1u; g_v35b.mac_tag23_inwin[2] += 1u;\n                                m_left &= m_left - 1u;\n                                continue;'),
    ("raw_hard_goto",
     '                        out_n += b;\n                        in_i = target;\n                        goto dispatch_macro;',
     '                        g_v35b.raw_lit_toks_committed += (b - v35b_t23_w);\n                        g_v35b.win_hard_exit += 1u;\n                        if (win_len == 64u) g_v35b.win_hard_exit_full64 += 1u; else g_v35b.win_hard_exit_tail += 1u;\n                        v35b_hard_b = b;\n                        g_v35b.hard_b_sum += b;\n                        g_v35b.hard_b_hist[v35b_b_bucket(b)] += 1u;\n                        g_v35b.hard_wasted_suffix += (win_len - b);\n                        g_v35b.hard_wasted_64 += (64u - b);\n                        out_n += b;\n                        in_i = target;\n                        goto dispatch_macro;'),
    ("raw_fast_finish",
     '                    out_n += win_len;\n                    in_i = win_end;\n                    continue;',
     '                    if (v35b_was_clean) g_v35b.win_clean += 1u; else g_v35b.win_tag23_only += 1u;\n                    g_v35b.raw_lit_toks_committed += (win_len - v35b_t23_w);\n                    out_n += win_len;\n                    in_i = win_end;\n                    continue;'),
    ("raw_spill_arm",
     '                else\n                {\n                    if (m_left == 0u)\n                    {\n                        out_n = wf_pp_spill_run_cold(eng, win_base, win_len, out_n);',
     '                else\n                {\n                    g_v35b.win_spill_arm += 1u;\n                    if (m_left == 0u)\n                    {\n                        g_v35b.raw_spill_lit_toks += win_len;\n                        out_n = wf_pp_spill_run_cold(eng, win_base, win_len, out_n);'),
    ("raw_spill_b",
     '                    if (b != 0u)\n                    {\n                        out_n = wf_pp_spill_run_cold(eng, win_base, b, out_n);',
     '                    if (b != 0u)\n                    {\n                        g_v35b.raw_spill_lit_toks += b;\n                        out_n = wf_pp_spill_run_cold(eng, win_base, b, out_n);'),
    ("raw_dispatch_start",
     'dispatch_macro:\n                {\n                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n                    bool handled = false;',
     'dispatch_macro:\n                {\n                    const uint32_t tag = (uint32_t)(uint8_t)mf64;\n                    const uint32_t v35b_di0 = in_i;\n                    const uint32_t v35b_do0 = out_n;\n                    (void)v35b_hard_b;\n                    bool handled = false;'),
    ("raw_dispatch_end",
     '                        in_i = next_i;\n                    }\n                }\n            }',
     '                        in_i = next_i;\n                    }\n                    const uint32_t v35b_cin = finished ? 0u : (in_i >= v35b_di0 ? (in_i - v35b_di0) : 0u);\n                    const uint32_t v35b_cout = finished ? 0u : (out_n >= v35b_do0 ? (out_n - v35b_do0) : 0u);\n                    if (handled)\n                    {\n                        if (tag == 1u) { g_v35b.mac_tag1_empty[0] += 1u; g_v35b.mac_tag1_empty[1] += v35b_cin; }\n                        else if (tag == 2u || tag == 3u) { g_v35b.mac_tag23_disp[0] += 1u; g_v35b.mac_tag23_disp[1] += v35b_cin; g_v35b.mac_tag23_disp[2] += v35b_cout; }\n                        else if (tag == 4u) { g_v35b.mac_tag4_func_empty[0] += 1u; g_v35b.mac_tag4_func_empty[1] += v35b_cin; }\n                        else if (tag == 5u) { g_v35b.mac_tag5_func_flat[0] += 1u; g_v35b.mac_tag5_func_flat[1] += v35b_cin; g_v35b.mac_tag5_func_flat[2] += v35b_cout; }\n                        else if (tag == 6u) { g_v35b.mac_tag6_obj_flat[0] += 1u; g_v35b.mac_tag6_obj_flat[1] += v35b_cin; g_v35b.mac_tag6_obj_flat[2] += v35b_cout; }\n                        else if (tag == 7u) { g_v35b.mac_tag7_burst[0] += 1u; g_v35b.mac_tag7_burst[1] += v35b_cin; g_v35b.mac_tag7_burst[2] += v35b_cout; }\n                        else if (tag == 8u) { g_v35b.mac_tag8_patch[0] += 1u; g_v35b.mac_tag8_patch[1] += v35b_cin; g_v35b.mac_tag8_patch[2] += v35b_cout; }\n                    }\n                    else\n                    {\n                        g_v35b.mac_slow_total[0] += 1u; g_v35b.mac_slow_total[1] += v35b_cin; g_v35b.mac_slow_total[2] += v35b_cout;\n                    }\n                    if (v35b_from_fast)\n                    {\n                        if (finished) { g_v35b.hard_deferred += 1u; }\n                        else\n                        {\n                            g_v35b.hard_consumed_in_toks += v35b_cin;\n                            if (in_i < win_end)\n                            {\n                                g_v35b.hard_reenter_same_win += 1u;\n                                g_v35b.hard_recopied_toks += (win_end - in_i);\n                                if (win_len == 64u) g_v35b.hard_recopied_full64 += (win_end - in_i);\n                            }\n                            else { g_v35b.hard_past_win += 1u; }\n                        }\n                    }\n                }\n            }'),
    ("raw_return",
     '    return out_n;\n}\n\n// The baked macro tables',
     '    if (out_n >= v35b_out0) g_v35b.raw_toks_out += (out_n - v35b_out0);\n    return out_n;\n}\n\n// The baked macro tables'),

    # wf_pp_expand_tile hooks
    ("et_entry",
     '        if (BUSTER_UNLIKELY(eng->pp_baked_lazy))\n        {\n            wf_pp_materialize_for_tile_cold(eng, kinds, start_count, count);\n        }',
     '        if (BUSTER_UNLIKELY(eng->pp_baked_lazy))\n        {\n            wf_pp_materialize_for_tile_cold(eng, kinds, start_count, count);\n        }\n        g_v35b.et_calls += 1u;\n        g_v35b.et_toks_in += (count - start_count);\n        v35b_observe_round(eng, kinds + start_count, datas + start_count, count - start_count, false, start_count);'),
    ("et_tag2",
     '                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                    }\n                    else if (tag == 3u)',
     '                        g_v35b.et_tag23_inplace_stops += 1u;\n                        wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                    }\n                    else if (tag == 3u)'),
    ("et_tag3",
     '                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                        }\n                        else',
     '                            g_v35b.et_tag23_inplace_stops += 1u;\n                            wf_census_mac_stop(eng, WF_CMAC_SINGLE, 1u);\n                        }\n                        else'),
    ("et_detach",
     '        if (detach_pos != UINT32_MAX)\n        {\n            const uint32_t rem = wf_pp_detach_tail_cold(tile, detach_pos, count);\n            res = wf_pp_expand_raw_to_tile(eng, tile->alt_kind, tile->alt_data, rem, detach_pos, start_count, detach_pos, is_eof);\n        }\n        else\n        {\n            tile->dyn_line_count = 0u;\n        }',
     '        if (detach_pos != UINT32_MAX)\n        {\n            const uint32_t rem = wf_pp_detach_tail_cold(tile, detach_pos, count);\n            g_v35b.et_detach_calls += 1u;\n            g_v35b.et_detach_prefix_toks += (detach_pos - start_count);\n            g_v35b.et_detach_copied_toks += rem;\n            g_v35b.in_expand_tile_detach = true;\n            res = wf_pp_expand_raw_to_tile(eng, tile->alt_kind, tile->alt_data, rem, detach_pos, start_count, detach_pos, is_eof);\n            g_v35b.in_expand_tile_detach = false;\n        }\n        else\n        {\n            g_v35b.et_zero_detach_calls += 1u;\n            g_v35b.et_zero_detach_toks += (count - start_count);\n            tile->dyn_line_count = 0u;\n        }'),
])

# 4. tools/wavefront/wf_cc.c: dump report before _exit(0)
patch_file("tools/wavefront/wf_cc.c", [
    ("dump_on_exit",
     '                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    _exit(0);',
     '                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    v35b_dump_report(stderr);\n                    _exit(0);'),
])
