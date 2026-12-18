#!/usr/bin/env python3
"""Inject read-only #ifdef BUSTER_WF_V4B_CENSUS hooks into disposable probe_src copy."""
import pathlib, sys

def replace_once(text: str, old: str, new: str, label: str) -> str:
    n = text.count(old)
    if n != 1:
        raise RuntimeError(f"anchor {label!r} matched {n} times (expected 1)")
    return text.replace(old, new, 1)

def main() -> None:
    root = pathlib.Path(sys.argv[1])

    # Fix deref/addr check when i == p0 in c_wavefront_v4b_census.h
    p_hdr = root / "src/buster/compiler/c_wavefront_v4b_census.h"
    th = p_hdr.read_text()
    th = th.replace(
        '            if (i == p0 || !wf_v4b_is_word_tok(kinds[i - 1u]))\n'
        '            {\n'
        '                if (kinds[i - 1u] != WF_TOK_RPAREN && kinds[i - 1u] != WF_TOK_RBRACKET)\n'
        '                {\n'
        '                    sm |= V4B_SEM_DEREF_ADDR;\n'
        '                }\n'
        '            }\n',
        '            if (i == p0 || (!wf_v4b_is_word_tok(kinds[i - 1u]) && kinds[i - 1u] != WF_TOK_RPAREN && kinds[i - 1u] != WF_TOK_RBRACKET))\n'
        '            {\n'
        '                sm |= V4B_SEM_DEREF_ADDR;\n'
        '            }\n',
    )
    p_hdr.write_text(th)

    # 1. c_wavefront.c: include V4B header
    p_wf = root / "src/buster/compiler/c_wavefront.c"
    t = p_wf.read_text()
    t = replace_once(
        t,
        '#include <buster/compiler/c_wavefront_base.h>\n',
        '#include <buster/compiler/c_wavefront_base.h>\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '#include <buster/compiler/c_wavefront_v4b_census.h>\n'
        '#endif\n',
        "c_wavefront.c include",
    )
    p_wf.write_text(t)

    # 2. wf_driver.c: dump before _exit(0)
    p_drv = root / "tools/wavefront/wf_driver.c"
    t = p_drv.read_text()
    t = replace_once(
        t,
        '                                                                        fflush(stdout);\n'
        '                                                                        _exit(0);\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                                                                        wf_v4b_dump();\n'
        '#endif\n'
        '                                                                        fflush(stdout);\n'
        '                                                                        _exit(0);\n',
        "wf_driver.c dump before _exit",
    )
    p_drv.write_text(t)

    # 3. c_wavefront_c17_cold.c: count wf_emit_call_full_cold invocations per statement
    p_c17 = root / "src/buster/compiler/c_wavefront_c17_cold.c"
    t = p_c17.read_text()
    t = replace_once(
        t,
        'static WfVal wf_emit_call_full_cold(\n'
        '    WfEngine* eng, uint32_t fn_id, uint32_t lparen_pos, uint32_t rparen_pos,\n'
        '    uint8_t dst_reg, uint32_t outer_live, WfVal indirect_callee, bool is_indirect)\n'
        '{\n',
        'static WfVal wf_emit_call_full_cold(\n'
        '    WfEngine* eng, uint32_t fn_id, uint32_t lparen_pos, uint32_t rparen_pos,\n'
        '    uint8_t dst_reg, uint32_t outer_live, WfVal indirect_callee, bool is_indirect)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_call_cold < 255u) { g_v4b.cur_stmt.n_call_cold += 1u; g_v4b.cur_stmt.flags |= 128u; }\n'
        '#endif\n',
        "wf_emit_call_full_cold entry",
    )
    p_c17.write_text(t)

    # 4. c_wavefront_lower.c: all hooks
    p_lo = root / "src/buster/compiler/c_wavefront_lower.c"
    t = p_lo.read_text()

    # 4a. wf_member_lookup
    t = replace_once(
        t,
        '    if (BUSTER_LIKELY(c->full_key == fkey))\n'
        '    {\n'
        '        result = c->packed_val;\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    wf_v4b_log_br(V4B_BR_EXPR_MEMB_L1, c->full_key == fkey);\n'
        '#endif\n'
        '    if (BUSTER_LIKELY(c->full_key == fkey))\n'
        '    {\n'
        '        result = c->packed_val;\n',
        "wf_member_lookup",
    )

    # 4b. wf_eval_call_reg_warm entry & loop
    t = replace_once(
        t,
        'static WfExprOut wf_eval_call_reg_warm(\n'
        '    WfEngine* eng, uint32_t lparen, uint32_t end, uint32_t fid, WfBind fb0, uint32_t dst_live)\n'
        '{\n',
        'static WfExprOut wf_eval_call_reg_warm(\n'
        '    WfEngine* eng, uint32_t lparen, uint32_t end, uint32_t fid, WfBind fb0, uint32_t dst_live)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_call_reg_warm < 255u) { g_v4b.cur_stmt.n_call_reg_warm += 1u; }\n'
        '#endif\n',
        "wf_eval_call_reg_warm entry",
    )
    t = replace_once(
        t,
        '            while (q < end && kinds[q] != WF_TOK_RPAREN)\n'
        '            {\n'
        '                if (BUSTER_UNLIKELY(na >= np))\n',
        '            while (q < end && kinds[q] != WF_TOK_RPAREN)\n'
        '            {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_CALL_REG_LOOP, na < np);\n'
        '#endif\n'
        '                if (BUSTER_UNLIKELY(na >= np))\n',
        "wf_eval_call_reg_warm loop",
    )

    # 4c. wf_eval_call_multi_cold entry
    t = replace_once(
        t,
        'static uint32_t wf_eval_call_multi_cold(\n'
        '    WfEngine* eng, uint32_t p, uint32_t end, uint32_t fid, uint32_t sig_p64, uint32_t na_nl_lmask, uint32_t lbase)\n'
        '{\n',
        'static uint32_t wf_eval_call_multi_cold(\n'
        '    WfEngine* eng, uint32_t p, uint32_t end, uint32_t fid, uint32_t sig_p64, uint32_t na_nl_lmask, uint32_t lbase)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_call_cold < 255u) { g_v4b.cur_stmt.n_call_cold += 1u; g_v4b.cur_stmt.flags |= 128u; }\n'
        '#endif\n',
        "wf_eval_call_multi_cold entry",
    )

    # 4d. wf_eval_direct_call_hot entry + branches
    t = replace_once(
        t,
        'static WfVal wf_eval_direct_call_hot(WfEngine* eng, uint32_t id)\n'
        '{\n',
        'static WfVal wf_eval_direct_call_hot(WfEngine* eng, uint32_t id)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_call_hot < 255u) { g_v4b.cur_stmt.n_call_hot += 1u; }\n'
        '#endif\n',
        "wf_eval_direct_call_hot entry",
    )
    t = replace_once(
        t,
        '                if (BUSTER_LIKELY(((uint32_t)(ak1 - WF_TOK_RPAREN) * (uint32_t)(ak1 - WF_TOK_COMMA)) == 0u))\n'
        '                {\n'
        '                    WfVal lv = 0u;\n'
        '                    bool is_lf = false;\n'
        '                    if (BUSTER_LIKELY(ak == WF_TOK_IDENT))\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_CALL_LEAF_SEP, ((uint32_t)(ak1 - WF_TOK_RPAREN) * (uint32_t)(ak1 - WF_TOK_COMMA)) == 0u);\n'
        '#endif\n'
        '                if (BUSTER_LIKELY(((uint32_t)(ak1 - WF_TOK_RPAREN) * (uint32_t)(ak1 - WF_TOK_COMMA)) == 0u))\n'
        '                {\n'
        '                    WfVal lv = 0u;\n'
        '                    bool is_lf = false;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    wf_v4b_log_br(V4B_BR_CALL_ARG_IDENT, ak == WF_TOK_IDENT);\n'
        '#endif\n'
        '                    if (BUSTER_LIKELY(ak == WF_TOK_IDENT))\n',
        "call_leaf_sep_ident",
    )
    t = replace_once(
        t,
        '                        p += 2u;\n'
        '                        if (ak1 == WF_TOK_RPAREN)\n'
        '                        {\n'
        '                            goto wf_call_emit;\n'
        '                        }\n',
        '                        p += 2u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                        wf_v4b_log_br(V4B_BR_CALL_ARG_RPAREN, ak1 == WF_TOK_RPAREN);\n'
        '#endif\n'
        '                        if (ak1 == WF_TOK_RPAREN)\n'
        '                        {\n'
        '                            goto wf_call_emit;\n'
        '                        }\n',
        "call_arg_rparen",
    )

    # 4e. Nested ({ ... }) body recursion guards
    t = replace_once(
        t,
        '            eng->fn_body_end = last_s;\n'
        '            wf_lower_function_body_fast(eng, tile, blk_s, last_s);\n',
        '            eng->fn_body_end = last_s;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            g_v4b.nested_depth += 1;\n'
        '#endif\n'
        '            wf_lower_function_body_fast(eng, tile, blk_s, last_s);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            g_v4b.nested_depth -= 1;\n'
        '#endif\n',
        "nested_body_1",
    )
    t = replace_once(
        t,
        '        eng->fn_body_end = blk_end;\n'
        '        wf_lower_function_body_fast(eng, tile, blk_s, blk_end);\n',
        '        eng->fn_body_end = blk_end;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        g_v4b.nested_depth += 1;\n'
        '#endif\n'
        '        wf_lower_function_body_fast(eng, tile, blk_s, blk_end);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        g_v4b.nested_depth -= 1;\n'
        '#endif\n',
        "nested_body_2",
    )

    # 4f. Cold expression helpers counters
    for fn_sig, lbl in [
        ('static WfVal wf_expr_postfix_slow_io_cold(WfEngine* eng)\n{\n', 'postfix_slow_entry'),
        ('static WfVal wf_expr_binop_io_cold(WfEngine* eng)\n{\n', 'binop_slow_entry'),
        ('static WfVal wf_expr_unary_io_cold(WfEngine* eng)\n{\n', 'unary_slow_entry'),
    ]:
        t = replace_once(
            t, fn_sig,
            fn_sig +
            '#ifdef BUSTER_WF_V4B_CENSUS\n'
            '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_cold_expr < 255u) { g_v4b.cur_stmt.n_cold_expr += 1u; g_v4b.cur_stmt.flags |= 128u; }\n'
            '#endif\n',
            lbl,
        )

    # 4g. wf_eval_expr entry + atoms + postfix + infix + reduce branches
    t = replace_once(
        t,
        '        uint32_t vsp = 0u;\n'
        '        uint32_t otop = 0u;\n'
        '        const uint32_t sb = eng->expr_stk_top;\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_eval_expr < 65535u) { g_v4b.cur_stmt.n_eval_expr += 1u; }\n'
        '#endif\n'
        '        uint32_t vsp = 0u;\n'
        '        uint32_t otop = 0u;\n'
        '        const uint32_t sb = eng->expr_stk_top;\n',
        "wf_eval_expr_enter",
    )
    t = replace_once(
        t,
        '                const uint8_t k = kinds[p];\n'
        '                if (BUSTER_LIKELY(k == WF_TOK_IDENT))\n'
        '                {\n'
        '                    const uint32_t id = eng->tok_data[p];\n'
        '                    const uint8_t k1 = kinds[p + 1u];\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '                    if (BUSTER_UNLIKELY(k1 == WF_TOK_LPAREN))\n',
        '                const uint8_t k = kinds[p];\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_atoms < 65535u) { g_v4b.cur_stmt.n_atoms += 1u; }\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_IDENT, k == WF_TOK_IDENT);\n'
        '#endif\n'
        '                if (BUSTER_LIKELY(k == WF_TOK_IDENT))\n'
        '                {\n'
        '                    const uint32_t id = eng->tok_data[p];\n'
        '                    const uint8_t k1 = kinds[p + 1u];\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    wf_v4b_log_br(V4B_BR_EXPR_LPAREN_CALL, k1 == WF_TOK_LPAREN);\n'
        '#endif\n'
        '                    if (BUSTER_UNLIKELY(k1 == WF_TOK_LPAREN))\n',
        "expr_ident_lparen",
    )
    t = replace_once(
        t,
        '                    p += 1u;\n'
        '                    if (BUSTER_LIKELY((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u))\n'
        '                    {\n'
        '                        goto wf_infix;\n'
        '                    }\n'
        '                    break;\n'
        '                }\n'
        '                if (BUSTER_LIKELY(k == WF_TOK_INT))\n'
        '                {\n'
        '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '                    goto wf_infix;\n'
        '                }\n'
        '                if ((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u)\n',
        '                    p += 1u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    wf_v4b_log_br(V4B_BR_EXPR_ATOM_POST, (wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u);\n'
        '#endif\n'
        '                    if (BUSTER_LIKELY((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u))\n'
        '                    {\n'
        '                        goto wf_infix;\n'
        '                    }\n'
        '                    break;\n'
        '                }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_INT, k == WF_TOK_INT);\n'
        '#endif\n'
        '                if (BUSTER_LIKELY(k == WF_TOK_INT))\n'
        '                {\n'
        '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '                    goto wf_infix;\n'
        '                }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_UNARY, (wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u);\n'
        '#endif\n'
        '                if ((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u)\n',
        "expr_post_int_unary",
    )
    t = replace_once(
        t,
        '                if (k == WF_TOK_LPAREN)\n'
        '                {\n'
        '                    const uint8_t k1 = kinds[p + 1u];\n'
        '                    const bool is_lp_ty = (wf_role_lut[k1] & BUSTER_WF_ROLE_TYPE_START) != 0u || k1 == WF_TOK_LBRACE ||\n'
        '                                          (k1 == WF_TOK_IDENT && (wf_role_lut[kinds[p + 2u]] & BUSTER_WF_ROLE_AFTER_TDEF) != 0u &&\n'
        '                                           wf_bind_sym_kind(eng->binds[eng->tok_data[p + 1u]]) == WF_SYM_TYPEDEF);\n',
        '                if (k == WF_TOK_LPAREN)\n'
        '                {\n'
        '                    const uint8_t k1 = kinds[p + 1u];\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    if ((wf_role_lut[k1] & BUSTER_WF_ROLE_TYPE_START) == 0u && k1 != WF_TOK_LBRACE)\n'
        '                    {\n'
        '                        wf_v4b_log_br(V4B_BR_EXPR_CAST_ID, k1 == WF_TOK_IDENT);\n'
        '                        if (k1 == WF_TOK_IDENT)\n'
        '                        {\n'
        '                            wf_v4b_log_br(V4B_BR_EXPR_CAST_TDEF, (wf_role_lut[kinds[p + 2u]] & BUSTER_WF_ROLE_AFTER_TDEF) != 0u);\n'
        '                        }\n'
        '                    }\n'
        '#endif\n'
        '                    const bool is_lp_ty = (wf_role_lut[k1] & BUSTER_WF_ROLE_TYPE_START) != 0u || k1 == WF_TOK_LBRACE ||\n'
        '                                          (k1 == WF_TOK_IDENT && (wf_role_lut[kinds[p + 2u]] & BUSTER_WF_ROLE_AFTER_TDEF) != 0u &&\n'
        '                                           wf_bind_sym_kind(eng->binds[eng->tok_data[p + 1u]]) == WF_SYM_TYPEDEF);\n',
        "expr_cast_tdef",
    )
    t = replace_once(
        t,
        '        wf_postfix:\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '            while ((wf_role_lut[kinds[p]] & BUSTER_WF_ROLE_POSTFIX) != 0u)\n'
        '            {\n'
        '                const uint8_t pk = kinds[p];\n'
        '                const uint8_t sv = wf_sreg[((d_osp >> 16) & 7u) + vsp];\n'
        '                d_osp &= ~UINT32_C(0xf000);\n'
        '                if (BUSTER_LIKELY(pk == WF_TOK_ARROW || pk == WF_TOK_DOT))\n'
        '                {\n'
        '                    const bool is_arr = (pk == WF_TOK_ARROW);\n',
        '        wf_postfix:\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '            for (;;)\n'
        '            {\n'
        '                const bool v4b_pf = (wf_role_lut[kinds[p]] & BUSTER_WF_ROLE_POSTFIX) != 0u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_POST_LOOP, v4b_pf);\n'
        '#endif\n'
        '                if (!v4b_pf) { break; }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_postfix < 65535u) { g_v4b.cur_stmt.n_postfix += 1u; }\n'
        '#endif\n'
        '                const uint8_t pk = kinds[p];\n'
        '                const uint8_t sv = wf_sreg[((d_osp >> 16) & 7u) + vsp];\n'
        '                d_osp &= ~UINT32_C(0xf000);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_POST_MEMB, pk == WF_TOK_ARROW || pk == WF_TOK_DOT);\n'
        '#endif\n'
        '                if (BUSTER_LIKELY(pk == WF_TOK_ARROW || pk == WF_TOK_DOT))\n'
        '                {\n'
        '                    const bool is_arr = (pk == WF_TOK_ARROW);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    wf_v4b_log_br(V4B_BR_EXPR_ARROW_DOT, is_arr);\n'
        '#endif\n',
        "expr_postfix_loop",
    )
    t = replace_once(
        t,
        '        wf_infix:;\n'
        '            uint8_t ik = kinds[p];\n'
        '            if (BUSTER_UNLIKELY(((uint32_t)(ik == WF_TOK_RPAREN) & (uint32_t)(d_osp >= 0x01000000u)) != 0u))\n'
        '            {\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '                do\n'
        '                {\n'
        '                    d_osp -= 0x01000000u;\n'
        '                    p += 1u;\n'
        '                    ik = kinds[p];\n'
        '                    if ((wf_role_lut[ik] & BUSTER_WF_ROLE_POSTFIX) != 0u)\n'
        '                    {\n'
        '                        break;\n'
        '                    }\n'
        '                }\n'
        '                while (ik == WF_TOK_RPAREN && d_osp >= 0x01000000u);\n'
        '            }\n'
        '\n'
        '            uint32_t push_op = wf_op_lut32[ik];\n'
        '            if (BUSTER_UNLIKELY((push_op | otop) == 0u))\n'
        '            {\n'
        '                break;\n'
        '            }\n'
        '            p += 1u;\n'
        '            if (BUSTER_LIKELY(push_op < 0x100000u))\n',
        '        wf_infix:;\n'
        '            uint8_t ik = kinds[p];\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_EXPR_RPAREN_D, d_osp >= 0x01000000u);\n'
        '            if (d_osp >= 0x01000000u) { wf_v4b_log_br(V4B_BR_EXPR_RPAREN_K, ik == WF_TOK_RPAREN); }\n'
        '#endif\n'
        '            if (BUSTER_UNLIKELY(((uint32_t)(ik == WF_TOK_RPAREN) & (uint32_t)(d_osp >= 0x01000000u)) != 0u))\n'
        '            {\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '                do\n'
        '                {\n'
        '                    d_osp -= 0x01000000u;\n'
        '                    p += 1u;\n'
        '                    ik = kinds[p];\n'
        '                    if ((wf_role_lut[ik] & BUSTER_WF_ROLE_POSTFIX) != 0u)\n'
        '                    {\n'
        '                        break;\n'
        '                    }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    wf_v4b_log_br(V4B_BR_EXPR_RPAREN_K, ik == WF_TOK_RPAREN && d_osp >= 0x01000000u);\n'
        '#endif\n'
        '                }\n'
        '                while (ik == WF_TOK_RPAREN && d_osp >= 0x01000000u);\n'
        '            }\n'
        '\n'
        '            uint32_t push_op = wf_op_lut32[ik];\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_EXPR_STOP, (push_op | otop) == 0u);\n'
        '#endif\n'
        '            if (BUSTER_UNLIKELY((push_op | otop) == 0u))\n'
        '            {\n'
        '                break;\n'
        '            }\n'
        '            p += 1u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_EXPR_PUSH_LT, push_op < 0x100000u);\n'
        '#endif\n'
        '            if (BUSTER_LIKELY(push_op < 0x100000u))\n',
        "expr_infix_stop_push",
    )
    t = replace_once(
        t,
        '            const uint32_t thresh = push_op & UINT32_C(0xffff8000);\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '            while (otop > thresh)\n'
        '            {\n'
        '                const uint32_t op_packed = otop;\n'
        '                if ((d_osp & 0x3fu) != 0u)\n'
        '                {\n'
        '                    d_osp -= 1u;\n'
        '                    otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n'
        '                }\n'
        '                else\n'
        '                {\n'
        '                    otop = 0u;\n'
        '                }\n'
        '                if (BUSTER_LIKELY((op_packed & 0x180u) == 0u))\n',
        '            const uint32_t thresh = push_op & UINT32_C(0xffff8000);\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '            for (;;)\n'
        '            {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_REDUCE_LP, otop > thresh);\n'
        '#endif\n'
        '                if (!(otop > thresh)) { break; }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_infix < 65535u) { g_v4b.cur_stmt.n_infix += 1u; }\n'
        '#endif\n'
        '                const uint32_t op_packed = otop;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_OSTK_POP, (d_osp & 0x3fu) != 0u);\n'
        '#endif\n'
        '                if ((d_osp & 0x3fu) != 0u)\n'
        '                {\n'
        '                    d_osp -= 1u;\n'
        '                    otop = eng->expr_ostk[sb + (d_osp & 0x3fu)];\n'
        '                }\n'
        '                else\n'
        '                {\n'
        '                    otop = 0u;\n'
        '                }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_EXPR_OP_KIND, (op_packed & 0x180u) == 0u);\n'
        '#endif\n'
        '                if (BUSTER_LIKELY((op_packed & 0x180u) == 0u))\n',
        "expr_reduce_loop",
    )
    t = replace_once(
        t,
        '                    const uint8_t tok = (uint8_t)((op_packed >> 9) & 0x3fu);\n'
        '                    if (tok == WF_TOK_ASSIGN)\n',
        '                    const uint8_t tok = (uint8_t)((op_packed >> 9) & 0x3fu);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    wf_v4b_log_br(V4B_BR_EXPR_IS_ASSIGN, tok == WF_TOK_ASSIGN);\n'
        '#endif\n'
        '                    if (tok == WF_TOK_ASSIGN)\n',
        "expr_is_assign",
    )
    t = replace_once(
        t,
        '                    if (BUSTER_LIKELY(((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u &&\n'
        '                                         (rv_lo & 0x210u) != 0x10u &&\n'
        '                                         ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u &&\n'
        '                                         (rv_lo & 0x6fu) != (uint32_t)target_reg))\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    wf_v4b_log_br(V4B_BR_EXPR_BINOP_FAST,\n'
        '                                  ((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u &&\n'
        '                                  (rv_lo & 0x210u) != 0x10u &&\n'
        '                                  ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u &&\n'
        '                                  (rv_lo & 0x6fu) != (uint32_t)target_reg);\n'
        '#endif\n'
        '                    if (BUSTER_LIKELY(((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u &&\n'
        '                                         (rv_lo & 0x210u) != 0x10u &&\n'
        '                                         ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u &&\n'
        '                                         (rv_lo & 0x6fu) != (uint32_t)target_reg))\n',
        "expr_binop_fast",
    )
    t = replace_once(
        t,
        '            if (BUSTER_UNLIKELY((push_op & 0x80u) != 0u))\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_EXPR_SC_PUSH, (push_op & 0x80u) != 0u);\n'
        '#endif\n'
        '            if (BUSTER_UNLIKELY((push_op & 0x80u) != 0u))\n',
        "expr_sc_push",
    )
    t = replace_once(
        t,
        '            eng->expr_vstk[sb + vsp++] = vtop;\n'
        '            if (otop != 0u)\n',
        '            eng->expr_vstk[sb + vsp++] = vtop;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_EXPR_OTOP_NZ, otop != 0u);\n'
        '#endif\n'
        '            if (otop != 0u)\n',
        "expr_otop_nz",
    )

    # 4h. wf_emit_cond entry + r.cc != 0 branch
    t = replace_once(
        t,
        '    const WfExprOut r = wf_eval_expr(eng, p, 0x80040u);\n'
        '    eng->expr_cond_false_lbl = prev_cfl;\n'
        '    if (BUSTER_LIKELY(r.cc != 0u && eng->mop_count > 0u))\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_cond < 255u) { g_v4b.cur_stmt.n_cond += 1u; }\n'
        '#endif\n'
        '    const WfExprOut r = wf_eval_expr(eng, p, 0x80040u);\n'
        '    eng->expr_cond_false_lbl = prev_cfl;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    wf_v4b_log_br(V4B_BR_COND_CC, r.cc != 0u && eng->mop_count > 0u);\n'
        '#endif\n'
        '    if (BUSTER_LIKELY(r.cc != 0u && eng->mop_count > 0u))\n',
        "wf_emit_cond",
    )

    # 4i. wf_bind_push: track every local variable bound inside function body!
    t = replace_once(
        t,
        '        eng->undo_count = uc + 1u;\n'
        '#if BUSTER_WF_ENABLE_TRACE\n'
        '        if (BUSTER_UNLIKELY(eng->trace_on != 0u))\n'
        '        {\n'
        '            wf_census_bind_local_cold(eng, prev, nb);\n',
        '        eng->undo_count = uc + 1u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        wf_v4b_note_local_bind(ident_id, nb);\n'
        '#endif\n'
        '#if BUSTER_WF_ENABLE_TRACE\n'
        '        if (BUSTER_UNLIKELY(eng->trace_on != 0u))\n'
        '        {\n'
        '            wf_census_bind_local_cold(eng, prev, nb);\n',
        "wf_bind_push",
    )

    # 4j. wf_init_local_mem_cold entry
    t = replace_once(
        t,
        'static void wf_init_local_mem_cold(WfEngine* eng, int32_t base_slot, uint32_t ty, uint32_t* pos_io, uint32_t limit)\n'
        '{\n',
        'static void wf_init_local_mem_cold(WfEngine* eng, int32_t base_slot, uint32_t ty, uint32_t* pos_io, uint32_t limit)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_init_mem < 255u) { g_v4b.cur_stmt.n_init_mem += 1u; g_v4b.cur_stmt.flags |= 128u; }\n'
        '#endif\n',
        "wf_init_local_mem_cold entry",
    )

    # 4k. wf_stmt_ctrl_warm & wf_close_brace_for_warm entry
    t = replace_once(
        t,
        'static uint64_t wf_stmt_ctrl_warm(WfEngine* eng, uint32_t p, uint32_t ctrl_sp)\n'
        '{\n',
        'static uint64_t wf_stmt_ctrl_warm(WfEngine* eng, uint32_t p, uint32_t ctrl_sp)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_ctrl_warm < 255u) { g_v4b.cur_stmt.n_ctrl_warm += 1u; }\n'
        '#endif\n',
        "wf_stmt_ctrl_warm entry",
    )
    t = replace_once(
        t,
        'static uint64_t wf_close_brace_for_warm(WfEngine* eng, uint32_t p, uint32_t body_end, uint32_t ctrl_sp, uint8_t closed_d)\n'
        '{\n',
        'static uint64_t wf_close_brace_for_warm(WfEngine* eng, uint32_t p, uint32_t body_end, uint32_t ctrl_sp, uint8_t closed_d)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_ctrl_warm < 255u) { g_v4b.cur_stmt.n_ctrl_warm += 1u; }\n'
        '#endif\n',
        "wf_close_brace_for_warm entry",
    )

    # 4l. wf_stmt_local_decl_warm entry + STAR branch + int bypass
    t = replace_once(
        t,
        'static uint32_t wf_stmt_local_decl_warm(WfEngine* eng, uint32_t p)\n'
        '{\n',
        'static uint32_t wf_stmt_local_decl_warm(WfEngine* eng, uint32_t p)\n'
        '{\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0 && g_v4b.cur_stmt.n_decl_warm < 255u) { g_v4b.cur_stmt.n_decl_warm += 1u; }\n'
        '#endif\n',
        "wf_stmt_local_decl_warm entry",
    )
    t = replace_once(
        t,
        '            while (q < body_end)\n'
        '            {\n'
        '                const uint8_t pk = kinds[q];\n'
        '                if (pk == WF_TOK_STAR)\n',
        '            while (q < body_end)\n'
        '            {\n'
        '                const uint8_t pk = kinds[q];\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_DECL_STAR, pk == WF_TOK_STAR);\n'
        '#endif\n'
        '                if (pk == WF_TOK_STAR)\n',
        "decl_star",
    )
    t = replace_once(
        t,
        '                    if (kinds[q] == WF_TOK_INT && (kinds[q + 1u] == WF_TOK_SEMI || kinds[q + 1u] == WF_TOK_COMMA))\n'
        '                    {\n'
        '                        iv = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[q++]);\n'
        '                    }\n',
        '                    if (kinds[q] == WF_TOK_INT && (kinds[q + 1u] == WF_TOK_SEMI || kinds[q + 1u] == WF_TOK_COMMA))\n'
        '                    {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                        if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0) { g_v4b.cur_stmt.flags |= 16u; }\n'
        '#endif\n'
        '                        iv = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[q++]);\n'
        '                    }\n',
        "decl_int_bypass",
    )

    # 4m. wf_lower_function_body_impl: stmt_begin / stmt_end + all stmt-dispatch branches
    t = replace_once(
        t,
        '        const uint8_t k = kinds[p];\n'
        '\n'
        '        // #1 hottest: IDENT (label, typedef local decl, ultra-tiny `x = imm;` / `x = y;`, or general expr stmt)\n'
        '        if (BUSTER_LIKELY(k == WF_TOK_IDENT))\n'
        '        {\n'
        '            const uint8_t k1 = kinds[p + 1u];\n'
        '            if (BUSTER_UNLIKELY(k1 == WF_TOK_COLON))\n'
        '            {\n'
        '                const uint32_t glbl = wf_get_goto_label_cold(eng, datas[p]);\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)glbl));\n'
        '                p += 2u;\n'
        '                continue;\n'
        '            }\n'
        '            const WfBind lb = eng->binds[datas[p]];\n'
        '            if (BUSTER_UNLIKELY(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF))\n'
        '            {\n'
        '                goto wf_stmt_local_decl;\n'
        '            }\n'
        '            if (k1 == WF_TOK_ASSIGN && kinds[p + 3u] == WF_TOK_SEMI)\n',
        '        const uint8_t k = kinds[p];\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        uint8_t v4b_cat = V4B_CAT_EXPR;\n'
        '        wf_v4b_stmt_begin(eng, tile, p, body_end);\n'
        '        wf_v4b_log_br(V4B_BR_STMT_IDENT, k == WF_TOK_IDENT);\n'
        '#endif\n'
        '\n'
        '        // #1 hottest: IDENT (label, typedef local decl, ultra-tiny `x = imm;` / `x = y;`, or general expr stmt)\n'
        '        if (BUSTER_LIKELY(k == WF_TOK_IDENT))\n'
        '        {\n'
        '            const uint8_t k1 = kinds[p + 1u];\n'
        '            if (BUSTER_UNLIKELY(k1 == WF_TOK_COLON))\n'
        '            {\n'
        '                const uint32_t glbl = wf_get_goto_label_cold(eng, datas[p]);\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)glbl));\n'
        '                p += 2u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_stmt_end(eng, tile, p, body_end, V4B_CAT_LABEL, 0u);\n'
        '#endif\n'
        '                continue;\n'
        '            }\n'
        '            const WfBind lb = eng->binds[datas[p]];\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_STMT_TDEF, wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF);\n'
        '#endif\n'
        '            if (BUSTER_UNLIKELY(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF))\n'
        '            {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                v4b_cat = V4B_CAT_DECL_TDEF;\n'
        '#endif\n'
        '                goto wf_stmt_local_decl;\n'
        '            }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_STMT_MICRO, k1 == WF_TOK_ASSIGN && kinds[p + 3u] == WF_TOK_SEMI);\n'
        '#endif\n'
        '            if (k1 == WF_TOK_ASSIGN && kinds[p + 3u] == WF_TOK_SEMI)\n',
        "stmt_ident_head",
    )
    t = replace_once(
        t,
        '                        eng->mop_count = mc;\n'
        '                        p += 4u;\n'
        '                        goto wf_stmt_after;\n',
        '                        eng->mop_count = mc;\n'
        '                        p += 4u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                        if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0) { g_v4b.cur_stmt.flags |= 16u; }\n'
        '#endif\n'
        '                        goto wf_stmt_after;\n',
        "stmt_micro_bypass",
    )
    t = replace_once(
        t,
        '        // #2 hottest: closing brace `}` (inline fast close for if/else/while/{}, including `} else`!)\n'
        '        else if (BUSTER_LIKELY(k == WF_TOK_RBRACE))\n',
        '        // #2 hottest: closing brace `}` (inline fast close for if/else/while/{}, including `} else`!)\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_STMT_RBRACE, k == WF_TOK_RBRACE);\n'
        '#endif\n'
        '        if (BUSTER_LIKELY(k == WF_TOK_RBRACE))\n',
        "stmt_rbrace_open",
    )
    t = replace_once(
        t,
        '                if (BUSTER_UNLIKELY(((uint32_t)(fr.kind ^ 1u) | (uint32_t)(kinds[p] ^ WF_TOK_KW_ELSE)) == 0u))\n',
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_log_br(V4B_BR_STMT_ELSE_FR, fr.kind == 1u);\n'
        '                if (fr.kind == 1u) { wf_v4b_log_br(V4B_BR_STMT_ELSE_KW, kinds[p] == WF_TOK_KW_ELSE); }\n'
        '#endif\n'
        '                if (BUSTER_UNLIKELY(((uint32_t)(fr.kind ^ 1u) | (uint32_t)(kinds[p] ^ WF_TOK_KW_ELSE)) == 0u))\n',
        "stmt_rbrace_else",
    )
    t = replace_once(
        t,
        '                eng->mop_count = smc;\n'
        '            }\n'
        '            continue;\n'
        '        }\n'
        '        // #3 hottest: `if` / `while` (single merged branch tested before LPAREN/RETURN; avoids 3-cycle imul!)\n'
        '        else if (BUSTER_LIKELY(((uint32_t)(k - WF_TOK_KW_IF) & ~UINT32_C(2)) == 0u))\n',
        '                eng->mop_count = smc;\n'
        '            }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_stmt_end(eng, tile, p, body_end, V4B_CAT_RBRACE, 0u);\n'
        '#endif\n'
        '            continue;\n'
        '        }\n'
        '        // #3 hottest: `if` / `while` (single merged branch tested before LPAREN/RETURN; avoids 3-cycle imul!)\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_STMT_IFWHILE, ((uint32_t)(k - WF_TOK_KW_IF) & ~UINT32_C(2)) == 0u);\n'
        '#endif\n'
        '        if (BUSTER_LIKELY(((uint32_t)(k - WF_TOK_KW_IF) & ~UINT32_C(2)) == 0u))\n',
        "stmt_ifwhile_open",
    )
    t = replace_once(
        t,
        '                if (kinds[p] == WF_TOK_RPAREN)\n'
        '                {\n'
        '                    p += 1u;\n'
        '                }\n'
        '                const uint8_t ckind = (uint8_t)(1u + (w_u << 1));\n'
        '                uint32_t csp = ctrl_st >> 8;\n'
        '                const uint32_t is_lb = (uint32_t)(kinds[p] == WF_TOK_LBRACE);\n',
        '                if (kinds[p] == WF_TOK_RPAREN)\n'
        '                {\n'
        '                    p += 1u;\n'
        '                }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                const uint32_t v4b_cond_end = p;\n'
        '                wf_v4b_log_br(V4B_BR_STMT_IF_LBRACE, kinds[p] == WF_TOK_LBRACE);\n'
        '#endif\n'
        '                const uint8_t ckind = (uint8_t)(1u + (w_u << 1));\n'
        '                uint32_t csp = ctrl_st >> 8;\n'
        '                const uint32_t is_lb = (uint32_t)(kinds[p] == WF_TOK_LBRACE);\n',
        "stmt_ifwhile_cond_end",
    )
    t = replace_once(
        t,
        '                else\n'
        '                {\n'
        '                    wf_fail_cold(eng, "control stack capacity exceeded");\n'
        '                }\n'
        '            }\n'
        '            continue;\n'
        '        }\n'
        '        // #4 hottest: `(` (`((void)(0));` / `(void)x;` assert skip + parenthesized expr stmt)\n'
        '        else if (k == WF_TOK_LPAREN)\n'
        '        {\n'
        '            uint64_t sig8 = 0u;\n'
        '            memcpy(&sig8, kinds + p + 1u, 8u);\n'
        '            const uint64_t pat_vv0_9 = (uint64_t)WF_TOK_LPAREN | ((uint64_t)WF_TOK_KW_VOID << 8) |\n'
        '                                       ((uint64_t)WF_TOK_RPAREN << 16) | ((uint64_t)WF_TOK_LPAREN << 24) |\n'
        '                                       ((uint64_t)WF_TOK_INT << 32) | ((uint64_t)WF_TOK_RPAREN << 40) |\n'
        '                                       ((uint64_t)WF_TOK_RPAREN << 48) | ((uint64_t)WF_TOK_SEMI << 56);\n'
        '            if (BUSTER_LIKELY(sig8 == pat_vv0_9))\n'
        '            {\n'
        '                p += 9u;\n'
        '            }\n'
        '            else\n'
        '            {\n'
        '                goto wf_stmt_expr;\n'
        '            }\n'
        '        }\n'
        '        // #5 hottest: `return`\n'
        '        else if (k == WF_TOK_KW_RETURN)\n',
        '                else\n'
        '                {\n'
        '                    wf_fail_cold(eng, "control stack capacity exceeded");\n'
        '                }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_stmt_end(eng, tile, p, body_end, is_while ? V4B_CAT_WHILE_HDR : V4B_CAT_IF_HDR, v4b_cond_end);\n'
        '#endif\n'
        '            }\n'
        '            else\n'
        '            {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                wf_v4b_stmt_end(eng, tile, p, body_end, is_while ? V4B_CAT_WHILE_HDR : V4B_CAT_IF_HDR, p);\n'
        '#endif\n'
        '            }\n'
        '            continue;\n'
        '        }\n'
        '        // #4 hottest: `(` (`((void)(0));` / `(void)x;` assert skip + parenthesized expr stmt)\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_STMT_LPAREN, k == WF_TOK_LPAREN);\n'
        '#endif\n'
        '        if (k == WF_TOK_LPAREN)\n'
        '        {\n'
        '            uint64_t sig8 = 0u;\n'
        '            memcpy(&sig8, kinds + p + 1u, 8u);\n'
        '            const uint64_t pat_vv0_9 = (uint64_t)WF_TOK_LPAREN | ((uint64_t)WF_TOK_KW_VOID << 8) |\n'
        '                                       ((uint64_t)WF_TOK_RPAREN << 16) | ((uint64_t)WF_TOK_LPAREN << 24) |\n'
        '                                       ((uint64_t)WF_TOK_INT << 32) | ((uint64_t)WF_TOK_RPAREN << 40) |\n'
        '                                       ((uint64_t)WF_TOK_RPAREN << 48) | ((uint64_t)WF_TOK_SEMI << 56);\n'
        '            if (BUSTER_LIKELY(sig8 == pat_vv0_9))\n'
        '            {\n'
        '                p += 9u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                v4b_cat = V4B_CAT_VOID_ZERO;\n'
        '                if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0) { g_v4b.cur_stmt.flags |= 16u; }\n'
        '#endif\n'
        '            }\n'
        '            else\n'
        '            {\n'
        '                goto wf_stmt_expr;\n'
        '            }\n'
        '        }\n'
        '        // #5 hottest: `return`\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_STMT_RETURN, k == WF_TOK_KW_RETURN);\n'
        '#endif\n'
        '        if (k == WF_TOK_KW_RETURN)\n',
        "stmt_lparen_return_open",
    )
    t = replace_once(
        t,
        '                if ((kinds[p] == WF_TOK_INT || kinds[p] == WF_TOK_CHAR) && kinds[p + 1u] == WF_TOK_SEMI)\n'
        '                {\n'
        '                    rv = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), (int32_t)datas[p++]);\n'
        '                }\n'
        '                else if (kinds[p] == WF_TOK_IDENT && kinds[p + 1u] == WF_TOK_SEMI && wf_bind_is_fast(eng->binds[datas[p]]))\n'
        '                {\n'
        '                    rv = eng->binds[datas[p++]];\n'
        '                }\n',
        '                if ((kinds[p] == WF_TOK_INT || kinds[p] == WF_TOK_CHAR) && kinds[p + 1u] == WF_TOK_SEMI)\n'
        '                {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0) { g_v4b.cur_stmt.flags |= 16u; }\n'
        '#endif\n'
        '                    rv = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), (int32_t)datas[p++]);\n'
        '                }\n'
        '                else if (kinds[p] == WF_TOK_IDENT && kinds[p + 1u] == WF_TOK_SEMI && wf_bind_is_fast(eng->binds[datas[p]]))\n'
        '                {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    if (g_v4b.in_func && g_v4b.cur_stmt_active && g_v4b.nested_depth == 0) { g_v4b.cur_stmt.flags |= 16u; }\n'
        '#endif\n'
        '                    rv = eng->binds[datas[p++]];\n'
        '                }\n',
        "stmt_return_bypass",
    )
    t = replace_once(
        t,
        '            if (p < body_end || eng->fn_is_main)\n'
        '            {\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_JMP_REL32, 2u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)eng->fn_epilogue_label));\n'
        '            }\n'
        '        }\n'
        '        // #6: warm local declaration\n'
        '        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_DECL_KW) != 0u)\n'
        '        {\n'
        '        wf_stmt_local_decl:;\n'
        '            p = wf_stmt_local_decl_warm(eng, p);\n'
        '        }\n'
        '        else if (k == WF_TOK_SEMI)\n'
        '        {\n'
        '            p += 1u;\n'
        '        }\n'
        '        else if (k == WF_TOK_LBRACE)\n'
        '        {\n'
        '            uint32_t csp = ctrl_st >> 8;\n'
        '            if (BUSTER_LIKELY(csp < BUSTER_WF_MAX_CONTROL))\n'
        '            {\n'
        '                const uint8_t nbd = bdepths[p];\n'
        '                wf_ctrl_push(&eng->ctrl[csp++], 5u, nbd, 0u, 0u, 0u, 0u, eng->undo_count);\n'
        '                ctrl_st = (csp << 8) | (uint32_t)nbd;\n'
        '            }\n'
        '            else\n'
        '            {\n'
        '                wf_fail_cold(eng, "control stack capacity exceeded");\n'
        '            }\n'
        '            p += 1u;\n'
        '            continue;\n'
        '        }\n'
        '        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u)\n'
        '        {\n'
        '            goto wf_stmt_expr;\n'
        '        }\n'
        '        else\n'
        '        {\n'
        '            const uint64_t cr = wf_stmt_ctrl_warm(eng, p, ctrl_st >> 8);\n'
        '            p = (uint32_t)cr;\n'
        '            ctrl_st = (uint32_t)(cr >> 32);\n'
        '            continue;\n'
        '        }\n'
        '\n'
        '    wf_stmt_after:;\n',
        '            if (p < body_end || eng->fn_is_main)\n'
        '            {\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_JMP_REL32, 2u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)eng->fn_epilogue_label));\n'
        '            }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            v4b_cat = V4B_CAT_RETURN;\n'
        '#endif\n'
        '        }\n'
        '        // #6: warm local declaration\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_log_br(V4B_BR_STMT_DECL_KW, (wf_role_lut[k] & BUSTER_WF_ROLE_DECL_KW) != 0u);\n'
        '#endif\n'
        '        if ((wf_role_lut[k] & BUSTER_WF_ROLE_DECL_KW) != 0u)\n'
        '        {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            v4b_cat = V4B_CAT_DECL_KW;\n'
        '#endif\n'
        '        wf_stmt_local_decl:;\n'
        '            p = wf_stmt_local_decl_warm(eng, p);\n'
        '        }\n'
        '        else if (k == WF_TOK_SEMI)\n'
        '        {\n'
        '            p += 1u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            v4b_cat = V4B_CAT_EMPTY_SEMI;\n'
        '#endif\n'
        '        }\n'
        '        else if (k == WF_TOK_LBRACE)\n'
        '        {\n'
        '            uint32_t csp = ctrl_st >> 8;\n'
        '            if (BUSTER_LIKELY(csp < BUSTER_WF_MAX_CONTROL))\n'
        '            {\n'
        '                const uint8_t nbd = bdepths[p];\n'
        '                wf_ctrl_push(&eng->ctrl[csp++], 5u, nbd, 0u, 0u, 0u, 0u, eng->undo_count);\n'
        '                ctrl_st = (csp << 8) | (uint32_t)nbd;\n'
        '            }\n'
        '            else\n'
        '            {\n'
        '                wf_fail_cold(eng, "control stack capacity exceeded");\n'
        '            }\n'
        '            p += 1u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_stmt_end(eng, tile, p, body_end, V4B_CAT_LBRACE, 0u);\n'
        '#endif\n'
        '            continue;\n'
        '        }\n'
        '        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u)\n'
        '        {\n'
        '            goto wf_stmt_expr;\n'
        '        }\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            const uint8_t v4b_ck = (k == WF_TOK_KW_FOR) ? V4B_CAT_FOR_HDR :\n'
        '                                   (k == WF_TOK_KW_SWITCH) ? V4B_CAT_SWITCH_HDR :\n'
        '                                   (k == WF_TOK_KW_CASE || k == WF_TOK_KW_DEFAULT) ? V4B_CAT_CASE_DEFAULT :\n'
        '                                   (k == WF_TOK_KW_BREAK || k == WF_TOK_KW_CONTINUE || k == WF_TOK_KW_GOTO) ? V4B_CAT_BRK_CONT_GOTO :\n'
        '                                   V4B_CAT_CTRL_OTHER;\n'
        '#endif\n'
        '            const uint64_t cr = wf_stmt_ctrl_warm(eng, p, ctrl_st >> 8);\n'
        '            p = (uint32_t)cr;\n'
        '            ctrl_st = (uint32_t)(cr >> 32);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '            wf_v4b_stmt_end(eng, tile, p, body_end, v4b_ck, 0u);\n'
        '#endif\n'
        '            continue;\n'
        '        }\n'
        '        }\n'
        '        }\n'
        '        }\n'
        '        }\n'
        '        }\n'
        '\n'
        '    wf_stmt_after:;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        wf_v4b_stmt_end(eng, tile, p, body_end, v4b_cat, 0u);\n'
        '#endif\n',
        "stmt_tail_and_after",
    )

    # 4n. wf_lower_function enter/leave around wf_lower_function_body_fast
    t = replace_once(
        t,
        '    else\n'
        '#endif\n'
        '    {\n'
        '        wf_lower_function_body_fast(eng, tile, body_start + 1u, body_end);\n'
        '    }\n',
        '    else\n'
        '#endif\n'
        '    {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        wf_v4b_func_enter(eng, tile, body_start, body_end, eng->cur_param_ids, eng->cur_param_types, nparams);\n'
        '#endif\n'
        '        wf_lower_function_body_fast(eng, tile, body_start + 1u, body_end);\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '        wf_v4b_func_leave(eng, tile, body_start, body_end);\n'
        '#endif\n'
        '    }\n',
        "wf_lower_function_enter_leave",
    )

    # 4o. wf_lower_tile: FILE_SCOPE item lookahead logging (only when tile != eng->lazy_tile)
    t = replace_once(
        t,
        '            uint32_t p = 0u;\n'
        '            while (p < safe_limit)\n'
        '            {\n'
        '                const uint8_t k0 = kinds[p];\n',
        '            uint32_t p = 0u;\n'
        '            while (p < safe_limit)\n'
        '            {\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                const uint32_t v4b_fs_p0 = p;\n'
        '                const bool v4b_fs_track = (tile != eng->lazy_tile);\n'
        '#endif\n'
        '                const uint8_t k0 = kinds[p];\n',
        "fs_loop_start",
    )
    t = replace_once(
        t,
        '                    p += 5u;\n'
        '                    continue;\n',
        '                    p += 5u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                    if (v4b_fs_track) { wf_v4b_log_fs_item(eng, tile, v4b_fs_p0, p, p, 0u); }\n'
        '#endif\n'
        '                    continue;\n',
        "fs_fast_typedef",
    )
    t = replace_once(
        t,
        '                    if (!wf_lower_tile_slow_decl_cold(eng, count, &sd))\n'
        '                    {\n'
        '                        p = sd.p;\n'
        '                        continue;\n'
        '                    }\n',
        '                    if (!wf_lower_tile_slow_decl_cold(eng, count, &sd))\n'
        '                    {\n'
        '                        p = sd.p;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                        if (v4b_fs_track)\n'
        '                        {\n'
        '                            uint32_t dp = v4b_fs_p0;\n'
        '                            while (dp < p && kinds[dp] != WF_TOK_LBRACE && kinds[dp] != WF_TOK_SEMI) { dp += 1u; }\n'
        '                            if (dp < p) { dp += 1u; }\n'
        '                            const uint8_t fsk = (k0 == WF_TOK_KW_TYPEDEF) ? 0u : 1u;\n'
        '                            wf_v4b_log_fs_item(eng, tile, v4b_fs_p0, dp, p, fsk);\n'
        '                        }\n'
        '#endif\n'
        '                        continue;\n'
        '                    }\n',
        "fs_slow_decl",
    )
    t = replace_once(
        t,
        '                                        const uint32_t np = wf_try_defer_inline_lazy_cold(eng, name_id, base_ty, ps, plen, rp + 1u, peek, has_trailing_meta, fn_linkage_bits);\n'
        '                                        if (np != 0u)\n'
        '                                        {\n'
        '                                            p = np;\n'
        '                                            continue;\n'
        '                                        }\n',
        '                                        const uint32_t np = wf_try_defer_inline_lazy_cold(eng, name_id, base_ty, ps, plen, rp + 1u, peek, has_trailing_meta, fn_linkage_bits);\n'
        '                                        if (np != 0u)\n'
        '                                        {\n'
        '                                            p = np;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                                            if (v4b_fs_track) { wf_v4b_log_fs_item(eng, tile, v4b_fs_p0, peek + 1u, p, 3u); }\n'
        '#endif\n'
        '                                            continue;\n'
        '                                        }\n',
        "fs_lazy_inline",
    )
    t = replace_once(
        t,
        '                                            p = peek + 1u;\n'
        '                                            continue;\n',
        '                                            p = peek + 1u;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                                            if (v4b_fs_track) { wf_v4b_log_fs_item(eng, tile, v4b_fs_p0, p, p, 2u); }\n'
        '#endif\n'
        '                                            continue;\n',
        "fs_lazy_proto",
    )
    t = replace_once(
        t,
        '                        const uint32_t body_start = p;\n'
        '                        const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, p + 1u, count);\n'
        '                        p = body_end < count ? body_end + 1u : count;\n',
        '                        const uint32_t body_start = p;\n'
        '                        const uint32_t body_end = wf_next_bit_long(tile->rbrace_b0_mask, p + 1u, count);\n'
        '                        p = body_end < count ? body_end + 1u : count;\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                        if (v4b_fs_track) { wf_v4b_log_fs_item(eng, tile, v4b_fs_p0, body_start + 1u, p, 3u); }\n'
        '#endif\n',
        "fs_fn_def",
    )
    t = replace_once(
        t,
        '                        else if (kinds[p] == WF_TOK_COMMA)\n'
        '                        {\n'
        '                            p = wf_next_bit(tile->semi_mask, p, count);\n'
        '                            if (p < count)\n'
        '                            {\n'
        '                                p += 1u;\n'
        '                            }\n'
        '                        }\n'
        '                    }\n'
        '                    continue;\n',
        '                        else if (kinds[p] == WF_TOK_COMMA)\n'
        '                        {\n'
        '                            p = wf_next_bit(tile->semi_mask, p, count);\n'
        '                            if (p < count)\n'
        '                            {\n'
        '                                p += 1u;\n'
        '                            }\n'
        '                        }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                        if (v4b_fs_track) { wf_v4b_log_fs_item(eng, tile, v4b_fs_p0, p, p, 2u); }\n'
        '#endif\n'
        '                    }\n'
        '                    continue;\n',
        "fs_fn_proto_slow",
    )
    t = replace_once(
        t,
        '                if (BUSTER_UNLIKELY(base_ty != spec_ty))\n'
        '                {\n'
        '                    p = wf_lower_global_decl_slow(eng, p, count, name_id, base_ty, spec_ty, decl_flags);\n'
        '                }\n'
        '                else\n'
        '                {\n'
        '                    p = wf_lower_global_decl(eng, p, count, name_id, base_ty, decl_flags);\n'
        '                }\n'
        '            }\n',
        '                if (BUSTER_UNLIKELY(base_ty != spec_ty))\n'
        '                {\n'
        '                    p = wf_lower_global_decl_slow(eng, p, count, name_id, base_ty, spec_ty, decl_flags);\n'
        '                }\n'
        '                else\n'
        '                {\n'
        '                    p = wf_lower_global_decl(eng, p, count, name_id, base_ty, decl_flags);\n'
        '                }\n'
        '#ifdef BUSTER_WF_V4B_CENSUS\n'
        '                if (v4b_fs_track)\n'
        '                {\n'
        '                    uint32_t dp = v4b_fs_p0;\n'
        '                    uint8_t fsk = 4u;\n'
        '                    while (dp < p && kinds[dp] != WF_TOK_ASSIGN && kinds[dp] != WF_TOK_SEMI) { dp += 1u; }\n'
        '                    if (dp < p && kinds[dp] == WF_TOK_ASSIGN) { fsk = 5u; dp += 1u; }\n'
        '                    else { dp = p; }\n'
        '                    wf_v4b_log_fs_item(eng, tile, v4b_fs_p0, dp, p, fsk);\n'
        '                }\n'
        '#endif\n'
        '            }\n',
        "fs_global_decl",
    )

    p_lo.write_text(t)
    print("Successfully patched probe_src with BUSTER_WF_V4B_CENSUS hooks!")

if __name__ == "__main__":
    main()
