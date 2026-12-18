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
            raise RuntimeError(f"{relpath} repl #{idx}: expected 1 match, found {c}\n---OLD---\n{old[:200]}")
        s = s.replace(old, new, 1)
    with open(p, "w") as f:
        f.write(s)
    print(f"PATCHED {relpath} ({len(repls)} hooks)")

# 1. c_wavefront_lex.c
patch("src/buster/compiler/c_wavefront_lex.c", [
    # Include probe header
    (
        "#include <buster/compiler/c_wavefront_base.h>\n",
        "#include <buster/compiler/c_wavefront_base.h>\n#include \"probe_lex_v35a.h\"\n"
    ),
    # wf_warp_inactive_if entry + loop counters + mark skipped bytes
    (
        "    bool in_bc = false;\n    bool done = false;\n",
        "    g_v35a.skip_if_calls += 1u;\n    bool in_bc = false;\n    bool done = false;\n"
    ),
    (
        "                if ((lo | hi) == 0u)\n                {\n                    bc_pos += 128u;\n                    continue;\n                }\n                const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);\n                pos = bc_pos + off + 2u;\n                in_bc = false;\n",
        "                g_v35a.skip_if_bc_warp_blocks128 += 1u;\n                if ((lo | hi) == 0u)\n                {\n                    bc_pos += 128u;\n                    continue;\n                }\n                const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);\n                pos = bc_pos + off + 2u;\n                in_bc = false;\n"
    ),
    (
        "        const uint64_t overlaps = pairs & ((pairs >> 1) | (UINT64_C(1) << 63));\n        if (BUSTER_LIKELY((overlaps | stops) == 0u))\n        {\n            in_bc = (opens > closes);\n            pos += 64u;\n            continue;\n        }\n",
        "        g_v35a.skip_if_blocks64 += 1u;\n        const uint64_t overlaps = pairs & ((pairs >> 1) | (UINT64_C(1) << 63));\n        if (BUSTER_LIKELY((overlaps | stops) == 0u))\n        {\n            g_v35a.skip_if_fast_blocks64 += 1u;\n            in_bc = (opens > closes);\n            pos += 64u;\n            continue;\n        }\n        g_v35a.skip_if_event_blocks64 += 1u;\n"
    ),
    (
        "            if (((line_stops >> b) & 1u) != 0u)\n            {\n",
        "            if (((line_stops >> b) & 1u) != 0u)\n            {\n                g_v35a.skip_if_line_stops += 1u;\n                if (src[hpos] != '/') g_v35a.skip_if_quotes_in_line_stops += 1u;\n"
    ),
    (
        "            remaining = ev & (ev - 1u);\n            uint64_t q = hpos + 1u;\n",
        "            g_v35a.skip_if_hashes += 1u;\n            remaining = ev & (ev - 1u);\n            uint64_t q = hpos + 1u;\n"
    ),
    (
        "    const uint64_t out_pos = pos < len ? pos : len;\n#if BUSTER_WF_ENABLE_TRACE\n",
        "    const uint64_t out_pos = pos < len ? pos : len;\n    v35a_mark_range(start_pos, out_pos, V35A_BC_SKIP);\n#if BUSTER_WF_ENABLE_TRACE\n"
    ),
    # wf_handle_directive_slow_cold: mark [pos, next) as directive bytes whenever consumed
    (
        "    return result;\n}\n\nstatic inline bool wf_pp_tail_is_ws_or_comment",
        "    if (!rewritten && !eng->lex_stopped_at_dir && !eng->failed)\n    {\n        v35a_mark_range(pos, next, V35A_BC_DIR);\n    }\n    return result;\n}\n\nstatic inline bool wf_pp_tail_is_ws_or_comment"
    ),
    # wf_handle_directive: record dir_start + mark fast-path directive lines & inter-directive ws
    (
        "    while (running)\n    {\n        bool handled = false;\n",
        "    while (running)\n    {\n        const uint64_t p2_dir_start = pos;\n        bool p2_dir_marked = false;\n        bool handled = false;\n"
    ),
    # #endif fast
    (
        "                        wf_cond_pop_endif_fast(eng, 'n');\n                        handled = true;\n",
        "                        wf_cond_pop_endif_fast(eng, 'n');\n                        v35a_mark_range(p2_dir_start, pos, V35A_BC_DIR);\n                        p2_dir_marked = true;\n                        handled = true;\n"
    ),
    # #else / #elif fast
    (
        "                        const uint64_t after_line = (src[hp + 2u] == 's' && src[hp + 4u] == '\\n')\n                                                        ? (hp + 5u)\n                                                        : wf_skip_dir_line_end_fast(src, hp + 4u, len);\n                        pos = wf_warp_inactive_if(eng, after_line, len, src[hp + 2u]);\n                        handled = true;\n",
        "                        const uint64_t after_line = (src[hp + 2u] == 's' && src[hp + 4u] == '\\n')\n                                                        ? (hp + 5u)\n                                                        : wf_skip_dir_line_end_fast(src, hp + 4u, len);\n                        v35a_mark_range(p2_dir_start, after_line, V35A_BC_DIR);\n                        p2_dir_marked = true;\n                        pos = wf_warp_inactive_if(eng, after_line, len, src[hp + 2u]);\n                        handled = true;\n"
    ),
    # #define fast (all handled branches before slow_cold fallback at line 3685)
    (
        "                            if (!handled)\n                            {\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 1u);\n                                stop_lex = eng->lex_stopped_at_dir || eng->failed;\n                                handled = true;\n                            }\n",
        "                            if (handled && !stop_lex && pos > p2_dir_start)\n                            {\n                                v35a_mark_range(p2_dir_start, pos, V35A_BC_DIR);\n                                p2_dir_marked = true;\n                            }\n                            if (!handled)\n                            {\n                                pos = wf_handle_directive_slow_cold(eng, pos, q, 0u, 1u);\n                                stop_lex = eng->lex_stopped_at_dir || eng->failed;\n                                p2_dir_marked = true;\n                                handled = true;\n                            }\n"
    ),
    # #ifdef / #ifndef fast
    (
        "                                        const uint64_t next = q + nl_off + 1u;\n                                        const bool def = wf_is_macro_defined_src(eng, src + q, nlen);\n",
        "                                        const uint64_t next = q + nl_off + 1u;\n                                        v35a_mark_range(p2_dir_start, next, V35A_BC_DIR);\n                                        p2_dir_marked = true;\n                                        const bool def = wf_is_macro_defined_src(eng, src + q, nlen);\n"
    ),
    # #if 0 / #if 1 / #if general fast
    (
        "                        if (memcmp(src + hp + 2u, \" 0\\n\", 3u) == 0)\n                        {\n                            pos = wf_warp_inactive_if(eng, hp + 5u, len, 1u);\n",
        "                        if (memcmp(src + hp + 2u, \" 0\\n\", 3u) == 0)\n                        {\n                            v35a_mark_range(p2_dir_start, hp + 5u, V35A_BC_DIR);\n                            p2_dir_marked = true;\n                            pos = wf_warp_inactive_if(eng, hp + 5u, len, 1u);\n"
    ),
    (
        "                        else if (memcmp(src + hp + 2u, \" 1\\n\", 3u) == 0)\n                        {\n                            if (eng->pp_if_depth < 64u)\n",
        "                        else if (memcmp(src + hp + 2u, \" 1\\n\", 3u) == 0)\n                        {\n                            v35a_mark_range(p2_dir_start, hp + 5u, V35A_BC_DIR);\n                            p2_dir_marked = true;\n                            if (eng->pp_if_depth < 64u)\n"
    ),
    (
        "                            else if (cond_ok)\n                            {\n                                if (eng->pp_if_depth < 64u)\n",
        "                            else if (cond_ok)\n                            {\n                                v35a_mark_range(p2_dir_start, next, V35A_BC_DIR);\n                                p2_dir_marked = true;\n                                if (eng->pp_if_depth < 64u)\n"
    ),
    (
        "                            else\n                            {\n                                pos = wf_warp_inactive_if(eng, next, len, 1u);\n                                stop_lex = eng->lex_stopped_at_dir; // an #elif in the skip can stop the lex (#5317)\n                            }\n",
        "                            else\n                            {\n                                v35a_mark_range(p2_dir_start, next, V35A_BC_DIR);\n                                p2_dir_marked = true;\n                                pos = wf_warp_inactive_if(eng, next, len, 1u);\n                                stop_lex = eng->lex_stopped_at_dir; // an #elif in the skip can stop the lex (#5317)\n                            }\n"
    ),
    # #undef fast
    (
        "                                        wf_unregister_define(eng, src + q, nlen);\n                                        pos = q + nl_off + 1u;\n                                        handled = true;\n",
        "                                        wf_unregister_define(eng, src + q, nlen);\n                                        pos = q + nl_off + 1u;\n                                        v35a_mark_range(p2_dir_start, pos, V35A_BC_DIR);\n                                        p2_dir_marked = true;\n                                        handled = true;\n"
    ),
    # Inter-directive whitespace in wf_handle_directive
    (
        "        const uint64_t clen = (uint64_t)eng->cur_src_end;\n        if (stop_lex || pos >= clen)\n        {\n            running = false;\n        }\n        else if (src[pos] == '\\n' && pos + 1u < clen && src[pos + 1u] == '#')\n        {\n            pos += 1u;\n        }\n        else if (src[pos] <= ' ')\n        {\n",
        "        (void)p2_dir_marked;\n        const uint64_t clen = (uint64_t)eng->cur_src_end;\n        const uint64_t p2_ws_start = pos;\n        if (stop_lex || pos >= clen)\n        {\n            running = false;\n        }\n        else if (src[pos] == '\\n' && pos + 1u < clen && src[pos + 1u] == '#')\n        {\n            pos += 1u;\n            v35a_mark_range(p2_ws_start, pos, V35A_BC_WS);\n            g_v35a.dir_inter_ws_bytes += 1u;\n        }\n        else if (src[pos] <= ' ')\n        {\n"
    ),
    (
        "            if (scanning)\n            {\n                pos = clen;\n            }\n        }\n",
        "            if (scanning)\n            {\n                pos = clen;\n            }\n            v35a_mark_range(p2_ws_start, pos, V35A_BC_WS);\n            g_v35a.dir_inter_ws_bytes += (pos - p2_ws_start);\n        }\n"
    ),
    # wf_consume_special_rare
    (
        "    else if (c0 == '\"')\n    {\n        const uint64_t end = wf_scan_string(src, pos, len);\n",
        "    else if (c0 == '\"')\n    {\n        const uint64_t end = wf_scan_string(src, pos, len);\n        v35a_mark_range(pos, end, V35A_BC_STR);\n        g_v35a.str_rare_bytes += (end - pos);\n"
    ),
    (
        "    else if (c0 == '\\'')\n    {\n        next = wf_lex_char_warm(eng, pos);\n    }\n    else if (c0 == '/' && src[pos + 1u] == '/')\n    {\n        next = wf_warp_line(src, pos + 2u, len);\n    }\n    else if (c0 == '/')\n    {\n        const bool is_eq = (src[pos + 1u] == '=');\n",
        "    else if (c0 == '\\'')\n    {\n        next = wf_lex_char_warm(eng, pos);\n        v35a_mark_range(pos, next, V35A_BC_STR);\n        g_v35a.char_rare_bytes += (next - pos);\n    }\n    else if (c0 == '/' && src[pos + 1u] == '/')\n    {\n        next = wf_warp_line(src, pos + 2u, len);\n        v35a_mark_line_cmt(src, pos, next);\n    }\n    else if (c0 == '/')\n    {\n        const bool is_eq = (src[pos + 1u] == '=');\n        v35a_mark_range(pos, pos + (is_eq ? 2u : 1u), V35A_BC_ACTIVE);\n"
    ),
    (
        "    else if (c0 == '\\\\' && (src[pos + 1u] == '\\n' || (src[pos + 1u] == '\\r' && src[pos + 2u] == '\\n')))\n    {\n        next = wf_splice_join_tokens_cold(eng, pos, pos + (src[pos + 1u] == '\\r' ? 3u : 2u));\n    }\n    else\n    {\n        wf_lex_stray_cold(eng, pos);\n    }\n",
        "    else if (c0 == '\\\\' && (src[pos + 1u] == '\\n' || (src[pos + 1u] == '\\r' && src[pos + 2u] == '\\n')))\n    {\n        next = wf_splice_join_tokens_cold(eng, pos, pos + (src[pos + 1u] == '\\r' ? 3u : 2u));\n        if (next >= pos) { v35a_mark_range(pos, next, V35A_BC_WS); g_v35a.splice_bytes += (next - pos); }\n        else { v35a_rewind(next, pos, &g_v35a.rewind_splice_bytes); }\n    }\n    else\n    {\n        wf_lex_stray_cold(eng, pos);\n        v35a_mark_range(pos, next, V35A_BC_ACTIVE);\n    }\n"
    ),
    # wf_lex_try_raw_bytes_cold: track calls, hits, false positives, raw src bytes
    (
        "static bool wf_lex_try_raw_bytes_cold(WfEngine* eng, uint32_t checked, uint32_t limit)\n{\n    bool result;\n",
        "static bool wf_lex_try_raw_bytes_cold(WfEngine* eng, uint32_t checked, uint32_t limit)\n{\n    g_v35a.raw_probe_calls += 1u;\n    const uint64_t p2_raw_start = eng->lex_pos;\n    bool result;\n"
    ),
    (
        "                                tile->count = count;\n                                eng->lex_pos = (uint64_t)(p - src);\n                                result = true;\n",
        "                                tile->count = count;\n                                eng->lex_pos = (uint64_t)(p - src);\n                                v35a_mark_raw_bytes(src, p2_raw_start, eng->lex_pos, hex);\n                                if (hex) g_v35a.raw_probe_hits_hex += 1u; else g_v35a.raw_probe_hits_dec += 1u;\n                                result = true;\n"
    ),
    (
        "    return result;\n}\n\n// Whether token `t` and the bytes at `next`",
        "    if (!result) g_v35a.raw_probe_false_pos += 1u;\n    return result;\n}\n\n// Whether token `t` and the bytes at `next`"
    ),
    # wf_lex_tile_core main loop hooks
    (
        "    while (pos < len && count < limit)\n    {\n        // Note: eng->src has BUSTER_WF_SRC_PAD (256) zero bytes after len; 0x00 maps to cls=0 (ws=1, special=0).\n",
        "    while (pos < len && count < limit)\n    {\n        g_v35a.iter_total += 1u;\n        const uint64_t p2_chunk_pos = pos;\n        const uint32_t p2_avail = (len - pos) >= 64u ? 64u : (uint32_t)(len - pos);\n        uint64_t p2_bc_m = 0u;\n        uint64_t p2_lc_m = 0u;\n        uint64_t p2_bc_start = 0u;\n        // Note: eng->src has BUSTER_WF_SRC_PAD (256) zero bytes after len; 0x00 maps to cls=0 (ws=1, special=0).\n"
    ),
    (
        "        uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);\n        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);\n        uint64_t hi_mask = (uint64_t)_mm512_movepi8_mask(cls);\n",
        "        uint64_t ws = (uint64_t)_mm512_testn_epi8_mask(cls, cls);\n        const uint64_t p2_ws_orig = ws;\n        uint64_t word = (uint64_t)_mm512_mask_cmple_epu8_mask((__mmask64)~ws, cls, v2);\n        uint64_t hi_mask = (uint64_t)_mm512_movepi8_mask(cls);\n        const bool p2_had_hi = (hi_mask != 0u);\n"
    ),
    # word == ~0 all-word path
    (
        "                    out_len[count - 1u] = nl < 255u ? (uint8_t)nl : 255u;\n                    prev_len = 0u;\n                    continue;\n",
        "                    out_len[count - 1u] = nl < 255u ? (uint8_t)nl : 255u;\n                    prev_len = 0u;\n                    g_v35a.iter_full64_all_word += 1u;\n                    v35a_mark_range(p2_chunk_pos, pos < len ? pos : len, V35A_BC_ACTIVE);\n                    continue;\n"
    ),
    (
        "            pos += 64u;\n            continue;\n        }\n        else\n",
        "            g_v35a.iter_full64_all_word += 1u;\n            v35a_mark_range(p2_chunk_pos, p2_chunk_pos + p2_avail, V35A_BC_ACTIVE);\n            pos += 64u;\n            continue;\n        }\n        else\n"
    ),
    # In-block comment absorption inside hi_mask != 0
    (
        "        if (BUSTER_UNLIKELY(hi_mask != 0u))\n        {\n",
        "        if (BUSTER_UNLIKELY(hi_mask != 0u))\n        {\n            g_v35a.emit_hi_mask_nonzero += 1u;\n"
    ),
    (
        "                    const uint64_t cm = (last - first) | last;\n                    masked |= cm;\n",
        "                    const uint64_t cm = (last - first) | last;\n                    p2_bc_m |= cm;\n                    g_v35a.inblock_bc_absorbed += 1u;\n                    masked |= cm;\n"
    ),
    (
        "                    const uint64_t cm = _blsi_u64(nla) - first;\n                    masked |= cm;\n",
        "                    const uint64_t cm = _blsi_u64(nla) - first;\n                    p2_lc_m |= cm;\n                    g_v35a.inblock_lc_absorbed += 1u;\n                    masked |= cm;\n"
    ),
    # hi_mask != 0 after in-block absorption -> prefix bytes + restart reason
    (
        "            if (hi_mask != 0u)\n            {\n                prev_len = 0u;\n                const uint32_t sp = (uint32_t)__builtin_ctzll(hi_mask);\n                const uint64_t cmask = ((UINT64_C(1) << sp) - 1u) & skip_m;\n                const uint8_t sc = src[pos + sp];\n                const bool pre_empty = (((~ws) & cmask) == 0u);\n",
        "            if (hi_mask != 0u)\n            {\n                prev_len = 0u;\n                const uint32_t sp = (uint32_t)__builtin_ctzll(hi_mask);\n                v35a_mark_masks(p2_chunk_pos, sp < p2_avail ? sp : p2_avail, p2_bc_m, p2_lc_m, p2_ws_orig);\n                const uint64_t cmask = ((UINT64_C(1) << sp) - 1u) & skip_m;\n                const uint8_t sc = src[pos + sp];\n                const bool pre_empty = (((~ws) & cmask) == 0u);\n"
    ),
    (
        "                    bc_pos = pos + (sp < 62u ? 63u : sp + 2u);\n                    if (pre_empty)\n                    {\n                        goto wf_bc_warp;\n                    }\n                    sp_next_pos = bc_pos;\n                    post_special = 2u;\n",
        "                    p2_bc_start = pos + sp;\n                    bc_pos = pos + (sp < 62u ? 63u : sp + 2u);\n                    if (pre_empty)\n                    {\n                        g_v35a.restart_bc_warp_pre_empty += 1u;\n                        goto wf_bc_warp;\n                    }\n                    g_v35a.restart_bc_warp_after_emit += 1u;\n                    sp_next_pos = bc_pos;\n                    post_special = 2u;\n"
    ),
    (
        "                else if (sc == '#' && pre_empty)\n                {\n                    tile->count = count;\n",
        "                else if (sc == '#' && pre_empty)\n                {\n                    g_v35a.restart_dir_pre_empty += 1u;\n                    tile->count = count;\n"
    ),
    (
        "                    if (post_special == 0u)\n                    {\n                        sp_next_pos = pos + sp;\n                        post_special = 1u;\n                    }\n",
        "                    if (post_special == 4u) g_v35a.restart_str_inline_post4 += 1u;\n                    else if (post_special == 5u) g_v35a.restart_char_inline_post5 += 1u;\n                    if (post_special == 0u)\n                    {\n                        sp_next_pos = pos + sp;\n                        post_special = 1u;\n                        if (sc == '#') g_v35a.restart_dir_after_emit += 1u;\n                        else if (sc == '\"') g_v35a.restart_str_rare_post1 += 1u;\n                        else if (sc == '\\'') g_v35a.restart_char_rare_post1 += 1u;\n                        else if (sc == '/' && src[pos + sp + 1u] == '/') g_v35a.restart_line_cmt_rare_post1 += 1u;\n                        else if (sc == '/') g_v35a.restart_div_slash_rare_post1 += 1u;\n                        else if (sc == '\\\\') g_v35a.restart_bslash_splice_post1 += 1u;\n                        else g_v35a.restart_stray_rare_post1 += 1u;\n                    }\n"
    ),
    # Unified emit path stats + full64 byte marking + op_boundary rewind
    (
        "            if (BUSTER_LIKELY((m_all & (m_all << 1)) == 0u))\n            {\n",
        "            if (BUSTER_LIKELY((m_all & (m_all << 1)) == 0u))\n            {\n                g_v35a.emit_multi_char_ops += (uint64_t)__builtin_popcountll(m_all);\n"
    ),
    (
        "            else\n            {\n                const uint64_t m_eq = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, v_char_eq);\n",
        "            else\n            {\n                g_v35a.emit_adj_op_slow_path += 1u;\n                const uint64_t m_eq = (uint64_t)_mm512_mask_cmpeq_epi8_mask((__mmask64)m_all, v_next, v_char_eq);\n"
    ),
    (
        "            const uint32_t ntok = (uint32_t)__builtin_popcountll(starts);\n",
        "            const uint32_t ntok = (uint32_t)__builtin_popcountll(starts);\n            g_v35a.emit_chunks_total += 1u;\n            g_v35a.emit_tokens_total += ntok;\n            if (ntok == 0u) g_v35a.emit_ntok_0 += 1u;\n            else if (ntok <= 16u) g_v35a.emit_ntok_1_16 += 1u;\n            else if (ntok <= 32u) g_v35a.emit_ntok_17_32 += 1u;\n            else if (ntok <= 48u) g_v35a.emit_ntok_33_48 += 1u;\n            else g_v35a.emit_ntok_49_64 += 1u;\n"
    ),
    (
        "            if (BUSTER_LIKELY(post_special == 0u))\n            {\n                if (BUSTER_UNLIKELY((int64_t)m_all_raw < 0))\n                {\n                    count -= 1u;\n                    pos = out_data[count];\n                    prev_len = 0u;\n                    continue;\n                }\n                prev_len = (uint32_t)__builtin_clzll(~word);\n                pos += 64u;\n                continue;\n            }\n",
        "            if (BUSTER_LIKELY(post_special == 0u))\n            {\n                v35a_mark_masks(p2_chunk_pos, p2_avail, p2_bc_m, p2_lc_m, p2_ws_orig);\n                if (BUSTER_UNLIKELY((int64_t)m_all_raw < 0))\n                {\n                    g_v35a.restart_op_boundary_rewind += 1u;\n                    count -= 1u;\n                    pos = out_data[count];\n                    v35a_rewind(pos, p2_chunk_pos + p2_avail, &g_v35a.rewind_op_boundary_bytes);\n                    prev_len = 0u;\n                    continue;\n                }\n                if (p2_had_hi) g_v35a.iter_full64_inblock_cmt_only += 1u;\n                else g_v35a.iter_full64_clean += 1u;\n                prev_len = (uint32_t)__builtin_clzll(~word);\n                pos += 64u;\n                continue;\n            }\n"
    ),
    # wf_bc_warp byte accounting
    (
        "                const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);\n                pos = bc_pos + off + 2u;\n                if (src[pos] != '\\n')\n                {\n                    break;\n                }\n                pos += 1u;\n                if (src[pos] == '/' && src[pos + 1u] == '*')\n                {\n                    bc_pos = pos + 2u;\n                    pos = len;\n                    continue;\n                }\n                if (src[pos] == '/' && src[pos + 1u] == '/')\n                {\n                    pos = wf_warp_line(src, pos + 2u, len);\n                }\n                if (src[pos] == '#')\n                {\n                    tile->count = count;\n                    pos = wf_handle_directive(eng, pos);\n                    count = tile->count;\n                    len = (uint64_t)eng->cur_src_end;\n                    if (BUSTER_UNLIKELY(eng->lex_stopped_at_dir || eng->failed))\n                    {\n                        goto wf_lex_done;\n                    }\n                }\n                break;\n            }\n            continue;\n",
        "                const uint32_t off = lo != 0u ? (uint32_t)_tzcnt_u64(lo) : 64u + (uint32_t)_tzcnt_u64(hi);\n                pos = bc_pos + off + 2u;\n                { const uint64_t bce = pos < len ? pos : len; v35a_mark_range(p2_bc_start, bce, V35A_BC_BCMT); g_v35a.bcmt_warp_bytes += (bce > p2_bc_start ? bce - p2_bc_start : 0u); p2_bc_start = len; }\n                if (src[pos] != '\\n')\n                {\n                    break;\n                }\n                if (pos < len) v35a_mark_range(pos, pos + 1u, V35A_BC_WS);\n                pos += 1u;\n                if (src[pos] == '/' && src[pos + 1u] == '*')\n                {\n                    g_v35a.bc_warp_chained_bc += 1u;\n                    p2_bc_start = pos;\n                    bc_pos = pos + 2u;\n                    pos = len;\n                    continue;\n                }\n                if (src[pos] == '/' && src[pos + 1u] == '/')\n                {\n                    g_v35a.bc_warp_chained_lc += 1u;\n                    const uint64_t p2_lc_s = pos;\n                    pos = wf_warp_line(src, pos + 2u, len);\n                    v35a_mark_line_cmt(src, p2_lc_s, pos);\n                }\n                if (src[pos] == '#')\n                {\n                    g_v35a.bc_warp_chained_dir += 1u;\n                    tile->count = count;\n                    pos = wf_handle_directive(eng, pos);\n                    count = tile->count;\n                    len = (uint64_t)eng->cur_src_end;\n                    if (BUSTER_UNLIKELY(eng->lex_stopped_at_dir || eng->failed))\n                    {\n                        g_v35a.restart_dir_stop_from_bc += 1u;\n                        goto wf_lex_done;\n                    }\n                }\n                break;\n            }\n            if (pos == len && p2_bc_start < len)\n            {\n                v35a_mark_range(p2_bc_start, len, V35A_BC_BCMT);\n                g_v35a.bcmt_warp_bytes += (len - p2_bc_start);\n            }\n            continue;\n"
    ),
    # post_special == 4 and 5
    (
        "        else if (post_special == 4u)\n        {\n            count = wf_strip_lit_prefix(src, out_kind, out_len, out_data, count, sp_lit_off);\n",
        "        else if (post_special == 4u)\n        {\n            v35a_mark_range(sp_lit_off, sp_next_pos, V35A_BC_STR);\n            g_v35a.str_inline_bytes += sp_lit_aux;\n            count = wf_strip_lit_prefix(src, out_kind, out_len, out_data, count, sp_lit_off);\n"
    ),
    (
        "        else\n        {\n            count = wf_strip_lit_prefix(src, out_kind, out_len, out_data, count, sp_lit_off);\n            out_kind[count] = WF_TOK_CHAR;\n",
        "        else\n        {\n            v35a_mark_range(sp_lit_off, sp_next_pos, V35A_BC_STR);\n            g_v35a.char_inline_bytes += 3u;\n            count = wf_strip_lit_prefix(src, out_kind, out_len, out_data, count, sp_lit_off);\n            out_kind[count] = WF_TOK_CHAR;\n"
    ),
    # wf_lex_done rewind accounting
    (
        "wf_lex_done:;\n    if (!eng->lex_stopped_at_dir)\n    {\n",
        "wf_lex_done:;\n    const uint64_t p2_before_rw = pos < len ? pos : len;\n    if (!eng->lex_stopped_at_dir)\n    {\n"
    ),
    (
        "    eng->lex_pos = pos < len ? pos : len;\n    tile->count = count;\n",
        "    eng->lex_pos = pos < len ? pos : len;\n    if (eng->lex_pos < p2_before_rw) v35a_rewind(eng->lex_pos, p2_before_rw, &g_v35a.rewind_core_exit_bytes);\n    tile->count = count;\n"
    ),
    # wf_lex_resume_elif_cold
    (
        "    const bool cond_ok = wf_warp_eval_elif_cold(eng, q, len, &el_end);\n    return cond_ok ? el_end : wf_warp_inactive_if(eng, el_end, len, 1u);\n",
        "    const bool cond_ok = wf_warp_eval_elif_cold(eng, q, len, &el_end);\n    v35a_mark_range(pos, el_end, V35A_BC_DIR);\n    return cond_ok ? el_end : wf_warp_inactive_if(eng, el_end, len, 1u);\n"
    ),
    # wf_lex_tile_end_prefix_cold
    (
        "            eng->lex_pos = tile->data[pi];\n            eng->lex_stopped_at_dir = pi == eng->lex_start_count;\n",
        "            v35a_rewind(tile->data[pi], pos, &g_v35a.rewind_prefix_bytes);\n            g_v35a.tile_end_prefix_rewinds += 1u;\n            eng->lex_pos = tile->data[pi];\n            eng->lex_stopped_at_dir = pi == eng->lex_start_count;\n"
    ),
    # wf_lex_tile_end_cold
    (
        "        tile->count = count;\n        eng->lex_pos = wf_splice_join_tokens_cold(eng, eng->lex_pos, eng->lex_pos);\n",
        "        g_v35a.tile_end_cold_calls += 1u;\n        tile->count = count;\n        { const uint64_t p2_sp0 = eng->lex_pos; eng->lex_pos = wf_splice_join_tokens_cold(eng, eng->lex_pos, eng->lex_pos); if (eng->lex_pos < p2_sp0) v35a_rewind(eng->lex_pos, p2_sp0, &g_v35a.rewind_splice_bytes); }\n"
    ),
    # wf_lex_tile call + exit reason classification
    (
        "    eng->lex_start_count = start_count;\n    eng->lex_stopped_at_dir = false;\n",
        "    g_v35a.lex_tile_calls += 1u;\n    eng->lex_start_count = start_count;\n    eng->lex_stopped_at_dir = false;\n"
    ),
    (
        "        const bool short_step = probe && (__builtin_popcountll(hex) >= 7 || __builtin_popcountll(decimal) >= 10);\n        const uint32_t step = short_step ? 32u : 4096u;\n        probe = !short_step;\n        const uint32_t step_lim = (count + step < limit) ? (count + step) : limit;\n        count = wf_lex_tile_core(eng, count, step_lim, &saw_char);\n",
        "        const bool short_step = probe && (__builtin_popcountll(hex) >= 7 || __builtin_popcountll(decimal) >= 10);\n        if (short_step) g_v35a.short_step_triggers += 1u;\n        const uint32_t step = short_step ? 32u : 4096u;\n        probe = !short_step;\n        const uint32_t step_lim = (count + step < limit) ? (count + step) : limit;\n        g_v35a.core_calls_total += 1u;\n        count = wf_lex_tile_core(eng, count, step_lim, &saw_char);\n        if (eng->lex_stopped_at_dir) g_v35a.core_exit_dir_stop += 1u;\n        else if (eng->failed) g_v35a.core_exit_other += 1u;\n        else if (eng->lex_pos >= (uint64_t)eng->cur_src_end) g_v35a.core_exit_eof += 1u;\n        else if (count >= limit) g_v35a.core_exit_tile_full += 1u;\n        else if (short_step) g_v35a.core_exit_short32 += 1u;\n        else g_v35a.core_exit_step4096 += 1u;\n"
    ),
])

# 2. c_wavefront.c: record main-file entry span after wf_prepare_unit_cold
patch("src/buster/compiler/c_wavefront.c", [
    (
        "static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);\n    uint32_t fill = 0u;\n",
        "static bool wf_compile_memory(WfEngine* eng, bool timed)\n{\n    wf_prepare_unit_cold(eng);\n    v35a_note_file_span(eng->src, eng->lex_pos, (uint64_t)eng->cur_src_end);\n    uint32_t fill = 0u;\n"
    ),
])

# 3. c_wavefront_pp.c: record included header spans (sites 1, 2, 3, and cont_fallback)
patch("src/buster/compiler/c_wavefront_pp.c", [
    (
        "        eng->cur_src_start = fr->src_start;\n        eng->cur_src_end = fr->src_end;\n        eng->lex_pos = ip->next;\n",
        "        eng->cur_src_start = fr->src_start;\n        eng->cur_src_end = fr->src_end;\n        eng->lex_pos = ip->next;\n        v35a_note_file_span(eng->src, ip->next, (uint64_t)fr->src_end);\n"
    ),
    (
        "                                            eng->cur_src_start = s0;\n                                            eng->cur_src_end = cur;\n",
        "                                            eng->cur_src_start = s0;\n                                            eng->cur_src_end = cur;\n                                            v35a_note_file_span(eng->src, s0, cur);\n"
    ),
    (
        "                eng->cur_src_start = ce->src_start;\n                eng->cur_src_end = ce->src_end;\n",
        "                eng->cur_src_start = ce->src_start;\n                eng->cur_src_end = ce->src_end;\n                v35a_note_file_span(eng->src, ce->src_start, ce->src_end);\n"
    ),
    (
        "                        eng->cur_src_start = start;\n                        eng->cur_src_end = start + got;\n",
        "                        eng->cur_src_start = start;\n                        eng->cur_src_end = start + got;\n                        v35a_note_file_span(eng->src, start, start + got);\n"
    ),
    (
        "                            eng->cur_src_start = ve->src_start;\n                            eng->cur_src_end = ve->src_end;\n",
        "                            eng->cur_src_start = ve->src_start;\n                            eng->cur_src_end = ve->src_end;\n                            v35a_note_file_span(eng->src, ve->src_start, ve->src_end);\n"
    ),
])

# 4. wf_cc.c: dump report right before _exit(0)
patch("tools/wavefront/wf_cc.c", [
    (
        "                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    _exit(0);\n",
        "                    if (preamble_stats)\n                    {\n                        wf_pre_pool_report(&eng, stderr);\n                    }\n                    v35a_dump_report();\n                    _exit(0);\n"
    ),
])
