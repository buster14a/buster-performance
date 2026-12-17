#!/usr/bin/env python3
"""Apply minimal #ifdef BUSTER_WF_5318_CENSUS hooks to a copy of buster sources."""
import pathlib
import sys


def replace_once(text: str, old: str, new: str, label: str) -> str:
    n = text.count(old)
    if n != 1:
        raise RuntimeError(f"anchor {label!r} matched {n} times (expected 1)")
    return text.replace(old, new, 1)


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit("usage: apply_probe.py <buster_copy_root>")
    root = pathlib.Path(sys.argv[1])

    # 1. c_wavefront.c: include census header when enabled
    p_wf = root / "src/buster/compiler/c_wavefront.c"
    t = p_wf.read_text()
    t = replace_once(
        t,
        '#include "buster/compiler/c_wavefront_base.h"\n',
        '#include "buster/compiler/c_wavefront_base.h"\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '#include "buster/compiler/c_wavefront_5318_census.h"\n'
        '#endif\n',
        "c_wavefront.c include",
    )
    p_wf.write_text(t)

    # 2. c_wavefront_lower.c: branch logging + statement begin/end + func enter/leave
    p_lo = root / "src/buster/compiler/c_wavefront_lower.c"
    t = p_lo.read_text()

    # 2a. wf_member_lookup L1 hit/miss
    t = replace_once(
        t,
        '    if (__builtin_expect(c->full_key == fkey, 1))\n    {\n        result = c->packed_val;\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '    wf_c5318_log_br(WF5318_BR_EXPR_MEMB_L1, c->full_key == fkey);\n'
        '#endif\n'
        '    if (__builtin_expect(c->full_key == fkey, 1))\n    {\n        result = c->packed_val;\n',
        "wf_member_lookup",
    )

    # 2b. wf_eval_direct_call_hot branches
    t = replace_once(
        t,
        '                if (__builtin_expect(((uint32_t)(ak1 - WF_TOK_RPAREN) * (uint32_t)(ak1 - WF_TOK_COMMA)) == 0u, 1))\n'
        '                {\n'
        '                    WfVal lv = 0u;\n'
        '                    bool is_lf = false;\n'
        '                    if (__builtin_expect(ak == WF_TOK_IDENT, 1))\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_CALL_LEAF_SEP, ((uint32_t)(ak1 - WF_TOK_RPAREN) * (uint32_t)(ak1 - WF_TOK_COMMA)) == 0u);\n'
        '#endif\n'
        '                if (__builtin_expect(((uint32_t)(ak1 - WF_TOK_RPAREN) * (uint32_t)(ak1 - WF_TOK_COMMA)) == 0u, 1))\n'
        '                {\n'
        '                    WfVal lv = 0u;\n'
        '                    bool is_lf = false;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_log_br(WF5318_BR_CALL_ARG_IDENT, ak == WF_TOK_IDENT);\n'
        '#endif\n'
        '                    if (__builtin_expect(ak == WF_TOK_IDENT, 1))\n',
        "call_leaf_sep_and_ident",
    )
    t = replace_once(
        t,
        '                        p += 2u;\n'
        '                        if (ak1 == WF_TOK_RPAREN) goto wf_call_emit;\n',
        '                        p += 2u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                        wf_c5318_log_br(WF5318_BR_CALL_ARG_RPAREN, ak1 == WF_TOK_RPAREN);\n'
        '#endif\n'
        '                        if (ak1 == WF_TOK_RPAREN) goto wf_call_emit;\n',
        "call_arg_rparen",
    )
    t = replace_once(
        t,
        '            if (call_dst != WF_REG_RAX)\n'
        '            {\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_MOV_RR, 3u, call_dst, WF_REG_RAX, 0u, 0u, 0));\n'
        '            }\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_CALL_DST_RAX, call_dst != WF_REG_RAX);\n'
        '#endif\n'
        '            if (call_dst != WF_REG_RAX)\n'
        '            {\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_MOV_RR, 3u, call_dst, WF_REG_RAX, 0u, 0u, 0));\n'
        '            }\n',
        "call_dst_rax",
    )

    # 2c. Nested ({ ... }) stmt-expr body recursion guards
    t = replace_once(
        t,
        '            eng->fn_body_end = last_s;\n'
        '            wf_lower_function_body_fast(eng, tile, blk_s, last_s);\n',
        '            eng->fn_body_end = last_s;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_nested_body_enter();\n'
        '#endif\n'
        '            wf_lower_function_body_fast(eng, tile, blk_s, last_s);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_nested_body_leave();\n'
        '#endif\n',
        "nested_body_1",
    )
    t = replace_once(
        t,
        '        eng->fn_body_end = blk_end;\n'
        '        wf_lower_function_body_fast(eng, tile, blk_s, blk_end);\n',
        '        eng->fn_body_end = blk_end;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '        wf_c5318_nested_body_enter();\n'
        '#endif\n'
        '        wf_lower_function_body_fast(eng, tile, blk_s, blk_end);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '        wf_c5318_nested_body_leave();\n'
        '#endif\n',
        "nested_body_2",
    )

    # 2d. wf_eval_expr entry + all hot branch sites
    t = replace_once(
        t,
        '        uint32_t otop = 0u;\n'
        '        const uint32_t sb = eng->expr_stk_top;\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '        wf_c5318_mark_expr_call();\n'
        '#endif\n'
        '        uint32_t otop = 0u;\n'
        '        const uint32_t sb = eng->expr_stk_top;\n',
        "wf_eval_expr_enter",
    )
    t = replace_once(
        t,
        '                const uint8_t k = kinds[p];\n'
        '                if (__builtin_expect(k == WF_TOK_IDENT, 1))\n'
        '                {\n'
        '                    const uint32_t id = eng->tok_data[p];\n'
        '                    const uint8_t k1 = kinds[p + 1u];\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '                    if (__builtin_expect(k1 == WF_TOK_LPAREN, 0))\n',
        '                const uint8_t k = kinds[p];\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_IDENT, k == WF_TOK_IDENT);\n'
        '#endif\n'
        '                if (__builtin_expect(k == WF_TOK_IDENT, 1))\n'
        '                {\n'
        '                    const uint32_t id = eng->tok_data[p];\n'
        '                    const uint8_t k1 = kinds[p + 1u];\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_log_br(WF5318_BR_EXPR_LPAREN_CALL, k1 == WF_TOK_LPAREN);\n'
        '#endif\n'
        '                    if (__builtin_expect(k1 == WF_TOK_LPAREN, 0))\n',
        "expr_ident_lparen",
    )
    t = replace_once(
        t,
        '                    p += 1u;\n'
        '                    if (__builtin_expect((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u, 1)) goto wf_infix;\n'
        '                    break;\n'
        '                }\n'
        '                if (__builtin_expect(k == WF_TOK_INT, 1))\n'
        '                {\n'
        '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '                    goto wf_infix;\n'
        '                }\n'
        '                if ((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u)\n',
        '                    p += 1u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_log_br(WF5318_BR_EXPR_ATOM_POST, (wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u);\n'
        '#endif\n'
        '                    if (__builtin_expect((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u, 1)) goto wf_infix;\n'
        '                    break;\n'
        '                }\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_INT, k == WF_TOK_INT);\n'
        '#endif\n'
        '                if (__builtin_expect(k == WF_TOK_INT, 1))\n'
        '                {\n'
        '                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);\n'
        '                    d_osp &= ~UINT32_C(0xf000);\n'
        '                    goto wf_infix;\n'
        '                }\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_UNARY, (wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u);\n'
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
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    if ((wf_role_lut[k1] & BUSTER_WF_ROLE_TYPE_START) == 0u && k1 != WF_TOK_LBRACE)\n'
        '                    {\n'
        '                        wf_c5318_log_br(WF5318_BR_EXPR_CAST_ID, k1 == WF_TOK_IDENT);\n'
        '                        if (k1 == WF_TOK_IDENT)\n'
        '                        {\n'
        '                            wf_c5318_log_br(WF5318_BR_EXPR_CAST_TDEF, (wf_role_lut[kinds[p + 2u]] & BUSTER_WF_ROLE_AFTER_TDEF) != 0u);\n'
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
        '                if (__builtin_expect(pk == WF_TOK_ARROW || pk == WF_TOK_DOT, 1))\n'
        '                {\n'
        '                    const bool is_arr = (pk == WF_TOK_ARROW);\n',
        '        wf_postfix:\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '            for (;;)\n'
        '            {\n'
        '                const bool wf5318_pf = (wf_role_lut[kinds[p]] & BUSTER_WF_ROLE_POSTFIX) != 0u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_POST_LOOP, wf5318_pf);\n'
        '#endif\n'
        '                if (!wf5318_pf) break;\n'
        '                const uint8_t pk = kinds[p];\n'
        '                const uint8_t sv = wf_sreg[((d_osp >> 16) & 7u) + vsp];\n'
        '                d_osp &= ~UINT32_C(0xf000);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_POST_MEMB, pk == WF_TOK_ARROW || pk == WF_TOK_DOT);\n'
        '#endif\n'
        '                if (__builtin_expect(pk == WF_TOK_ARROW || pk == WF_TOK_DOT, 1))\n'
        '                {\n'
        '                    const bool is_arr = (pk == WF_TOK_ARROW);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_log_br(WF5318_BR_EXPR_ARROW_DOT, is_arr);\n'
        '#endif\n',
        "expr_postfix_loop",
    )
    t = replace_once(
        t,
        '        wf_infix:;\n'
        '            uint8_t ik = kinds[p];\n'
        '            if (__builtin_expect(((uint32_t)(ik == WF_TOK_RPAREN) & (uint32_t)(d_osp >= 0x01000000u)) != 0u, 0))\n'
        '            {\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '                do\n'
        '                {\n'
        '                    d_osp -= 0x01000000u;\n'
        '                    p += 1u;\n'
        '                    ik = kinds[p];\n'
        '                    if ((wf_role_lut[ik] & BUSTER_WF_ROLE_POSTFIX) != 0u) break;\n'
        '                }\n'
        '                while (ik == WF_TOK_RPAREN && d_osp >= 0x01000000u);\n'
        '            }\n'
        '\n'
        '            uint32_t push_op = wf_op_lut32[ik];\n'
        '            if (__builtin_expect((push_op | otop) == 0u, 0)) break;\n'
        '            p += 1u;\n'
        '            if (__builtin_expect(push_op < 0x100000u, 1))\n',
        '        wf_infix:;\n'
        '            uint8_t ik = kinds[p];\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_EXPR_RPAREN_D, d_osp >= 0x01000000u);\n'
        '            if (d_osp >= 0x01000000u) wf_c5318_log_br(WF5318_BR_EXPR_RPAREN_K, ik == WF_TOK_RPAREN);\n'
        '#endif\n'
        '            if (__builtin_expect(((uint32_t)(ik == WF_TOK_RPAREN) & (uint32_t)(d_osp >= 0x01000000u)) != 0u, 0))\n'
        '            {\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '                do\n'
        '                {\n'
        '                    d_osp -= 0x01000000u;\n'
        '                    p += 1u;\n'
        '                    ik = kinds[p];\n'
        '                    if ((wf_role_lut[ik] & BUSTER_WF_ROLE_POSTFIX) != 0u) break;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_log_br(WF5318_BR_EXPR_RPAREN_K, ik == WF_TOK_RPAREN && d_osp >= 0x01000000u);\n'
        '#endif\n'
        '                }\n'
        '                while (ik == WF_TOK_RPAREN && d_osp >= 0x01000000u);\n'
        '            }\n'
        '\n'
        '            uint32_t push_op = wf_op_lut32[ik];\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_EXPR_STOP, (push_op | otop) == 0u);\n'
        '#endif\n'
        '            if (__builtin_expect((push_op | otop) == 0u, 0)) break;\n'
        '            p += 1u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_EXPR_PUSH_LT, push_op < 0x100000u);\n'
        '#endif\n'
        '            if (__builtin_expect(push_op < 0x100000u, 1))\n',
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
        '                if (__builtin_expect((op_packed & 0x180u) == 0u, 1))\n',
        '            const uint32_t thresh = push_op & UINT32_C(0xffff8000);\n'
        '#pragma clang loop vectorize(disable) unroll(disable)\n'
        '            for (;;)\n'
        '            {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_REDUCE_LP, otop > thresh);\n'
        '#endif\n'
        '                if (!(otop > thresh)) break;\n'
        '                const uint32_t op_packed = otop;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_OSTK_POP, (d_osp & 0x3fu) != 0u);\n'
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
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_EXPR_OP_KIND, (op_packed & 0x180u) == 0u);\n'
        '#endif\n'
        '                if (__builtin_expect((op_packed & 0x180u) == 0u, 1))\n',
        "expr_reduce_loop",
    )
    t = replace_once(
        t,
        '                    const uint8_t tok = (uint8_t)((op_packed >> 9) & 0x3fu);\n'
        '                    if (tok == WF_TOK_ASSIGN)\n',
        '                    const uint8_t tok = (uint8_t)((op_packed >> 9) & 0x3fu);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_log_br(WF5318_BR_EXPR_IS_ASSIGN, tok == WF_TOK_ASSIGN);\n'
        '#endif\n'
        '                    if (tok == WF_TOK_ASSIGN)\n',
        "expr_is_assign",
    )
    t = replace_once(
        t,
        '                    if (__builtin_expect(((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u &&\n'
        '                                         (rv_lo & 0x210u) != 0x10u &&\n'
        '                                         ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u &&\n'
        '                                         (rv_lo & 0x6fu) != (uint32_t)target_reg,\n'
        '                                         1))\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_log_br(WF5318_BR_EXPR_BINOP_FAST,\n'
        '                                    ((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u &&\n'
        '                                    (rv_lo & 0x210u) != 0x10u &&\n'
        '                                    ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u &&\n'
        '                                    (rv_lo & 0x6fu) != (uint32_t)target_reg);\n'
        '#endif\n'
        '                    if (__builtin_expect(((rv_op_sz & 0x100u) | bad_l | bad_r | sz_bad) == 0u &&\n'
        '                                         (rv_lo & 0x210u) != 0x10u &&\n'
        '                                         ((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) == 0u &&\n'
        '                                         (rv_lo & 0x6fu) != (uint32_t)target_reg,\n'
        '                                         1))\n',
        "expr_binop_fast",
    )
    t = replace_once(
        t,
        '                wf_binop_cold:\n'
        '                    eng->expr_io[0] = lv;\n',
        '                wf_binop_cold:\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_mark_cold_call();\n'
        '#endif\n'
        '                    eng->expr_io[0] = lv;\n',
        "expr_binop_cold",
    )
    t = replace_once(
        t,
        '            if (__builtin_expect((push_op & 0x80u) != 0u, 0))\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_EXPR_SC_PUSH, (push_op & 0x80u) != 0u);\n'
        '#endif\n'
        '            if (__builtin_expect((push_op & 0x80u) != 0u, 0))\n',
        "expr_sc_push",
    )
    t = replace_once(
        t,
        '            eng->expr_vstk[sb + vsp++] = vtop;\n'
        '            if (otop != 0u)\n',
        '            eng->expr_vstk[sb + vsp++] = vtop;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_EXPR_OTOP_NZ, otop != 0u);\n'
        '#endif\n'
        '            if (otop != 0u)\n',
        "expr_otop_nz",
    )

    # 2e. wf_stmt_local_decl_warm: BR_DECL_STAR + volatile marking + int x = INT stock bypass
    t = replace_once(
        t,
        '            while (q < body_end)\n'
        '            {\n'
        '                const uint8_t pk = kinds[q];\n'
        '                if (pk == WF_TOK_STAR) { lpc = lc; lc = false; ty = wf_ty_ptr_warm(ty); q += 1u; }\n'
        '                else if (pk == WF_TOK_KW_CONST) { lc = true; q += 1u; }\n'
        '                else if (pk == WF_TOK_KW_RESTRICT || pk == WF_TOK_KW_VOLATILE) { q += 1u; }\n'
        '                else break;\n'
        '            }\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            bool wf5318_decl_vol = false;\n'
        '#endif\n'
        '            while (q < body_end)\n'
        '            {\n'
        '                const uint8_t pk = kinds[q];\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_DECL_STAR, pk == WF_TOK_STAR);\n'
        '                if (pk == WF_TOK_KW_VOLATILE) wf5318_decl_vol = true;\n'
        '#endif\n'
        '                if (pk == WF_TOK_STAR) { lpc = lc; lc = false; ty = wf_ty_ptr_warm(ty); q += 1u; }\n'
        '                else if (pk == WF_TOK_KW_CONST) { lc = true; q += 1u; }\n'
        '                else if (pk == WF_TOK_KW_RESTRICT || pk == WF_TOK_KW_VOLATILE) { q += 1u; }\n'
        '                else break;\n'
        '            }\n',
        "decl_star",
    )
    t = replace_once(
        t,
        '            wf_bind_push(eng, vid, nb);\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            if (wf5318_decl_vol) wf_c5318_mark_volatile_id(vid);\n'
        '#endif\n'
        '            wf_bind_push(eng, vid, nb);\n',
        "decl_vol_bind",
    )
    t = replace_once(
        t,
        '                    if (kinds[q] == WF_TOK_INT && (kinds[q + 1u] == WF_TOK_SEMI || kinds[q + 1u] == WF_TOK_COMMA))\n'
        '                    {\n'
        '                        iv = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[q++]);\n'
        '                    }\n',
        '                    if (kinds[q] == WF_TOK_INT && (kinds[q + 1u] == WF_TOK_SEMI || kinds[q + 1u] == WF_TOK_COMMA))\n'
        '                    {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                        wf_c5318_mark_stock_bypass();\n'
        '#endif\n'
        '                        iv = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[q++]);\n'
        '                    }\n',
        "decl_int_bypass",
    )

    # 2f. wf_lower_function_body_impl: statement begin/end + all 9 BR_STMT_* sites
    t = replace_once(
        t,
        '        const uint8_t k = kinds[p];\n'
        '\n'
        '        // #1 hottest: IDENT (label, typedef local decl, ultra-tiny `x = imm;` / `x = y;`, or general expr stmt)\n'
        '        if (__builtin_expect(k == WF_TOK_IDENT, 1))\n'
        '        {\n'
        '            const uint8_t k1 = kinds[p + 1u];\n'
        '            if (__builtin_expect(k1 == WF_TOK_COLON, 0))\n'
        '            {\n'
        '                const uint32_t glbl = wf_get_goto_label_cold(eng, datas[p]);\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)glbl));\n'
        '                p += 2u;\n'
        '                continue;\n'
        '            }\n'
        '            const WfBind lb = eng->binds[datas[p]];\n'
        '            if (__builtin_expect(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF, 0))\n'
        '            {\n'
        '                goto wf_stmt_local_decl;\n'
        '            }\n'
        '            if (k1 == WF_TOK_ASSIGN && kinds[p + 3u] == WF_TOK_SEMI)\n',
        '        const uint8_t k = kinds[p];\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '        uint8_t wf5318_cat = WF5318_CAT_EXPR_STMT;\n'
        '        wf_c5318_stmt_begin(eng, tile, p, body_end);\n'
        '        wf_c5318_log_br(WF5318_BR_STMT_IDENT, k == WF_TOK_IDENT);\n'
        '#endif\n'
        '\n'
        '        // #1 hottest: IDENT (label, typedef local decl, ultra-tiny `x = imm;` / `x = y;`, or general expr stmt)\n'
        '        if (__builtin_expect(k == WF_TOK_IDENT, 1))\n'
        '        {\n'
        '            const uint8_t k1 = kinds[p + 1u];\n'
        '            if (__builtin_expect(k1 == WF_TOK_COLON, 0))\n'
        '            {\n'
        '                const uint32_t glbl = wf_get_goto_label_cold(eng, datas[p]);\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_LABEL, 0u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_LABEL, (int32_t)glbl));\n'
        '                p += 2u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_stmt_end(eng, tile, p, body_end, WF5318_CAT_LABEL, 0u);\n'
        '#endif\n'
        '                continue;\n'
        '            }\n'
        '            const WfBind lb = eng->binds[datas[p]];\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_STMT_TDEF, wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF);\n'
        '#endif\n'
        '            if (__builtin_expect(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF, 0))\n'
        '            {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf5318_cat = WF5318_CAT_LOCAL_DECL_TDEF;\n'
        '#endif\n'
        '                goto wf_stmt_local_decl;\n'
        '            }\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_STMT_MICRO, k1 == WF_TOK_ASSIGN && kinds[p + 3u] == WF_TOK_SEMI);\n'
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
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                        wf_c5318_mark_stock_bypass();\n'
        '#endif\n'
        '                        goto wf_stmt_after;\n',
        "stmt_micro_bypass",
    )
    t = replace_once(
        t,
        '        // #2 hottest: closing brace `}` (inline fast close for if/else/while/{}, including `} else`!)\n'
        '        else if (__builtin_expect(k == WF_TOK_RBRACE, 1))\n',
        '        // #2 hottest: closing brace `}` (inline fast close for if/else/while/{}, including `} else`!)\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_STMT_RBRACE, k == WF_TOK_RBRACE);\n'
        '#endif\n'
        '        if (__builtin_expect(k == WF_TOK_RBRACE, 1))\n',
        "stmt_rbrace_open",
    )
    t = replace_once(
        t,
        '                if (__builtin_expect(((uint32_t)(fr.kind ^ 1u) | (uint32_t)(kinds[p] ^ WF_TOK_KW_ELSE)) == 0u, 0))\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_log_br(WF5318_BR_STMT_ELSE_FR, fr.kind == 1u);\n'
        '                if (fr.kind == 1u) wf_c5318_log_br(WF5318_BR_STMT_ELSE_KW, kinds[p] == WF_TOK_KW_ELSE);\n'
        '#endif\n'
        '                if (__builtin_expect(((uint32_t)(fr.kind ^ 1u) | (uint32_t)(kinds[p] ^ WF_TOK_KW_ELSE)) == 0u, 0))\n',
        "stmt_rbrace_else",
    )
    t = replace_once(
        t,
        '                eng->mop_count = smc;\n'
        '            }\n'
        '            continue;\n'
        '        }\n'
        '        // #3 hottest: `if` / `while` (single merged branch tested before LPAREN/RETURN; avoids 3-cycle imul!)\n'
        '        else if (__builtin_expect(((uint32_t)(k - WF_TOK_KW_IF) & ~UINT32_C(2)) == 0u, 1))\n',
        '                eng->mop_count = smc;\n'
        '            }\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_stmt_end(eng, tile, p, body_end, WF5318_CAT_RBRACE, 0u);\n'
        '#endif\n'
        '            continue;\n'
        '        }\n'
        '        // #3 hottest: `if` / `while` (single merged branch tested before LPAREN/RETURN; avoids 3-cycle imul!)\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_STMT_IFWHILE, ((uint32_t)(k - WF_TOK_KW_IF) & ~UINT32_C(2)) == 0u);\n'
        '#endif\n'
        '        if (__builtin_expect(((uint32_t)(k - WF_TOK_KW_IF) & ~UINT32_C(2)) == 0u, 1))\n',
        "stmt_ifwhile_open",
    )
    t = replace_once(
        t,
        '                if (kinds[p] == WF_TOK_RPAREN) p += 1u;\n'
        '                const uint8_t ckind = (uint8_t)(1u + (w_u << 1));\n',
        '                if (kinds[p] == WF_TOK_RPAREN) p += 1u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                const uint32_t wf5318_cond_end = p;\n'
        '#endif\n'
        '                const uint8_t ckind = (uint8_t)(1u + (w_u << 1));\n',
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
        '            if (__builtin_expect(sig8 == pat_vv0_9, 1)) p += 9u;\n'
        '            else goto wf_stmt_expr;\n'
        '        }\n'
        '        // #5 hottest: `return`\n'
        '        else if (k == WF_TOK_KW_RETURN)\n',
        '                else\n'
        '                {\n'
        '                    wf_fail_cold(eng, "control stack capacity exceeded");\n'
        '                }\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_stmt_end(eng, tile, p, body_end, is_while ? WF5318_CAT_WHILE_HDR : WF5318_CAT_IF_HDR, wf5318_cond_end);\n'
        '#endif\n'
        '            }\n'
        '            else\n'
        '            {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf_c5318_stmt_end(eng, tile, p, body_end, is_while ? WF5318_CAT_WHILE_HDR : WF5318_CAT_IF_HDR, p);\n'
        '#endif\n'
        '            }\n'
        '            continue;\n'
        '        }\n'
        '        // #4 hottest: `(` (`((void)(0));` / `(void)x;` assert skip + parenthesized expr stmt)\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_STMT_LPAREN, k == WF_TOK_LPAREN);\n'
        '#endif\n'
        '        if (k == WF_TOK_LPAREN)\n'
        '        {\n'
        '            uint64_t sig8 = 0u;\n'
        '            memcpy(&sig8, kinds + p + 1u, 8u);\n'
        '            const uint64_t pat_vv0_9 = (uint64_t)WF_TOK_LPAREN | ((uint64_t)WF_TOK_KW_VOID << 8) |\n'
        '                                       ((uint64_t)WF_TOK_RPAREN << 16) | ((uint64_t)WF_TOK_LPAREN << 24) |\n'
        '                                       ((uint64_t)WF_TOK_INT << 32) | ((uint64_t)WF_TOK_RPAREN << 40) |\n'
        '                                       ((uint64_t)WF_TOK_RPAREN << 48) | ((uint64_t)WF_TOK_SEMI << 56);\n'
        '            if (__builtin_expect(sig8 == pat_vv0_9, 1))\n'
        '            {\n'
        '                p += 9u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                wf5318_cat = WF5318_CAT_VOID_ZERO;\n'
        '                wf_c5318_mark_stock_bypass();\n'
        '#endif\n'
        '            }\n'
        '            else goto wf_stmt_expr;\n'
        '        }\n'
        '        // #5 hottest: `return`\n'
        '        else\n'
        '        {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_log_br(WF5318_BR_STMT_RETURN, k == WF_TOK_KW_RETURN);\n'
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
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_mark_stock_bypass();\n'
        '#endif\n'
        '                    rv = wf_val_pack(0u, BUSTER_WF_VAL_IMM, wf_ty_scalar(2u, false), (int32_t)datas[p++]);\n'
        '                }\n'
        '                else if (kinds[p] == WF_TOK_IDENT && kinds[p + 1u] == WF_TOK_SEMI && wf_bind_is_fast(eng->binds[datas[p]]))\n'
        '                {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                    wf_c5318_mark_stock_bypass();\n'
        '#endif\n'
        '                    rv = eng->binds[datas[p++]];\n'
        '                }\n',
        "stmt_return_bypass",
    )
    t = replace_once(
        t,
        '            if (kinds[p] == WF_TOK_SEMI) p += 1u;\n'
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
        '            if (__builtin_expect(csp < BUSTER_WF_MAX_CONTROL, 1))\n'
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
        '            if (kinds[p] == WF_TOK_SEMI) p += 1u;\n'
        '            if (p < body_end || eng->fn_is_main)\n'
        '            {\n'
        '                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_JMP_REL32, 2u, 0u, 0u, 0u, BUSTER_WF_MOP_FLAG_BRANCH, (int32_t)eng->fn_epilogue_label));\n'
        '            }\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf5318_cat = WF5318_CAT_RETURN_STMT;\n'
        '#endif\n'
        '        }\n'
        '        // #6: warm local declaration\n'
        '        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_DECL_KW) != 0u)\n'
        '        {\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf5318_cat = WF5318_CAT_LOCAL_DECL_KW;\n'
        '#endif\n'
        '        wf_stmt_local_decl:;\n'
        '            p = wf_stmt_local_decl_warm(eng, p);\n'
        '        }\n'
        '        else if (k == WF_TOK_SEMI)\n'
        '        {\n'
        '            p += 1u;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf5318_cat = WF5318_CAT_EMPTY_SEMI;\n'
        '#endif\n'
        '        }\n'
        '        else if (k == WF_TOK_LBRACE)\n'
        '        {\n'
        '            uint32_t csp = ctrl_st >> 8;\n'
        '            if (__builtin_expect(csp < BUSTER_WF_MAX_CONTROL, 1))\n'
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
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            wf_c5318_stmt_end(eng, tile, p, body_end, WF5318_CAT_LBRACE, 0u);\n'
        '#endif\n'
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
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '            const uint8_t ctrl_cat = ((wf_role_lut[k] & BUSTER_WF_ROLE_TYPE_START) != 0u) ? WF5318_CAT_LOCAL_DECL_COLD : WF5318_CAT_CTRL_OTHER;\n'
        '            wf_c5318_stmt_end(eng, tile, p, body_end, ctrl_cat, 0u);\n'
        '#endif\n'
        '            continue;\n'
        '        }\n'
        '        }\n'
        '        }\n'
        '        }\n'
        '        }\n'
        '\n'
        '    wf_stmt_after:;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '        wf_c5318_stmt_end(eng, tile, p, body_end, wf5318_cat, 0u);\n'
        '#endif\n',
        "stmt_tail_and_after",
    )

    # 2g. wf_lower_function enter/leave around wf_lower_function_body_fast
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
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '        wf_c5318_func_enter(eng, tile, body_start, body_end);\n'
        '#endif\n'
        '        wf_lower_function_body_fast(eng, tile, body_start + 1u, body_end);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '        wf_c5318_func_leave(eng);\n'
        '#endif\n'
        '    }\n',
        "wf_lower_function_wrap",
    )

    p_lo.write_text(t)

    # 3. tools/wavefront/wf_driver.c: add --stmt5318-dump PATH and --out-dir DIR
    p_dr = root / "tools/wavefront/wf_driver.c"
    t = p_dr.read_text()
    t = replace_once(
        t,
        '                                                        const char* record_path = NULL;\n',
        '                                                        const char* record_path = NULL;\n'
        '                                                        const char* stmt5318_dump = NULL;\n'
        '                                                        const char* out_dir = NULL;\n',
        "driver_vars",
    )
    t = replace_once(
        t,
        '                                                            else if (strcmp(a, "--record") == 0 && i + 1 < argc)\n'
        '                                                            {\n'
        '                                                                record_path = argv[++i];\n'
        '                                                            }\n',
        '                                                            else if (strcmp(a, "--record") == 0 && i + 1 < argc)\n'
        '                                                            {\n'
        '                                                                record_path = argv[++i];\n'
        '                                                            }\n'
        '                                                            else if (strcmp(a, "--stmt5318-dump") == 0 && i + 1 < argc)\n'
        '                                                            {\n'
        '                                                                stmt5318_dump = argv[++i];\n'
        '                                                            }\n'
        '                                                            else if (strcmp(a, "--out-dir") == 0 && i + 1 < argc)\n'
        '                                                            {\n'
        '                                                                out_dir = argv[++i];\n'
        '                                                            }\n',
        "driver_flags",
    )
    t = replace_once(
        t,
        '                                                            eng.pre_pool_off = !preamble_pool || do_census || record_path != NULL;\n',
        '                                                            eng.pre_pool_off = !preamble_pool || do_census || record_path != NULL;\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                                                            if (stmt5318_dump != NULL)\n'
        '                                                            {\n'
        '                                                                memset(&g_c5318, 0, sizeof(g_c5318));\n'
        '                                                                g_c5318.enabled = true;\n'
        '                                                            }\n'
        '#endif\n',
        "driver_enable",
    )
    t = replace_once(
        t,
        '                                                                if (fi != 0u) wf_engine_reset_warm(&eng);\n'
        '                                                                const char* dst_o = out_path;\n'
        '                                                                if (dst_o == NULL && !no_write)\n'
        '                                                                {\n'
        '                                                                    const char* slash = strrchr(in_files[fi], \'/\');\n'
        '                                                                    const char* base = slash != NULL ? slash + 1 : in_files[fi];\n'
        '                                                                    size_t blen = strlen(base);\n'
        '                                                                    if (blen >= 2u && base[blen - 2u] == \'.\' && base[blen - 1u] == \'c\') blen -= 2u;\n'
        '                                                                    snprintf(obuf, sizeof(obuf), "%.*s.o", (int)blen, base);\n'
        '                                                                    dst_o = obuf;\n'
        '                                                                }\n',
        '                                                                if (fi != 0u) wf_engine_reset_warm(&eng);\n'
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                                                                wf_c5318_begin_tu(fi);\n'
        '#endif\n'
        '                                                                const char* dst_o = out_path;\n'
        '                                                                if (dst_o == NULL && !no_write)\n'
        '                                                                {\n'
        '                                                                    if (out_dir != NULL)\n'
        '                                                                    {\n'
        '                                                                        snprintf(obuf, sizeof(obuf), "%s/%04u.o", out_dir, fi);\n'
        '                                                                        dst_o = obuf;\n'
        '                                                                    }\n'
        '                                                                    else\n'
        '                                                                    {\n'
        '                                                                        const char* slash = strrchr(in_files[fi], \'/\');\n'
        '                                                                        const char* base = slash != NULL ? slash + 1 : in_files[fi];\n'
        '                                                                        size_t blen = strlen(base);\n'
        '                                                                        if (blen >= 2u && base[blen - 2u] == \'.\' && base[blen - 1u] == \'c\') blen -= 2u;\n'
        '                                                                        snprintf(obuf, sizeof(obuf), "%.*s.o", (int)blen, base);\n'
        '                                                                        dst_o = obuf;\n'
        '                                                                    }\n'
        '                                                                }\n',
        "driver_tu_and_outdir",
    )
    t = replace_once(
        t,
        '                                                                    if (!done)\n'
        '                                                                    {\n'
        '                                                                        fflush(stdout);\n'
        '                                                                        _exit(0);\n'
        '                                                                    }\n',
        '#ifdef BUSTER_WF_5318_CENSUS\n'
        '                                                                    if (!done && stmt5318_dump != NULL)\n'
        '                                                                    {\n'
        '                                                                        if (!wf_c5318_write_dump(stmt5318_dump, in_count))\n'
        '                                                                        {\n'
        '                                                                            fprintf(stderr, "fatal error: failed to write %s\\n", stmt5318_dump);\n'
        '                                                                            result = 1;\n'
        '                                                                            done = true;\n'
        '                                                                        }\n'
        '                                                                        else\n'
        '                                                                        {\n'
        '                                                                            printf("wf5318 dump %s: tus=%u funcs=%u stmts=%u body_toks=%u br_evs=%u\\n",\n'
        '                                                                                   stmt5318_dump, in_count, g_c5318.func_count, g_c5318.stmt_count,\n'
        '                                                                                   g_c5318.body_tok_count, g_c5318.br_ev_count);\n'
        '                                                                        }\n'
        '                                                                    }\n'
        '#endif\n'
        '                                                                    if (!done)\n'
        '                                                                    {\n'
        '                                                                        fflush(stdout);\n'
        '                                                                        _exit(0);\n'
        '                                                                    }\n',
        "driver_write_dump",
    )
    p_dr.write_text(t)
    print("apply_probe.py: patched cleanly")


if __name__ == "__main__":
    main()
