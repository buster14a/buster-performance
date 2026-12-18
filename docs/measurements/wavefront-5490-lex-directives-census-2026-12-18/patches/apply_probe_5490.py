#!/usr/bin/env python3
import sys, os

root = sys.argv[1]

def patch(relpath, repls):
    p = os.path.join(root, relpath)
    with open(p, "r") as f:
        s = f.read()
    for idx, (old, new) in enumerate(repls):
        c = s.count(old)
        if c != 1:
            raise RuntimeError(f"{relpath} repl #{idx}: expected 1 match, found {c}\n---OLD---\n{old[:240]}")
        s = s.replace(old, new, 1)
    with open(p, "w") as f:
        f.write(s)
    print(f"PATCHED {relpath} ({len(repls)} hooks)")

# 1. c_wavefront_lex.c
patch("src/buster/compiler/c_wavefront_lex.c", [
    # Include probe header
    (
        "#include <buster/compiler/c_wavefront_base.h>\n",
        "#include <buster/compiler/c_wavefront_base.h>\n#include \"probe_dir_5490.h\"\n"
    ),
    # wf_warp_directive_line counters
    (
        "    uint64_t result = len;\n    while (pos < len)\n    {\n        const __m512i v = _mm512_loadu_si512((const void*)(src + pos));\n        const uint64_t m_nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);\n        const uint64_t m_bs = (uint64_t)_mm512_cmpeq_epi8_mask(v, vbs);\n        const uint64_t m_sl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vsl);\n        // Fast path 1: newline strictly before any '\\' or '/' (quotes still stop at unescaped '\\n').\n        if (BUSTER_LIKELY(m_nl != 0u && (((m_bs | m_sl) & (_blsi_u64(m_nl) - 1u)) == 0u)))\n        {\n            const uint64_t ep = pos + (uint64_t)__builtin_ctzll(m_nl) + 1u;\n            result = ep < len ? ep : len;\n            break;\n        }\n",
        "    g_d5490.warp_dir_calls += 1u;\n    uint32_t d5490_witer = 0u;\n    uint64_t result = len;\n    while (pos < len)\n    {\n        if (d5490_witer > 0u) g_d5490.warp_dir_extra_chunks += 1u;\n        d5490_witer += 1u;\n        const __m512i v = _mm512_loadu_si512((const void*)(src + pos));\n        const uint64_t m_nl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vnl);\n        const uint64_t m_bs = (uint64_t)_mm512_cmpeq_epi8_mask(v, vbs);\n        const uint64_t m_sl = (uint64_t)_mm512_cmpeq_epi8_mask(v, vsl);\n        // Fast path 1: newline strictly before any '\\' or '/' (quotes still stop at unescaped '\\n').\n        if (BUSTER_LIKELY(m_nl != 0u && (((m_bs | m_sl) & (_blsi_u64(m_nl) - 1u)) == 0u)))\n        {\n            if (d5490_witer == 1u) g_d5490.warp_dir_fast1_clean_nl += 1u;\n            const uint64_t ep = pos + (uint64_t)__builtin_ctzll(m_nl) + 1u;\n            result = ep < len ? ep : len;\n            break;\n        }\n"
    ),
    (
        "        // Fast path 2: multi-line #define with \\\\\\n splices and no quotes/comments/\\r before the unspliced '\\n'.\n        const uint64_t unspliced_nl = m_nl & ~(m_bs << 1);\n        if (BUSTER_LIKELY(m_bad == 0u))\n        {\n            if (unspliced_nl != 0u)\n            {\n                const uint64_t ep = pos + (uint64_t)__builtin_ctzll(unspliced_nl) + 1u;\n",
        "        // Fast path 2: multi-line #define with \\\\\\n splices and no quotes/comments/\\r before the unspliced '\\n'.\n        const uint64_t unspliced_nl = m_nl & ~(m_bs << 1);\n        if (BUSTER_LIKELY(m_bad == 0u))\n        {\n            if (unspliced_nl != 0u)\n            {\n                g_d5490.warp_dir_fast2_splice_nl += 1u;\n                const uint64_t ep = pos + (uint64_t)__builtin_ctzll(unspliced_nl) + 1u;\n"
    ),
    (
        "        const uint64_t ev = m_nl | m_bs | m_cmt | m_q;\n        if (ev == 0u)\n",
        "        g_d5490.warp_dir_slow_ev += 1u;\n        const uint64_t ev = m_nl | m_bs | m_cmt | m_q;\n        if (ev == 0u)\n"
    ),
    # Callers of wf_warp_directive_line
    (
        "        if (!done)\n        {\n            result = wf_warp_directive_line(src, p, len);\n        }\n",
        "        if (!done)\n        {\n            g_d5490.warp_dir_from_skip_fast += 1u;\n            result = wf_warp_directive_line(src, p, len);\n        }\n"
    ),
    (
        "                pos = (src[hpos] == '/') ? wf_warp_line(src, hpos + 2u, len) : wf_warp_directive_line(src, hpos, len);\n",
        "                if (src[hpos] != '/') g_d5490.warp_dir_from_skip_inactive += 1u;\n                pos = (src[hpos] == '/') ? wf_warp_line(src, hpos + 2u, len) : wf_warp_directive_line(src, hpos, len);\n"
    ),
    (
        "        if (next == 0u)\n        {\n            next = wf_warp_directive_line(src, q, len);\n        }\n",
        "        if (next == 0u)\n        {\n            g_d5490.warp_dir_from_slow_cold += 1u;\n            next = wf_warp_directive_line(src, q, len);\n        }\n"
    ),
    (
        "        next = wf_warp_directive_line(src, q, len);\n        const uint64_t ds = q;\n",
        "        g_d5490.warp_dir_from_slow_cold += 1u;\n        next = wf_warp_directive_line(src, q, len);\n        const uint64_t ds = q;\n"
    ),
    # wf_hdr_guard_note_cold count
    (
        "static void wf_hdr_guard_note_cold(WfEngine* eng, uint64_t after_pos, bool invalidate, bool underflow)\n{\n",
        "static void wf_hdr_guard_note_cold(WfEngine* eng, uint64_t after_pos, bool invalidate, bool underflow)\n{\n    g_d5490.inc_guard_note_calls += 1u;\n"
    ),
    # wf_warp_eval_elif_cold (#elif inside inactive skip)
    (
        "    const bool cond_ok = wf_try_eval_if_flat(eng, eng->src + q + 4u, (uint32_t)(el_end - (q + 4u)), &ftrue)\n                             ? ftrue\n                             : (wf_pp_eval_if_cold(eng, q + 4u, el_end) != 0);\n",
        "    g_d5490.dir_elif_inactive += 1u;\n    const bool cond_ok = wf_try_eval_if_flat(eng, eng->src + q + 4u, (uint32_t)(el_end - (q + 4u)), &ftrue)\n                             ? ftrue\n                             : (wf_pp_eval_if_cold(eng, q + 4u, el_end) != 0);\n    if (cond_ok) g_d5490.elif_eval_true += 1u; else g_d5490.elif_eval_false += 1u;\n"
    ),
    # wf_handle_directive_slow_cold: stop_lex & directive counts by kind
    (
        "    else if (stops && eng->tile->count > eng->lex_start_count)\n    {\n        eng->lex_stopped_at_dir = true;\n        result = pos;\n    }\n",
        "    else if (stops && eng->tile->count > eng->lex_start_count)\n    {\n        g_d5490.handle_dir_stop_lex_total += 1u;\n        if (kind == DIR_DEFINE) g_d5490.stop_lex_define += 1u;\n        else if (kind == DIR_UNDEF) g_d5490.stop_lex_undef += 1u;\n        else if (kind == DIR_INCLUDE || kind == DIR_INCLUDE_NEXT) g_d5490.stop_lex_include += 1u;\n        else if (kind == DIR_PRAGMA) g_d5490.stop_lex_pragma += 1u;\n        else if (kind == DIR_LINE) g_d5490.stop_lex_line += 1u;\n        else g_d5490.stop_lex_other += 1u;\n        eng->lex_stopped_at_dir = true;\n        result = pos;\n    }\n"
    ),
    (
        "        switch (kind)\n        {\n            case DIR_ENDIF:\n",
        "        if (kind == DIR_NONE)\n        {\n            uint64_t p0 = pos + 1u;\n            while (p0 < next && (src[p0] == ' ' || src[p0] == '\\t' || src[p0] == '\\r')) p0 += 1u;\n            if (p0 >= next || src[p0] == '\\n' || (src[p0] == '/' && p0 + 1u < next && (src[p0 + 1u] == '/' || src[p0 + 1u] == '*')))\n                g_d5490.dir_empty_hash += 1u;\n            else\n                g_d5490.dir_other += 1u;\n        }\n        switch (kind)\n        {\n            case DIR_ENDIF:\n                g_d5490.dir_endif += 1u;\n"
    ),
    (
        "            case DIR_ELSE:\n                if (BUSTER_LIKELY(eng->inc_depth > 0u))\n",
        "            case DIR_ELSE:\n                if (is_elif) g_d5490.dir_elif_active += 1u; else g_d5490.dir_else += 1u;\n                if (BUSTER_LIKELY(eng->inc_depth > 0u))\n"
    ),
    (
        "            case DIR_ERROR:\n                eng->failed = true;\n",
        "            case DIR_ERROR:\n                g_d5490.dir_error += 1u;\n                eng->failed = true;\n"
    ),
    (
        "                if (nlen > 0u)\n                {\n                    wf_pp_define_full_cold(eng, ns, nlen, p, next);\n                }\n",
        "                if (nlen > 0u)\n                {\n                    g_d5490.dir_define += 1u;\n                    g_d5490.def_full_from_slow += 1u;\n                    wf_pp_define_full_cold(eng, ns, nlen, p, next);\n                }\n"
    ),
    (
        "                if (wf_is_macro_defined_src(eng, src + ns, (uint32_t)(p - ns)) == (kind == DIR_IFDEF))\n                {\n                    if (eng->pp_if_depth < 64u)\n",
        "                if (kind == DIR_IFDEF) g_d5490.dir_ifdef += 1u; else g_d5490.dir_ifndef += 1u;\n                const bool d5490_sc_ok = (wf_is_macro_defined_src(eng, src + ns, (uint32_t)(p - ns)) == (kind == DIR_IFDEF));\n                if (kind == DIR_IFDEF) { if (d5490_sc_ok) g_d5490.ifdef_true += 1u; else g_d5490.ifdef_false += 1u; }\n                else { if (d5490_sc_ok) g_d5490.ifndef_true += 1u; else g_d5490.ifndef_false += 1u; }\n                if (d5490_sc_ok)\n                {\n                    if (eng->pp_if_depth < 64u)\n"
    ),
    (
        "                if (BUSTER_UNLIKELY(eng->pp_if_counter_stop))\n                {\n                    // It read __COUNTER__ while text waits (#5317): stop at its '#', as #define does.\n                    eng->pp_if_counter_stop = false;\n                    eng->lex_stopped_at_dir = true;\n                    result = pos;\n                }\n                else if (cond != 0)\n",
        "                if (BUSTER_UNLIKELY(eng->pp_if_counter_stop))\n                {\n                    g_d5490.handle_dir_stop_lex_total += 1u;\n                    g_d5490.stop_lex_if_counter += 1u;\n                    // It read __COUNTER__ while text waits (#5317): stop at its '#', as #define does.\n                    eng->pp_if_counter_stop = false;\n                    eng->lex_stopped_at_dir = true;\n                    result = pos;\n                }\n                else if (cond != 0)\n                {\n                    g_d5490.dir_if += 1u; g_d5490.if_true += 1u;\n                    if (eng->pp_if_depth < 64u)\n"
    ),
    (
        "                else if (cond != 0)\n                {\n                    g_d5490.dir_if += 1u; g_d5490.if_true += 1u;\n                    if (eng->pp_if_depth < 64u)\n                {\n                    if (eng->pp_if_depth < 64u)\n",
        "                else if (cond != 0)\n                {\n                    g_d5490.dir_if += 1u; g_d5490.if_true += 1u;\n                    if (eng->pp_if_depth < 64u)\n"
    ),
    (
        "                else\n                {\n                    result = wf_warp_inactive_if(eng, next, len, 1u);\n                }\n                break;\n            }\n            case DIR_INCLUDE:\n            case DIR_INCLUDE_NEXT:\n                result = wf_pp_handle_include_cold(eng, q, next, kind == DIR_INCLUDE_NEXT);\n",
        "                else\n                {\n                    g_d5490.dir_if += 1u; g_d5490.if_false += 1u;\n                    result = wf_warp_inactive_if(eng, next, len, 1u);\n                }\n                break;\n            }\n            case DIR_INCLUDE:\n            case DIR_INCLUDE_NEXT:\n                if (kind == DIR_INCLUDE_NEXT) g_d5490.dir_include_next += 1u; else g_d5490.dir_include += 1u;\n                result = wf_pp_handle_include_cold(eng, q, next, kind == DIR_INCLUDE_NEXT);\n"
    ),
    (
        "                if (p > ns)\n                {\n                    wf_unregister_define(eng, src + ns, (uint32_t)(p - ns));\n                }\n",
        "                g_d5490.dir_undef += 1u;\n                if (p > ns)\n                {\n                    wf_unregister_define(eng, src + ns, (uint32_t)(p - ns));\n                }\n"
    ),
    (
        "            case DIR_PRAGMA:\n                wf_pp_handle_pragma_cold(eng, q, next);\n                break;\n            case DIR_LINE:\n                wf_pp_handle_line_cold(eng, q, next);\n",
        "            case DIR_PRAGMA:\n                g_d5490.dir_pragma += 1u;\n                wf_pp_handle_pragma_cold(eng, q, next);\n                break;\n            case DIR_LINE:\n                g_d5490.dir_line += 1u;\n                wf_pp_handle_line_cold(eng, q, next);\n"
    ),
    # wf_pp_tail_is_ws_or_comment instrumentation
    (
        "static inline bool wf_pp_tail_is_ws_or_comment(const uint8_t* src, uint64_t p, uint64_t line_end)\n{\n    bool result;\n    bool done = false;\n",
        "static inline bool wf_pp_tail_is_ws_or_comment(const uint8_t* src, uint64_t p, uint64_t line_end)\n{\n    g_d5490.tail_ws_calls += 1u;\n    bool d5490_saw_bc = false;\n    bool result;\n    bool done = false;\n"
    ),
    (
        "            if (src[p + 1u] == '/')\n            {\n                result = true;\n                done = true;\n                break;\n            }\n            if (src[p + 1u] == '*')\n            {\n                p += 2u;\n",
        "            if (src[p + 1u] == '/')\n            {\n                g_d5490.tail_ws_ret_true_lcmt += 1u;\n                result = true;\n                done = true;\n                break;\n            }\n            if (src[p + 1u] == '*')\n            {\n                d5490_saw_bc = true;\n                p += 2u;\n"
    ),
    (
        "                if (p + 1u >= line_end)\n                {\n                    result = false;\n                    done = true;\n                    break;\n                }\n                p += 2u;\n                continue;\n            }\n        }\n        result = false;\n        done = true;\n        break;\n    }\n    if (!done)\n    {\n        result = true;\n    }\n    return result;\n}\n",
        "                if (p + 1u >= line_end)\n                {\n                    g_d5490.tail_ws_ret_false += 1u;\n                    result = false;\n                    done = true;\n                    break;\n                }\n                p += 2u;\n                continue;\n            }\n        }\n        g_d5490.tail_ws_ret_false += 1u;\n        result = false;\n        done = true;\n        break;\n    }\n    if (!done)\n    {\n        if (d5490_saw_bc) g_d5490.tail_ws_ret_true_bcmt += 1u; else g_d5490.tail_ws_ret_true_ws += 1u;\n        result = true;\n    }\n    return result;\n}\n"
    ),
    # wf_try_eval_if_flat counters & escape reason classifier
    (
        "    // A short-circuited operand is skipped whole: the next round starts after its atom.\n    bool after_atom = false;\n",
        "    g_d5490.if_flat_calls += 1u;\n    const uint64_t d5490_nv_fail_before = g_d5490.if_name_val_ifx_fail;\n    // A short-circuited operand is skipped whole: the next round starts after its atom.\n    bool after_atom = false;\n"
    ),
    (
        "    return result;\n}\n\n#if BUSTER_WF_ENABLE_TRACE\n",
        "    if (result) { g_d5490.if_flat_ok += 1u; }\n    else { g_d5490.if_flat_fail += 1u; d5490_classify_if_escape(s, n, eng->dep_track, g_d5490.if_name_val_ifx_fail > d5490_nv_fail_before); }\n    return result;\n}\n\n#if BUSTER_WF_ENABLE_TRACE\n"
    ),
    # wf_tail_mask_ws_or_cmt caller counter for wf_pp_tail_is_ws_or_comment
    (
        "                        if (!done)\n                        {\n                            result = wf_pp_tail_is_ws_or_comment(p, first_nw, nl_off);\n                        }\n",
        "                        if (!done)\n                        {\n                            g_d5490.tail_ws_from_mask_fb += 1u;\n                            result = wf_pp_tail_is_ws_or_comment(p, first_nw, nl_off);\n                        }\n"
    ),
    # wf_handle_directive entry, loop, bursts, idioms, dispatch paths
    (
        "    const uint8_t* const src = eng->src;\n    bool running = true;\n    uint32_t def_streak = 0u;\n    uint32_t def_pf_rem = 0u;\n    while (running)\n    {\n        bool handled = false;\n",
        "    g_d5490.handle_dir_calls += 1u;\n    const uint8_t* const src = eng->src;\n    bool running = true;\n    uint32_t def_streak = 0u;\n    uint32_t def_pf_rem = 0u;\n    uint32_t d5490_mix_len = 0u;\n    uint32_t d5490_def_run = 0u;\n    uint64_t d5490_prev_ifndef_q = 0u;\n    uint32_t d5490_prev_ifndef_len = 0u;\n    bool d5490_prev_ifndef_hdr_top = false;\n    bool d5490_prev_was_ifndef_def = false;\n    while (running)\n    {\n        g_d5490.handle_dir_iters += 1u;\n        bool d5490_was_def = false;\n        bool d5490_was_ifndef = false;\n        bool d5490_matched_ifndef_def = false;\n        uint64_t d5490_cur_q = 0u;\n        uint32_t d5490_cur_nlen = 0u;\n        bool handled = false;\n"
    ),
    (
        "        if (BUSTER_UNLIKELY(hp < len && (src[hp] == ' ' || src[hp] == '\\t')))\n        {\n",
        "        if (BUSTER_UNLIKELY(hp < len && (src[hp] == ' ' || src[hp] == '\\t')))\n        {\n            g_d5490.handle_dir_hash_ws += 1u;\n"
    ),
    # #endif fast
    (
        "                        wf_cond_pop_endif_fast(eng, 'n');\n                        handled = true;\n",
        "                        wf_cond_pop_endif_fast(eng, 'n');\n                        g_d5490.dir_endif += 1u;\n                        g_d5490.disp_fast_endif += 1u;\n                        if (d5490_prev_was_ifndef_def) g_d5490.idiom_ifndef_define_endif += 1u;\n                        handled = true;\n"
    ),
    # #else / #elif fast
    (
        "                        pos = wf_warp_inactive_if(eng, after_line, len, src[hp + 2u]);\n                        handled = true;\n",
        "                        if (src[hp + 2u] == 's') { g_d5490.dir_else += 1u; g_d5490.disp_fast_else += 1u; }\n                        else { g_d5490.dir_elif_active += 1u; g_d5490.disp_fast_elif += 1u; }\n                        pos = wf_warp_inactive_if(eng, after_line, len, src[hp + 2u]);\n                        handled = true;\n"
    ),
    # #define stop_lex & prefetch bypass
    (
        "                        if (eng->tile->count > eng->lex_start_count)\n                        {\n                            eng->lex_stopped_at_dir = true;\n                            stop_lex = true;\n                            handled = true;\n                        }\n                        else\n                        {\n                            next_def_streak = def_streak + 1u;\n",
        "                        if (eng->tile->count > eng->lex_start_count)\n                        {\n                            g_d5490.handle_dir_stop_lex_total += 1u;\n                            g_d5490.stop_lex_define += 1u;\n                            eng->lex_stopped_at_dir = true;\n                            stop_lex = true;\n                            handled = true;\n                        }\n                        else\n                        {\n                            next_def_streak = def_streak + 1u;\n"
    ),
    (
        "                                if (!eng->batch_ident_persist || eng->hdr_rec_active)\n                                {\n                                    def_pf_rem = wf_prefetch_define_burst_leaf(eng, pos, hp);\n                                    if (def_pf_rem <= 1u)\n                                    {\n                                        next_def_streak = 0u;\n                                    }\n                                }\n                                else\n                                {\n                                    def_pf_rem = BUSTER_WF_DEF_BATCH_MAX;\n                                }\n",
        "                                if (!eng->batch_ident_persist || eng->hdr_rec_active)\n                                {\n                                    def_pf_rem = wf_prefetch_define_burst_leaf(eng, pos, hp);\n                                    g_d5490.def_pf_trigger_calls += 1u;\n                                    g_d5490.def_pf_lines_prefetched += def_pf_rem;\n                                    if (def_pf_rem <= 1u)\n                                    {\n                                        next_def_streak = 0u;\n                                    }\n                                }\n                                else\n                                {\n                                    g_d5490.def_pf_bypassed_persist += 1u;\n                                    def_pf_rem = BUSTER_WF_DEF_BATCH_MAX;\n                                }\n"
    ),
    # #define <=64B branches
    (
        "                                    if (nlen == nl_off)\n                                    {\n                                        wf_register_define_empty(eng, src + q, nlen);\n                                        pos = next;\n                                        handled = true;\n                                    }\n",
        "                                    if (nlen == nl_off)\n                                    {\n                                        g_d5490.dir_define += 1u; g_d5490.disp_fast_def_le64 += 1u;\n                                        g_d5490.def_kind_empty += 1u; g_d5490.def_fast_empty_eol += 1u;\n                                        d5490_was_def = true; d5490_cur_q = q; d5490_cur_nlen = nlen;\n                                        wf_register_define_empty(eng, src + q, nlen);\n                                        pos = next;\n                                        handled = true;\n                                    }\n"
    ),
    (
        "                                        if (vp_off >= nl_off || (src[q + vp_off] == '/' && wf_tail_mask_ws_or_cmt(src + q, v, m_ws, m_sl, vp_off, nl_off)))\n                                        {\n                                            wf_register_define_empty(eng, src + q, nlen);\n                                            pos = next;\n                                            handled = true;\n                                        }\n",
        "                                        if (vp_off >= nl_off || (src[q + vp_off] == '/' && wf_tail_mask_ws_or_cmt(src + q, v, m_ws, m_sl, vp_off, nl_off)))\n                                        {\n                                            g_d5490.dir_define += 1u; g_d5490.disp_fast_def_le64 += 1u;\n                                            g_d5490.def_kind_empty += 1u; g_d5490.def_fast_empty_ws_cmt += 1u;\n                                            d5490_was_def = true; d5490_cur_q = q; d5490_cur_nlen = nlen;\n                                            wf_register_define_empty(eng, src + q, nlen);\n                                            pos = next;\n                                            handled = true;\n                                        }\n"
    ),
    (
        "                                                if (fast_ok)\n                                                {\n                                                    wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);\n                                                    pos = next;\n                                                    handled = true;\n                                                }\n",
        "                                                if (fast_ok)\n                                                {\n                                                    g_d5490.dir_define += 1u; g_d5490.disp_fast_def_le64 += 1u;\n                                                    g_d5490.def_kind_1tok_int += 1u; g_d5490.def_fast_int_le64 += 1u;\n                                                    d5490_was_def = true; d5490_cur_q = q; d5490_cur_nlen = nlen;\n                                                    wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);\n                                                    pos = next;\n                                                    handled = true;\n                                                }\n"
    ),
    (
        "                                    if (!handled && BUSTER_LIKELY(line_ok))\n                                    {\n                                        wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);\n                                        pos = next;\n                                        handled = true;\n                                    }\n",
        "                                    if (!handled && BUSTER_LIKELY(line_ok))\n                                    {\n                                        g_d5490.dir_define += 1u; g_d5490.disp_fast_def_le64 += 1u;\n                                        g_d5490.def_full_from_le64 += 1u;\n                                        d5490_was_def = true; d5490_cur_q = q; d5490_cur_nlen = nlen;\n                                        wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);\n                                        pos = next;\n                                        handled = true;\n                                    }\n"
    ),
    # #define >64B branches
    (
        "                                // >64B #define (e.g. trailing comment or multi-line): avoid slow_cold bounce!\n                                const uint64_t next = wf_warp_directive_line(src, q + nlen, len);\n",
        "                                // >64B #define (e.g. trailing comment or multi-line): avoid slow_cold bounce!\n                                g_d5490.warp_dir_from_def_gt64 += 1u;\n                                const uint64_t next = wf_warp_directive_line(src, q + nlen, len);\n"
    ),
    (
        "                                        if (vp_off + vlen < 64u && wf_pp_tail_is_ws_or_comment(src, q + vp_off + vlen, line_end_no_nl))\n",
        "                                        if (vp_off + vlen < 64u && (g_d5490.tail_ws_from_def_gt64 += 1u, wf_pp_tail_is_ws_or_comment(src, q + vp_off + vlen, line_end_no_nl)))\n"
    ),
    (
        "                                            if (fast_ok)\n                                            {\n                                                wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);\n                                                pos = next;\n                                                handled = true;\n                                            }\n",
        "                                            if (fast_ok)\n                                            {\n                                                g_d5490.dir_define += 1u; g_d5490.disp_fast_def_gt64 += 1u;\n                                                g_d5490.def_kind_1tok_int += 1u; g_d5490.def_fast_int_gt64 += 1u;\n                                                d5490_was_def = true; d5490_cur_q = q; d5490_cur_nlen = nlen;\n                                                wf_register_define(eng, src + q, nlen, WF_TOK_INT, val);\n                                                pos = next;\n                                                handled = true;\n                                            }\n"
    ),
    (
        "                                if (!handled)\n                                {\n                                    wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);\n                                    pos = next;\n                                    handled = true;\n                                }\n",
        "                                if (!handled)\n                                {\n                                    g_d5490.dir_define += 1u; g_d5490.disp_fast_def_gt64 += 1u;\n                                    g_d5490.def_full_from_gt64 += 1u;\n                                    d5490_was_def = true; d5490_cur_q = q; d5490_cur_nlen = nlen;\n                                    wf_pp_define_full_cold(eng, q, nlen, q + nlen, next);\n                                    pos = next;\n                                    handled = true;\n                                }\n"
    ),
    (
        "                            if (!handled)\n                            {\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 1u);\n",
        "                            if (!handled)\n                            {\n                                g_d5490.disp_slow_from_def += 1u;\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 1u);\n"
    ),
    # #ifdef / #ifndef fast
    (
        "                                        const uint64_t next = q + nl_off + 1u;\n                                        const bool def = wf_is_macro_defined_src(eng, src + q, nlen);\n                                        if (is_ndef ? !def : def)\n",
        "                                        const uint64_t next = q + nl_off + 1u;\n                                        const bool def = wf_is_macro_defined_src(eng, src + q, nlen);\n                                        const bool d5490_tk = (is_ndef ? !def : def);\n                                        if (is_ndef) { g_d5490.dir_ifndef += 1u; g_d5490.disp_fast_ifndef += 1u; if (d5490_tk) { g_d5490.ifndef_true += 1u; d5490_was_ifndef = true; d5490_cur_q = q; d5490_cur_nlen = nlen; } else g_d5490.ifndef_false += 1u; }\n                                        else { g_d5490.dir_ifdef += 1u; g_d5490.disp_fast_ifdef += 1u; if (d5490_tk) g_d5490.ifdef_true += 1u; else g_d5490.ifdef_false += 1u; }\n                                        if (d5490_tk)\n"
    ),
    (
        "                            if (!handled)\n                            {\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 2u + is_ndef);\n",
        "                            if (!handled)\n                            {\n                                g_d5490.disp_slow_from_ifdef += 1u;\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 2u + is_ndef);\n"
    ),
    # #if 0 / #if 1 / #if expr fast
    (
        "                        if (memcmp(src + hp + 2u, \" 0\\n\", 3u) == 0)\n                        {\n                            pos = wf_warp_inactive_if(eng, hp + 5u, len, 1u);\n",
        "                        if (memcmp(src + hp + 2u, \" 0\\n\", 3u) == 0)\n                        {\n                            g_d5490.dir_if += 1u; g_d5490.disp_fast_if_0 += 1u; g_d5490.if_false += 1u;\n                            pos = wf_warp_inactive_if(eng, hp + 5u, len, 1u);\n"
    ),
    (
        "                        else if (memcmp(src + hp + 2u, \" 1\\n\", 3u) == 0)\n                        {\n                            if (eng->pp_if_depth < 64u)\n",
        "                        else if (memcmp(src + hp + 2u, \" 1\\n\", 3u) == 0)\n                        {\n                            g_d5490.dir_if += 1u; g_d5490.disp_fast_if_1 += 1u; g_d5490.if_true += 1u;\n                            if (eng->pp_if_depth < 64u)\n"
    ),
    (
        "                            if (BUSTER_UNLIKELY(eng->pp_if_counter_stop))\n                            {\n                                // It read __COUNTER__ while text waits (#5317): stop at its '#', as #define does.\n                                eng->pp_if_counter_stop = false;\n                                eng->lex_stopped_at_dir = true;\n                                stop_lex = true;\n                            }\n                            else if (cond_ok)\n",
        "                            if (BUSTER_UNLIKELY(eng->pp_if_counter_stop))\n                            {\n                                g_d5490.handle_dir_stop_lex_total += 1u;\n                                g_d5490.stop_lex_if_counter += 1u;\n                                // It read __COUNTER__ while text waits (#5317): stop at its '#', as #define does.\n                                eng->pp_if_counter_stop = false;\n                                eng->lex_stopped_at_dir = true;\n                                stop_lex = true;\n                            }\n                            else if (cond_ok)\n                            {\n                                g_d5490.dir_if += 1u; g_d5490.disp_fast_if_expr += 1u; g_d5490.if_true += 1u;\n"
    ),
    (
        "                            else if (cond_ok)\n                            {\n                                g_d5490.dir_if += 1u; g_d5490.disp_fast_if_expr += 1u; g_d5490.if_true += 1u;\n                            {\n",
        "                            else if (cond_ok)\n                            {\n                                g_d5490.dir_if += 1u; g_d5490.disp_fast_if_expr += 1u; g_d5490.if_true += 1u;\n"
    ),
    (
        "                            else\n                            {\n                                pos = wf_warp_inactive_if(eng, next, len, 1u);\n                                stop_lex = eng->lex_stopped_at_dir; // an #elif in the skip can stop the lex (#5317)\n                            }\n",
        "                            else\n                            {\n                                g_d5490.dir_if += 1u; g_d5490.disp_fast_if_expr += 1u; g_d5490.if_false += 1u;\n                                pos = wf_warp_inactive_if(eng, next, len, 1u);\n                                stop_lex = eng->lex_stopped_at_dir; // an #elif in the skip can stop the lex (#5317)\n                            }\n"
    ),
    # #undef fast
    (
        "                        if (eng->tile->count > eng->lex_start_count)\n                        {\n                            eng->lex_stopped_at_dir = true;\n                            stop_lex = true;\n                            handled = true;\n                        }\n                        else\n                        {\n                            uint64_t q = hp + 6u;\n",
        "                        if (eng->tile->count > eng->lex_start_count)\n                        {\n                            g_d5490.handle_dir_stop_lex_total += 1u;\n                            g_d5490.stop_lex_undef += 1u;\n                            eng->lex_stopped_at_dir = true;\n                            stop_lex = true;\n                            handled = true;\n                        }\n                        else\n                        {\n                            uint64_t q = hp + 6u;\n"
    ),
    (
        "                                        wf_unregister_define(eng, src + q, nlen);\n                                        pos = q + nl_off + 1u;\n                                        handled = true;\n",
        "                                        g_d5490.dir_undef += 1u; g_d5490.disp_fast_undef += 1u;\n                                        wf_unregister_define(eng, src + q, nlen);\n                                        pos = q + nl_off + 1u;\n                                        handled = true;\n"
    ),
    # slow_cold direct fallback + burst tracking at bottom of while (running)
    (
        "        if (!handled)\n        {\n            pos = wf_handle_directive_slow_cold(eng, pos, 0u, 0u, 0u);\n            stop_lex = eng->lex_stopped_at_dir || eng->failed;\n        }\n        const uint64_t clen = (uint64_t)eng->cur_src_end;\n        if (stop_lex || pos >= clen)\n        {\n            running = false;\n        }\n        else if (src[pos] == '\\n' && pos + 1u < clen && src[pos + 1u] == '#')\n        {\n            pos += 1u;\n        }\n        else if (src[pos] <= ' ')\n        {\n            const __m512i vsp = _mm512_set1_epi8(' ');\n",
        "        if (!handled)\n        {\n            g_d5490.disp_slow_direct += 1u;\n            pos = wf_handle_directive_slow_cold(eng, pos, 0u, 0u, 0u);\n            stop_lex = eng->lex_stopped_at_dir || eng->failed;\n        }\n        if (!stop_lex)\n        {\n            d5490_mix_len += 1u;\n            if (d5490_was_def)\n            {\n                d5490_def_run += 1u;\n                if (d5490_prev_ifndef_len > 0u && d5490_cur_nlen == d5490_prev_ifndef_len &&\n                    memcmp(src + d5490_cur_q, src + d5490_prev_ifndef_q, d5490_cur_nlen) == 0)\n                {\n                    g_d5490.idiom_ifndef_define += 1u;\n                    d5490_matched_ifndef_def = true;\n                    if (d5490_prev_ifndef_hdr_top) g_d5490.idiom_hdr_guard_top += 1u;\n                }\n            }\n            else\n            {\n                if (d5490_def_run > 0u) { d5490_record_def_streak(d5490_def_run); d5490_def_run = 0u; }\n            }\n            if (d5490_was_ifndef)\n            {\n                d5490_prev_ifndef_q = d5490_cur_q;\n                d5490_prev_ifndef_len = d5490_cur_nlen;\n                d5490_prev_ifndef_hdr_top = (eng->inc_depth > 0u && eng->pp_if_depth == eng->inc_stack[eng->inc_depth].if_depth_base + 1u);\n            }\n            else\n            {\n                d5490_prev_ifndef_len = 0u;\n                d5490_prev_ifndef_hdr_top = false;\n            }\n            d5490_prev_was_ifndef_def = d5490_matched_ifndef_def;\n        }\n        const uint64_t clen = (uint64_t)eng->cur_src_end;\n        if (stop_lex || pos >= clen)\n        {\n            if (stop_lex) g_d5490.burst_end_stop_lex += 1u;\n            else g_d5490.burst_end_eof += 1u;\n            running = false;\n        }\n        else if (src[pos] == '\\n' && pos + 1u < clen && src[pos + 1u] == '#')\n        {\n            g_d5490.burst_cont_1nl_hash += 1u;\n            pos += 1u;\n        }\n        else if (src[pos] <= ' ')\n        {\n            g_d5490.burst_end_ws_scan_loop += 1u;\n            const __m512i vsp = _mm512_set1_epi8(' ');\n"
    ),
    (
        "            if (scanning)\n            {\n                pos = clen;\n            }\n        }\n        else\n        {\n            running = src[pos] == '#';\n        }\n        def_streak = next_def_streak;\n        def_pf_rem = next_def_pf_rem;\n    }\n    return pos;\n}\n",
        "            if (scanning)\n            {\n                pos = clen;\n            }\n            if (running) g_d5490.burst_cont_ws_hash += 1u;\n            else if (pos >= clen) g_d5490.burst_end_eof += 1u;\n            else if (src[pos] == '/' && pos + 1u < clen && src[pos + 1u] == '/') g_d5490.burst_end_line_cmt += 1u;\n            else if (src[pos] == '/' && pos + 1u < clen && src[pos + 1u] == '*') g_d5490.burst_end_block_cmt += 1u;\n            else g_d5490.burst_end_code += 1u;\n        }\n        else\n        {\n            running = src[pos] == '#';\n            if (running) g_d5490.burst_cont_immediate_hash += 1u;\n            else if (src[pos] == '/' && pos + 1u < clen && src[pos + 1u] == '/') g_d5490.burst_end_line_cmt += 1u;\n            else if (src[pos] == '/' && pos + 1u < clen && src[pos + 1u] == '*') g_d5490.burst_end_block_cmt += 1u;\n            else g_d5490.burst_end_code += 1u;\n        }\n        def_streak = next_def_streak;\n        def_pf_rem = next_def_pf_rem;\n    }\n    if (d5490_def_run > 0u) d5490_record_def_streak(d5490_def_run);\n    if (d5490_mix_len > 0u) d5490_record_mix_burst(d5490_mix_len);\n    return pos;\n}\n"
    ),
])

# 2. c_wavefront_intern.c
patch("src/buster/compiler/c_wavefront_intern.c", [
    # wf_is_macro_defined_src
    (
        "        if (BUSTER_UNLIKELY(eng->pre_pool != NULL && (eng->inc_depth > 0u || eng->pre_capturing)))\n        {\n            wf_pre_note_tested_cold(eng, name, name_len, hash);\n        }\n        if (BUSTER_UNLIKELY(eng->hdr_rec_active))\n        {\n            if (hash == 0u)\n            {\n                hash = name_len <= 24u ? wf_hash_24_u32(name, name_len) : wf_hash_long(name, name_len);\n            }\n            wf_hdr_rec_dep_cold(eng, name, name_len, hash, res ? 2u : 0u, 0u);\n        }\n    }\n    return res;\n}\n\nBUSTER_WF_WARM_FE\nstatic bool wf_is_macro_defined(",
        "        g_d5490.isdef_calls += 1u;\n        if (res) g_d5490.isdef_true += 1u; else g_d5490.isdef_false += 1u;\n        if (BUSTER_UNLIKELY(eng->pre_pool != NULL && (eng->inc_depth > 0u || eng->pre_capturing)))\n        {\n            g_d5490.isdef_pre_note_calls += 1u;\n            wf_pre_note_tested_cold(eng, name, name_len, hash);\n        }\n        if (BUSTER_UNLIKELY(eng->hdr_rec_active))\n        {\n            g_d5490.isdef_hdr_rec_dep_calls += 1u;\n            if (hash == 0u)\n            {\n                hash = name_len <= 24u ? wf_hash_24_u32(name, name_len) : wf_hash_long(name, name_len);\n            }\n            wf_hdr_rec_dep_cold(eng, name, name_len, hash, res ? 2u : 0u, 0u);\n        }\n    }\n    return res;\n}\n\nBUSTER_WF_WARM_FE\nstatic bool wf_is_macro_defined("
    ),
    # wf_define_intern_fast
    (
        "    if (BUSTER_LIKELY((nlen - 9u) <= 15u))\n    {\n        const __m256i vk = wf_load_key24_src(name, nlen);\n",
        "    g_d5490.def_intern_calls += 1u;\n    if (BUSTER_LIKELY((nlen - 9u) <= 15u))\n    {\n        g_d5490.def_intern_t1m += 1u;\n        const __m256i vk = wf_load_key24_src(name, nlen);\n"
    ),
    (
        "        if (BUSTER_LIKELY((w0_hit | w1_hit) != 0u))\n        {\n            t1e = &setp->w[w1_hit];\n",
        "        if (BUSTER_LIKELY((w0_hit | w1_hit) != 0u))\n        {\n            g_d5490.def_intern_t1m_hit += 1u;\n            t1e = &setp->w[w1_hit];\n"
    ),
    (
        "                if (can_zc)\n                {\n                    eng->ident_str_off[new_id] = BUSTER_WF_IDENT_SRC_BIT | (uint32_t)src_off;\n                }\n                else\n                {\n                    const uint32_t soff = eng->str_pool_used;\n",
        "                if (can_zc)\n                {\n                    g_d5490.def_intern_t1m_ins_zc += 1u;\n                    eng->ident_str_off[new_id] = BUSTER_WF_IDENT_SRC_BIT | (uint32_t)src_off;\n                }\n                else\n                {\n                    g_d5490.def_intern_t1m_ins_pool += 1u;\n                    const uint32_t soff = eng->str_pool_used;\n"
    ),
    (
        "                t1e = wf_t1_intern_24_entry_cold(eng, nlen, vk, h64);\n",
        "                g_d5490.def_intern_t1m_cold += 1u;\n                t1e = wf_t1_intern_24_entry_cold(eng, nlen, vk, h64);\n"
    ),
    (
        "    else if (nlen >= 1u && nlen <= 8u)\n    {\n        const uint64_t k8 = wf_load_key8_src(name, nlen);\n",
        "    else if (nlen >= 1u && nlen <= 8u)\n    {\n        g_d5490.def_intern_t1s += 1u;\n        const uint64_t k8 = wf_load_key8_src(name, nlen);\n"
    ),
    (
        "        if (BUSTER_LIKELY(mh != 0u))\n        {\n            const uint32_t w = (uint32_t)_tzcnt_u32(mh);\n",
        "        if (BUSTER_LIKELY(mh != 0u))\n        {\n            g_d5490.def_intern_t1s_hit += 1u;\n            const uint32_t w = (uint32_t)_tzcnt_u32(mh);\n"
    ),
    (
        "            id = (uint32_t)wf_t1s_intern_8_cold(eng, nlen, k8, hash);\n",
        "            g_d5490.def_intern_t1s_cold += 1u;\n            id = (uint32_t)wf_t1s_intern_8_cold(eng, nlen, k8, hash);\n"
    ),
    (
        "    else if (nlen > 24u)\n    {\n        hash = wf_hash_long(name, nlen);\n",
        "    else if (nlen > 24u)\n    {\n        g_d5490.def_intern_l2 += 1u;\n        hash = wf_hash_long(name, nlen);\n"
    ),
    # wf_register_define
    (
        "    const bool persist = eng->batch_ident_persist;\n    const uint32_t id = wf_define_intern_fast(eng, name, name_len, !persist, &hash, &t1e, &t1_tagged);\n",
        "    g_d5490.reg_def_calls += 1u;\n    const bool persist = eng->batch_ident_persist;\n    if (persist) g_d5490.reg_def_persist_true += 1u;\n    const uint32_t id = wf_define_intern_fast(eng, name, name_len, !persist, &hash, &t1e, &t1_tagged);\n"
    ),
    (
        "        uint32_t mid = eng->macro_of_ident[id];\n        if (BUSTER_LIKELY(mid == 0u))\n        {\n",
        "        uint32_t mid = eng->macro_of_ident[id];\n        if (mid == 0u) g_d5490.reg_def_new_macro += 1u; else g_d5490.reg_def_redef_macro += 1u;\n        if (BUSTER_LIKELY(mid == 0u))\n        {\n"
    ),
    (
        "                wf_def_note_mac_mut_cold(eng, mid, id);\n",
        "                g_d5490.reg_def_note_mut_cold += 1u;\n                wf_def_note_mac_mut_cold(eng, mid, id);\n"
    ),
    (
        "                    wf_hdr_rec_mac_eff_cold(eng, id, name, name_len, val_kind == 0u ? 1u : 2u, (uint32_t)val_kind, val_data, dh);\n",
        "                    g_d5490.reg_def_hdr_rec_eff_cold += 1u;\n                    wf_hdr_rec_mac_eff_cold(eng, id, name, name_len, val_kind == 0u ? 1u : 2u, (uint32_t)val_kind, val_data, dh);\n"
    ),
    (
        "                    wf_def_bump_mac_ver_cold(eng, id);\n",
        "                    g_d5490.reg_def_bump_ver_cold += 1u;\n                    wf_def_bump_mac_ver_cold(eng, id);\n"
    ),
    (
        "                    wf_define_tag_name_cold(eng, name, name_len, hash, id, dyn);\n",
        "                    g_d5490.reg_def_tag_name_cold += 1u;\n                    wf_define_tag_name_cold(eng, name, name_len, hash, id, dyn);\n"
    ),
])

# 3. c_wavefront_pp.c
patch("src/buster/compiler/c_wavefront_pp.c", [
    # wf_pp_define_full_cold
    (
        "        if (id != 0u && id < BUSTER_WF_MAX_IDENTS)\n        {\n            const bool is_new_ident = (id > prev_id_cnt);\n",
        "        if (id != 0u && id < BUSTER_WF_MAX_IDENTS)\n        {\n            g_d5490.def_full_cold_total += 1u;\n            if (eng->macro_of_ident[id] == 0u) g_d5490.def_full_new_macro += 1u; else g_d5490.def_full_redef_macro += 1u;\n            const bool is_new_ident = (id > prev_id_cnt);\n"
    ),
    (
        "            if (raw_len == 0u)\n            {\n                m.mac_kind = WF_MAC_EMPTY;\n                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);\n",
        "            if (raw_len == 0u)\n            {\n                m.mac_kind = WF_MAC_EMPTY;\n                d5490_classify_def_full(src, after_name, line_end, m.mac_kind, 0u, m.flags);\n                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);\n"
    ),
    (
        "                if (raw_len >= 8u)\n                {\n                    // Single-load __LINE__ detector: 98% of bodies lack \"__\" so only 1 ZMM load + 1 vpcmpeqb executes!\n",
        "                if (raw_len >= 8u)\n                {\n                    g_d5490.def_full_line_scan_ge8 += 1u;\n                    // Single-load __LINE__ detector: 98% of bodies lack \"__\" so only 1 ZMM load + 1 vpcmpeqb executes!\n"
    ),
    (
        "                        if (BUSTER_UNLIKELY(cand != 0u))\n                        {\n                            const uint64_t mL = (uint64_t)_mm512_cmpeq_epi8_mask(v0, _mm512_set1_epi8('L'));\n",
        "                        if (BUSTER_UNLIKELY(cand != 0u))\n                        {\n                            g_d5490.def_full_line_scan_cand += 1u;\n                            const uint64_t mL = (uint64_t)_mm512_cmpeq_epi8_mask(v0, _mm512_set1_epi8('L'));\n"
    ),
    (
        "                    if (p == e || wf_pp_tail_is_ws_or_comment(src, p, e))\n",
        "                    if (p == e || (g_d5490.tail_ws_from_def_full_emp += 1u, wf_pp_tail_is_ws_or_comment(src, p, e)))\n"
    ),
    (
        "                                if (ok && wf_pp_tail_is_ws_or_comment(src, q2, e))\n",
        "                                if (ok && (g_d5490.tail_ws_from_def_full_int += 1u, wf_pp_tail_is_ws_or_comment(src, q2, e)))\n"
    ),
    (
        "                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);\n                const uint32_t mid = eng->macro_of_ident[id];\n                if (BUSTER_UNLIKELY(eng->batch_mode || eng->hdr_cache_enabled))\n                {\n                    const uint64_t dh = wf_hash_bytes64(src + after_name, (uint32_t)raw_len);\n",
        "                d5490_classify_def_full(src, after_name, line_end, m.mac_kind, m.single_kind, m.flags);\n                wf_pp_install_macro_hashed(eng, id, &m, is_new_ident, np, name_len, hash, t1e);\n                const uint32_t mid = eng->macro_of_ident[id];\n                if (BUSTER_UNLIKELY(eng->batch_mode || eng->hdr_cache_enabled))\n                {\n                    g_d5490.def_full_batch_hash += 1u;\n                    const uint64_t dh = wf_hash_bytes64(src + after_name, (uint32_t)raw_len);\n"
    ),
    (
        "                        wf_hdr_rec_mac_eff_cold(eng, id, np, name_len, 3u, (uint32_t)after_name, (uint32_t)raw_len, dh);\n",
        "                        g_d5490.def_full_hdr_rec_eff += 1u;\n                        wf_hdr_rec_mac_eff_cold(eng, id, np, name_len, 3u, (uint32_t)after_name, (uint32_t)raw_len, dh);\n"
    ),
    # wf_pp_detect_guard_cold
    (
        "static uint32_t wf_pp_detect_guard_cold(const WfEngine* eng, uint32_t start, uint32_t end, uint32_t* out_off)\n{\n",
        "static uint32_t wf_pp_detect_guard_cold(const WfEngine* eng, uint32_t start, uint32_t end, uint32_t* out_off)\n{\n    g_d5490.inc_detect_guard_calls += 1u;\n"
    ),
    # wf_pp_push_cached_hdr_cold
    (
        "static uint64_t wf_pp_push_cached_hdr_cold(WfEngine* eng, int32_t hit, uint32_t dir_idx, uint64_t resume_pos, bool allow_replay)\n{\n    uint64_t result;\n",
        "static uint64_t wf_pp_push_cached_hdr_cold(WfEngine* eng, int32_t hit, uint32_t dir_idx, uint64_t resume_pos, bool allow_replay)\n{\n    g_d5490.inc_push_cached_calls += 1u;\n    uint64_t result;\n"
    ),
    (
        "        result = resume_pos;\n    }\n    else\n    {\n        if (ce->guard_id != 0u)\n",
        "        g_d5490.inc_push_cached_guard_skip += 1u;\n        result = resume_pos;\n    }\n    else\n    {\n        if (ce->guard_id != 0u)\n"
    ),
    (
        "                result = resume_pos;\n                done = true;\n            }\n            else\n            {\n                if (BUSTER_UNLIKELY(eng->hdr_rec_active))\n                {\n                    wf_hdr_rec_dep_id_cold(eng, ce->guard_id, 0u, 0u);\n",
        "                g_d5490.inc_push_cached_guard_skip += 1u;\n                result = resume_pos;\n                done = true;\n            }\n            else\n            {\n                if (BUSTER_UNLIKELY(eng->hdr_rec_active))\n                {\n                    wf_hdr_rec_dep_id_cold(eng, ce->guard_id, 0u, 0u);\n"
    ),
    (
        "                eng->cur_src_start = ce->src_start;\n                eng->cur_src_end = ce->src_end;\n",
        "                g_d5490.inc_push_cached_entered += 1u;\n                eng->cur_src_start = ce->src_start;\n                eng->cur_src_end = ce->src_end;\n"
    ),
    # wf_pp_handle_include_impl_cold
    (
        "static uint64_t wf_pp_handle_include_impl_cold(WfEngine* eng, uint64_t q, uint64_t next, bool is_next)\n{\n    uint64_t result = next;\n",
        "static uint64_t wf_pp_handle_include_impl_cold(WfEngine* eng, uint64_t q, uint64_t next, bool is_next)\n{\n    g_d5490.inc_calls += 1u;\n    if (is_next) g_d5490.inc_is_next += 1u;\n    uint64_t result = next;\n"
    ),
    (
        "        if (src[p] == '\"' || src[p] == '<')\n        {\n            is_angled = (src[p] == '<');\n",
        "        if (src[p] == '\"' || src[p] == '<')\n        {\n            is_angled = (src[p] == '<');\n            if (is_angled) g_d5490.inc_angled += 1u; else g_d5490.inc_quoted += 1u;\n"
    ),
    (
        "            // Computed `#include MACRO`: macro-expand the rest of the line!\n",
        "            g_d5490.inc_computed += 1u;\n            // Computed `#include MACRO`: macro-expand the rest of the line!\n"
    ),
    (
        "                    if (ahit >= 0)\n                    {\n                        result = wf_pp_push_cached_hdr_cold(eng, ahit, eng->hdr_cache[ahit].dir_idx, next, true);\n                        done = true;\n                    }\n",
        "                    if (ahit >= 0)\n                    {\n                        g_d5490.inc_hit_ang_cache += 1u;\n                        result = wf_pp_push_cached_hdr_cold(eng, ahit, eng->hdr_cache[ahit].dir_idx, next, true);\n                        done = true;\n                    }\n"
    ),
    (
        "                        for (uint32_t pr = 0u; pr < 32u; pr += 1u)\n                        {\n                            const uint16_t eidx = ht[vslot];\n",
        "                        for (uint32_t pr = 0u; pr < 32u; pr += 1u)\n                        {\n                            g_d5490.inc_vfs_inline_probes += 1u;\n                            const uint16_t eidx = ht[vslot];\n"
    ),
    (
        "                                vhit = (int32_t)(eidx - 1u);\n                                break;\n",
        "                                g_d5490.inc_hit_vfs_inline += 1u;\n                                vhit = (int32_t)(eidx - 1u);\n                                break;\n"
    ),
    (
        "                    if (BUSTER_UNLIKELY(vhit < 0))\n                    {\n                        fd = wf_pp_open_or_vfs_cold(\n                            eng, is_abs, is_quoted_rel, start_d, cp, slash, dir_ptr, dir_len, cdh, name, nlen, nhash,\n                            resolved, (uint32_t)sizeof(resolved), &dir_idx, &canon_id, &vhit);\n                    }\n",
        "                    if (vhit >= 0 && (is_abs || is_next)) { g_d5490.inc_hit_vfs_cold_ht += 1u; }\n                    if (BUSTER_UNLIKELY(vhit < 0))\n                    {\n                        g_d5490.inc_vfs_miss_open_call += 1u;\n                        fd = wf_pp_open_or_vfs_cold(\n                            eng, is_abs, is_quoted_rel, start_d, cp, slash, dir_ptr, dir_len, cdh, name, nlen, nhash,\n                            resolved, (uint32_t)sizeof(resolved), &dir_idx, &canon_id, &vhit);\n                        if (vhit >= 0) g_d5490.inc_open_resolved_vfs += 1u;\n                        else if (fd >= 0) g_d5490.inc_open_disk_fd += 1u;\n                    }\n"
    ),
    (
        "                            if (hhit >= 0)\n                            {\n                                result = wf_pp_push_cached_hdr_cold(eng, hhit, ve->dir_idx, next, !is_next);\n                                done = true;\n                            }\n",
        "                            if (hhit >= 0)\n                            {\n                                g_d5490.inc_act_hdr_ino_cached += 1u;\n                                result = wf_pp_push_cached_hdr_cold(eng, hhit, ve->dir_idx, next, !is_next);\n                                done = true;\n                            }\n"
    ),
    (
        "                                result = next;\n                                done = true;\n                            }\n                        }\n                        if (!done && !is_next && wf_hdr_replay_on(eng) && !eng->pp_deferred_macro)\n",
        "                                g_d5490.inc_act_vfs_guard_skip += 1u;\n                                result = next;\n                                done = true;\n                            }\n                        }\n                        if (!done && !is_next && wf_hdr_replay_on(eng) && !eng->pp_deferred_macro)\n"
    ),
    (
        "                            if (wf_cond_hdr_try_cold(eng, ve->dev, ve->ino, ve->src_start, ve->src_end, ve->path_off, ve->path_len, ve->dir_idx, next, false, &cpos))\n                            {\n                                result = cpos;\n                                done = true;\n                            }\n                            else\n                            {\n                                const WfHdrVariant* const rv = wf_hdr_try_match_cold(eng, ve->dev, ve->ino, ve->dir_idx);\n                                if (rv != NULL)\n                                {\n                                    eng->hdr_replay_var = rv;\n                                    eng->lex_stopped_at_dir = true;\n                                    result = next;\n                                    done = true;\n                                }\n                                else if (wf_cond_hdr_try_cold(eng, ve->dev, ve->ino, ve->src_start, ve->src_end, ve->path_off, ve->path_len, ve->dir_idx, next, true, &cpos))\n                                {\n                                    result = cpos;\n                                    done = true;\n                                }\n                            }\n",
        "                            if (wf_cond_hdr_try_cold(eng, ve->dev, ve->ino, ve->src_start, ve->src_end, ve->path_off, ve->path_len, ve->dir_idx, next, false, &cpos))\n                            {\n                                g_d5490.inc_act_cond_hdr_replay += 1u;\n                                result = cpos;\n                                done = true;\n                            }\n                            else\n                            {\n                                const WfHdrVariant* const rv = wf_hdr_try_match_cold(eng, ve->dev, ve->ino, ve->dir_idx);\n                                if (rv != NULL)\n                                {\n                                    g_d5490.inc_act_hdr_var_replay += 1u;\n                                    eng->hdr_replay_var = rv;\n                                    eng->lex_stopped_at_dir = true;\n                                    result = next;\n                                    done = true;\n                                }\n                                else if (wf_cond_hdr_try_cold(eng, ve->dev, ve->ino, ve->src_start, ve->src_end, ve->path_off, ve->path_len, ve->dir_idx, next, true, &cpos))\n                                {\n                                    g_d5490.inc_act_cond_hdr_replay += 1u;\n                                    result = cpos;\n                                    done = true;\n                                }\n                            }\n"
    ),
    (
        "                            eng->cur_src_start = ve->src_start;\n                            eng->cur_src_end = ve->src_end;\n",
        "                            g_d5490.inc_act_vfs_push_enter += 1u;\n                            eng->cur_src_start = ve->src_start;\n                            eng->cur_src_end = ve->src_end;\n"
    ),
    (
        "                            const uint64_t rpos = wf_pp_push_fd_cold(eng, fd, resolved, dir_idx, next, !is_next, &pushed_hdr_idx);\n",
        "                            g_d5490.inc_act_fd_push_enter += 1u;\n                            const uint64_t rpos = wf_pp_push_fd_cold(eng, fd, resolved, dir_idx, next, !is_next, &pushed_hdr_idx);\n"
    ),
    # wf_pp_pop_include_cold
    (
        "static bool wf_pp_pop_include_cold(WfEngine* eng)\n{\n    bool result;\n",
        "static bool wf_pp_pop_include_cold(WfEngine* eng)\n{\n    g_d5490.inc_pop_calls += 1u;\n    bool result;\n"
    ),
    # wf_pp_eval_if_cold
    (
        "static int64_t wf_pp_eval_if_cold(WfEngine* eng, uint64_t p, uint64_t end)\n{\n    const uint32_t counter = eng->pp_counter;\n",
        "static int64_t wf_pp_eval_if_cold(WfEngine* eng, uint64_t p, uint64_t end)\n{\n    g_d5490.if_cold_calls += 1u;\n    const uint32_t counter = eng->pp_counter;\n"
    ),
    # wf_pp_if_name_value
    (
        "static bool wf_pp_if_name_value(WfEngine* eng, const uint8_t* s, uint32_t ns, uint32_t len, uint32_t* io_i, uint32_t n, int64_t* out_val)\n{\n    bool ok = wf_try_get_macro_int_exact(eng, s + ns, len, out_val);\n    if (!ok && eng->has_defines)\n",
        "static bool wf_pp_if_name_value(WfEngine* eng, const uint8_t* s, uint32_t ns, uint32_t len, uint32_t* io_i, uint32_t n, int64_t* out_val)\n{\n    g_d5490.if_name_val_calls += 1u;\n    bool ok = wf_try_get_macro_int_exact(eng, s + ns, len, out_val);\n    if (ok) g_d5490.if_name_val_exact_hit += 1u;\n    if (!ok && eng->has_defines)\n"
    ),
    (
        "            if (ok)\n            {\n                *out_val = r.v;\n                *io_i = end;\n            }\n        }\n    }\n    return ok;\n}\n",
        "            if (ok)\n            {\n                g_d5490.if_name_val_ifx_ok += 1u;\n                *out_val = r.v;\n                *io_i = end;\n            }\n        }\n        if (!ok) g_d5490.if_name_val_ifx_fail += 1u;\n    }\n    return ok;\n}\n"
    ),
])

# 4. wf_cc.c: dump report right before _exit(0)
patch("tools/wavefront/wf_cc.c", [
    (
        "                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    _exit(0);\n",
        "                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    d5490_dump_report();\n                    _exit(0);\n"
    ),
])
