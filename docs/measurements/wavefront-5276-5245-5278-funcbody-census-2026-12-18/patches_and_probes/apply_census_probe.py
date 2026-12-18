#!/usr/bin/env python3
"""
Apply disposable 1-pass dynamic census probe (#5276, #5245 P2, #5278 C1/C2) to a copied source tree.
Zero production changes; produces 100% SHA-256 byte-identical .o files across all 7 corpora.
"""
import os, shutil, sys

repo = sys.argv[1]
probe_hdr = sys.argv[2]
shutil.copyfile(probe_hdr, os.path.join(repo, "src/buster/compiler/census_probe_5276.h"))

def patch_file(rel, replacements):
    path = os.path.join(repo, rel)
    with open(path, "r") as f:
        text = f.read()
    for i, (old, new) in enumerate(replacements):
        cnt = text.count(old)
        if cnt != 1:
            raise RuntimeError(f"{rel} anchor #{i} matched {cnt} times:\n{old[:240]}")
        text = text.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(text)
    print(f"patched {rel} ({len(replacements)} edits)")

# 0. Include probe header in c_wavefront.c before c_wavefront_encode.c
patch_file("src/buster/compiler/c_wavefront.c", [
    (
        "#include \"buster/compiler/c_wavefront_encode.c\"\n",
        "#include \"buster/compiler/census_probe_5276.h\"\n#include \"buster/compiler/c_wavefront_encode.c\"\n"
    ),
])

# 1. Instrument all 4 target sites in c_wavefront_lower.c
patch_file("src/buster/compiler/c_wavefront_lower.c", [
    # Track total mops emitted right before flush in wf_flush_mops_cold / end of function?
    # Better: count mops in wf_emit_mop_fast? No, fast paths write directly to eng->mops!
    # Best: count inside wf_encode_flush (where EVERY mop in the entire unit is flushed)!
    # Wait: let's check wf_encode_flush in c_wavefront_encode.c separately below!

    # ---- PART C1: wf_eval_sizeof_size_cold ----
    (
        "    // Ultra-fast 1-ZMM lane for `sizeof(\"...\")`",
        "    g_c5276.sizeof_total += 1u;\n    // Ultra-fast 1-ZMM lane for `sizeof(\"...\")`"
    ),
    (
        "                result = (uint32_t)__builtin_ctzll(qm) + 1u;\n                done = true;",
        "                g_c5276.sizeof_str_fast += 1u;\n                result = (uint32_t)__builtin_ctzll(qm) + 1u;\n                done = true;"
    ),
    (
        "                result = wf_unescape_str_cold(eng->src + sd + 1u, slen, NULL) + 1u;\n                done = true;",
        "                g_c5276.sizeof_str_fast += 1u;\n                result = wf_unescape_str_cold(eng->src + sd + 1u, slen, NULL) + 1u;\n                done = true;"
    ),
    (
        "            if (cn == q && !(q < end && kinds[q] == WF_TOK_LBRACE))\n            {\n                sz = is_align ? wf_type_align(eng, ty) : wf_type_byte_size_fast(eng, ty);",
        "            if (cn == q && !(q < end && kinds[q] == WF_TOK_LBRACE))\n            {\n                g_c5276.sizeof_type_name += 1u;\n                sz = is_align ? wf_type_align(eng, ty) : wf_type_byte_size_fast(eng, ty);"
    ),
    (
        "                uint32_t str_sz = 0u;\n                const uint32_t ety = wf_infer_expr_type_cold(eng, p, uend, &str_sz);",
        "                g_c5276.sizeof_compound_lit += 1u;\n                g_c5276.cur_infer_caller = 0u;\n                uint32_t str_sz = 0u;\n                const uint32_t ety = wf_infer_expr_type_cold(eng, p, uend, &str_sz);"
    ),
    (
        "                uint32_t str_sz = 0u;\n                const uint32_t ety = wf_infer_expr_type_cold(eng, uend == q ? p + 1u : p, uend == q ? rp : uend, &str_sz);",
        "                g_c5276.sizeof_paren_expr += 1u;\n                g_c5276.cur_infer_caller = 1u;\n                uint32_t str_sz = 0u;\n                const uint32_t ety = wf_infer_expr_type_cold(eng, uend == q ? p + 1u : p, uend == q ? rp : uend, &str_sz);"
    ),
    (
        "            uint32_t str_sz = 0u;\n            const uint32_t ety = wf_infer_expr_type_cold(eng, u0, uend, &str_sz);",
        "            g_c5276.sizeof_unary_expr += 1u;\n            g_c5276.cur_infer_caller = 2u;\n            uint32_t str_sz = 0u;\n            const uint32_t ety = wf_infer_expr_type_cold(eng, u0, uend, &str_sz);"
    ),
    # Caller 3 (non-sizeof struct-init at line 11590)
    (
        "                            const uint32_t ety = wf_infer_expr_type_cold(eng, p, pe, NULL);",
        "                            g_c5276.cur_infer_caller = 3u;\n                            const uint32_t ety = wf_infer_expr_type_cold(eng, p, pe, NULL);"
    ),
    # Inside wf_infer_expr_type_cold
    (
        "    // Fast path for the ~90% of sizeof/struct-init queries: `(x)`, `x`, `*(p)`, `a[0]`, `p->f`, `s.f`, `0`, `\"str\"`!\n    uint32_t fs = s;\n    uint32_t fe = e;",
        "    const uint32_t c_caller = g_c5276.cur_infer_caller < 4u ? g_c5276.cur_infer_caller : 3u;\n"
        "    const uint32_t c_span = e > s ? (e - s) : 0u;\n"
        "    const uint32_t c_sb = wf_c5276_span_bucket(c_span);\n"
        "    g_c5276.infer_total += 1u;\n"
        "    g_c5276.infer_by_caller[c_caller] += 1u;\n"
        "    g_c5276.infer_span_bucket[c_sb] += 1u;\n"
        "    g_c5276.infer_caller_span[c_caller][c_sb] += 1u;\n"
        "    uint32_t c_form = 7u;\n"
        "    // Fast path for the ~90% of sizeof/struct-init queries: `(x)`, `x`, `*(p)`, `a[0]`, `p->f`, `s.f`, `0`, `\"str\"`!\n    uint32_t fs = s;\n    uint32_t fe = e;"
    ),
    (
        "        // Only strip outer parens if the opening '(' matches the final ')' (no earlier close at depth < pd).\n        const uint32_t rp = wf_find_rparen_depth(tile->rparen_mask, tile->paren_depth, fs + 1u, fe, tile->paren_depth[fs]);",
        "        g_c5276.infer_outer_rparen_calls += 1u;\n"
        "        if (fe - fs <= 7u) g_c5276.infer_outer_rparen_short += 1u;\n"
        "        // Only strip outer parens if the opening '(' matches the final ')' (no earlier close at depth < pd).\n        const uint32_t rp = wf_find_rparen_depth(tile->rparen_mask, tile->paren_depth, fs + 1u, fe, tile->paren_depth[fs]);"
    ),
    (
        "                ty = (wf_bind_sym_kind(b) == WF_SYM_FUNC) ? wf_ty_fnptr(wf_val_type(b)) : wf_val_type(b);\n                fast_done = true;",
        "                ty = (wf_bind_sym_kind(b) == WF_SYM_FUNC) ? wf_ty_fnptr(wf_val_type(b)) : wf_val_type(b);\n                fast_done = true;\n                c_form = 0u;"
    ),
    (
        "            else if (fk0 == WF_TOK_INT || fk0 == WF_TOK_CHAR)\n            {\n                fast_done = true;\n            }\n            else if (fk0 == WF_TOK_INT64)\n            {\n                const uint32_t iid = datas[fs];\n                ty = iid < eng->i64_count ? eng->i64_type[iid] : wf_ty_scalar(3u, false);\n                fast_done = true;\n            }\n            else if (fk0 == WF_TOK_FLOAT)\n            {\n                const uint32_t fid = datas[fs];\n                ty = (fid < eng->f64_count && eng->f64_is_f32[fid] != 0u) ? wf_ty_float(0u) : wf_ty_float(1u);\n                fast_done = true;\n            }",
        "            else if (fk0 == WF_TOK_INT || fk0 == WF_TOK_CHAR)\n            {\n                fast_done = true; c_form = 4u;\n            }\n            else if (fk0 == WF_TOK_INT64)\n            {\n                const uint32_t iid = datas[fs];\n                ty = iid < eng->i64_count ? eng->i64_type[iid] : wf_ty_scalar(3u, false);\n                fast_done = true; c_form = 4u;\n            }\n            else if (fk0 == WF_TOK_FLOAT)\n            {\n                const uint32_t fid = datas[fs];\n                ty = (fid < eng->f64_count && eng->f64_is_f32[fid] != 0u) ? wf_ty_float(0u) : wf_ty_float(1u);\n                fast_done = true; c_form = 4u;\n            }"
    ),
    (
        "            while (is + 2u < ie && kinds[is] == WF_TOK_LPAREN && kinds[ie - 1u] == WF_TOK_RPAREN &&\n                   kinds[is + 1u] != WF_TOK_LBRACE &&\n                   wf_find_rparen_depth(tile->rparen_mask, tile->paren_depth, is + 1u, ie, tile->paren_depth[is]) == ie - 1u)",
        "            while (is + 2u < ie && kinds[is] == WF_TOK_LPAREN && kinds[ie - 1u] == WF_TOK_RPAREN &&\n                   kinds[is + 1u] != WF_TOK_LBRACE &&\n                   (g_c5276.infer_deref_rparen_calls += 1u, g_c5276.infer_deref_rparen_short += (uint64_t)(ie - is <= 7u),\n                    wf_find_rparen_depth(tile->rparen_mask, tile->paren_depth, is + 1u, ie, tile->paren_depth[is]) == ie - 1u))"
    ),
    (
        "                ty = wf_ty_deref_ext(eng, bty);\n                fast_done = true;",
        "                ty = wf_ty_deref_ext(eng, bty);\n                fast_done = true; c_form = 1u;"
    ),
    (
        "                ty = wf_ty_strip_bitfield(wf_val_type(wf_member_lookup(eng, sid, datas[fs + 2u])));\n                fast_done = true;",
        "                ty = wf_ty_strip_bitfield(wf_val_type(wf_member_lookup(eng, sid, datas[fs + 2u])));\n                fast_done = true; c_form = 2u;"
    ),
    (
        "            ty = wf_ty_is_vector(eng, bty) ? wf_vec_elem_ty(eng, bty) : wf_ty_deref_ext(eng, bty);\n            fast_done = true;",
        "            ty = wf_ty_is_vector(eng, bty) ? wf_vec_elem_ty(eng, bty) : wf_ty_deref_ext(eng, bty);\n            fast_done = true; c_form = 3u;"
    ),
    (
        "    uint32_t cur_s = fs;\n    uint32_t cur_e = fe;\n    uint32_t str_bytes = 0u;\n\n    for (uint32_t guard = 0u; !fast_done && guard < 128u; guard += 1u)",
        "    if (fast_done) { g_c5276.infer_fast_done += 1u; g_c5276.infer_form[c_form] += 1u; }\n"
        "    else { g_c5276.infer_slow_path += 1u; g_c5276.infer_form[fs >= fe ? 7u : (c_span <= 7u ? 5u : 6u)] += 1u; }\n"
        "    uint32_t cur_s = fs;\n    uint32_t cur_e = fe;\n    uint32_t str_bytes = 0u;\n\n    for (uint32_t guard = 0u; !fast_done && guard < 128u; guard += 1u)"
    ),

    # ---- PART B2: wf_eval_expr binop & unary IMM census ----
    (
        "                    const uint8_t tok = (uint8_t)((op_packed >> 9) & 0x3fu);\n                    if (tok == WF_TOK_ASSIGN)",
        "                    const uint8_t tok = (uint8_t)((op_packed >> 9) & 0x3fu);\n                    g_c5276.binop_total += 1u;\n                    if (tok == WF_TOK_ASSIGN)"
    ),
    (
        "                            vtop = wf_val_pack(sreg_v, 0u, lv_ty, 0);\n                            d_osp &= ~UINT32_C(0xf000);\n                            continue;\n                        }\n                        goto wf_binop_cold;",
        "                            g_c5276.binop_assign_fast += 1u;\n                            vtop = wf_val_pack(sreg_v, 0u, lv_ty, 0);\n                            d_osp &= ~UINT32_C(0xf000);\n                            continue;\n                        }\n                        g_c5276.binop_assign_cold += 1u;\n                        goto wf_binop_cold;"
    ),
    (
        "                        const uint32_t res_ty = is_cmp ? 2u : ((op_idx == 9u || op_idx == 10u) ? l_eff : (l_eff | r_eff));\n                        vtop = (uint64_t)target_reg | ((uint64_t)res_ty << 8);\n                        d_osp = (d_osp & ~UINT32_C(0xf000)) | (is_cmp ? ((uint32_t)cc << 12) : 0u);\n                        continue;\n                    }\n                wf_binop_cold:\n                    eng->expr_io[0] = lv;\n                    eng->expr_io[1] = (uint64_t)tok | ((uint64_t)target_reg << 8);\n                    eng->expr_io[2] = rv;\n                    eng->mop_count = mc;\n                    vtop = wf_expr_binop_io_cold(eng);\n                    mc = eng->mop_count;",
        "                        g_c5276.binop_alu_fast += 1u;\n"
        "                        if ((rv_lo & BUSTER_WF_VAL_IMM) != 0u && wf_val_disp(rv) == 0 &&\n"
        "                            (tok == WF_TOK_PLUS || tok == WF_TOK_MINUS || tok == WF_TOK_BITOR || tok == WF_TOK_BITXOR || tok == WF_TOK_SHL || tok == WF_TOK_SHR))\n"
        "                            g_c5276.binop_zero_id_add_sub_or_xor_sh += 1u;\n"
        "                        const uint32_t res_ty = is_cmp ? 2u : ((op_idx == 9u || op_idx == 10u) ? l_eff : (l_eff | r_eff));\n"
        "                        vtop = (uint64_t)target_reg | ((uint64_t)res_ty << 8);\n"
        "                        d_osp = (d_osp & ~UINT32_C(0xf000)) | (is_cmp ? ((uint32_t)cc << 12) : 0u);\n"
        "                        continue;\n"
        "                    }\n"
        "                wf_binop_cold:\n"
        "                    g_c5276.binop_cold_total += 1u;\n"
        "                    if (tok == WF_TOK_STAR && (rv_lo & BUSTER_WF_VAL_IMM) != 0u && wf_val_disp(rv) == 1) g_c5276.binop_one_id_mul += 1u;\n"
        "                    const uint32_t c_mc0 = mc;\n"
        "                    const uint32_t c_fgen0 = eng->flush_gen;\n"
        "                    eng->expr_io[0] = lv;\n"
        "                    eng->expr_io[1] = (uint64_t)tok | ((uint64_t)target_reg << 8);\n"
        "                    eng->expr_io[2] = rv;\n"
        "                    eng->mop_count = mc;\n"
        "                    vtop = wf_expr_binop_io_cold(eng);\n"
        "                    mc = eng->mop_count;\n"
        "                    if (((lv_lo & rv_lo) & BUSTER_WF_VAL_IMM) != 0u) {\n"
        "                        const uint64_t dm = (eng->flush_gen == c_fgen0 && mc >= c_mc0) ? (uint64_t)(mc - c_mc0) : 0u;\n"
        "                        g_c5276.binop_imm_imm_total += 1u;\n"
        "                        const bool l_pi = (lv_ty & ~7u) == 0u;\n"
        "                        const bool r_pi = (rv_ty & ~7u) == 0u;\n"
        "                        if (lv_ty == 2u && rv_ty == 2u) {\n"
        "                            g_c5276.binop_imm_imm_i32_cold += 1u;\n"
        "                            if (tok < 64u) g_c5276.binop_imm_imm_i32_by_op[tok] += 1u;\n"
        "                            if (dm > 0u) g_c5276.binop_imm_imm_i32_not_folded_mops += dm;\n"
        "                        } else if (l_pi && r_pi) {\n"
        "                            const uint32_t msz = ((lv_ty & 3u) > (rv_ty & 3u)) ? (lv_ty & 3u) : (rv_ty & 3u);\n"
        "                            if (msz <= 2u) {\n"
        "                                g_c5276.binop_imm_imm_sub32_u32_slow += 1u;\n"
        "                                if (tok < 64u) g_c5276.binop_imm_imm_sub32_by_op[tok] += 1u;\n"
        "                            } else {\n"
        "                                g_c5276.binop_imm_imm_i64_unfolded += 1u;\n"
        "                                if (tok < 64u) g_c5276.binop_imm_imm_i64_by_op[tok] += 1u;\n"
        "                                g_c5276.binop_imm_imm_i64_mops += dm;\n"
        "                            }\n"
        "                        } else {\n"
        "                            g_c5276.binop_imm_imm_other += 1u;\n"
        "                            g_c5276.binop_imm_imm_other_mops += dm;\n"
        "                        }\n"
        "                    }"
    ),
    # Unary cold IMM census
    (
        "                    eng->expr_io[0] = vtop;\n                    eng->expr_io[1] = (uint64_t)uop | ((uint64_t)target_reg << 8) | ((uint64_t)cty << 16);\n                    eng->mop_count = mc;\n                    vtop = wf_expr_unary_io_cold(eng);\n                    mc = eng->mop_count;",
        "                    g_c5276.unary_cold_total += 1u;\n"
        "                    const WfVal c_uv0 = vtop;\n"
        "                    const uint32_t c_umc0 = mc;\n"
        "                    const uint32_t c_ufg0 = eng->flush_gen;\n"
        "                    eng->expr_io[0] = vtop;\n"
        "                    eng->expr_io[1] = (uint64_t)uop | ((uint64_t)target_reg << 8) | ((uint64_t)cty << 16);\n"
        "                    eng->mop_count = mc;\n"
        "                    vtop = wf_expr_unary_io_cold(eng);\n"
        "                    mc = eng->mop_count;\n"
        "                    if (wf_val_is_imm(c_uv0)) {\n"
        "                        const uint64_t udm = (eng->flush_gen == c_ufg0 && mc >= c_umc0) ? (uint64_t)(mc - c_umc0) : 0u;\n"
        "                        g_c5276.unary_cold_imm_total += 1u;\n"
        "                        if (uop == 0xfeu) {\n"
        "                            if (wf_val_is_imm(vtop) && udm == 0u) g_c5276.unary_cold_imm_cast_folded += 1u;\n"
        "                            else { g_c5276.unary_cold_imm_cast_unfolded += 1u; g_c5276.unary_cold_imm_cast_unfolded_mops += udm; }\n"
        "                        } else if (uop == WF_TOK_LNOT) {\n"
        "                            g_c5276.unary_cold_imm_lnot_folded += 1u;\n"
        "                        } else if (uop == WF_TOK_MINUS || uop == WF_TOK_BITNOT) {\n"
        "                            if (wf_val_is_imm(vtop) && udm == 0u) g_c5276.unary_cold_imm_neg_not_32_folded += 1u;\n"
        "                            else { g_c5276.unary_cold_imm_neg_not_64_unfolded += 1u; g_c5276.unary_cold_imm_neg_not_64_mops += udm; }\n"
        "                        } else {\n"
        "                            g_c5276.unary_cold_imm_other += 1u; g_c5276.unary_cold_imm_other_mops += udm;\n"
        "                        }\n"
        "                    }"
    ),

    # ---- PART A: wf_lower_function_body_impl ----
    (
        "        const uint8_t k = kinds[p];\n\n        // #1 hottest: IDENT",
        "        const uint8_t k = kinds[p];\n"
        "        g_c5276.stmt_total += 1u;\n"
        "        if (k == WF_TOK_IDENT) {\n"
        "            const WfBind c_lb = eng->binds[datas[p]];\n"
        "            const bool c_td = (kinds[p + 1u] != WF_TOK_COLON && wf_bind_sym_kind(c_lb) == WF_SYM_TYPEDEF);\n"
        "            wf_c5276_push_stmt(c_td ? (uint8_t)(0x80u | k) : k);\n"
        "        } else { wf_c5276_push_stmt(k); }\n\n        // #1 hottest: IDENT"
    ),
    (
        "            if (__builtin_expect(k1 == WF_TOK_COLON, 0))\n            {\n                const uint32_t glbl = wf_get_goto_label_cold(eng, datas[p]);",
        "            g_c5276.stmt_ident_total += 1u;\n"
        "            if (__builtin_expect(k1 == WF_TOK_COLON, 0))\n            {\n                g_c5276.stmt_ident_label += 1u;\n                const uint32_t glbl = wf_get_goto_label_cold(eng, datas[p]);"
    ),
    (
        "            if (__builtin_expect(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF, 0))\n            {\n                goto wf_stmt_local_decl;\n            }",
        "            if (__builtin_expect(wf_bind_sym_kind(lb) == WF_SYM_TYPEDEF, 0))\n            {\n"
        "                g_c5276.stmt_ident_typedef += 1u;\n"
        "                if (k1 == WF_TOK_LPAREN) {\n"
        "                    g_c5276.stmt_ident_typedef_lparen += 1u;\n"
        "                    const uint8_t k2t = kinds[p + 2u];\n"
        "                    if (k2t == WF_TOK_STAR) g_c5276.stmt_ident_typedef_lparen_star += 1u;\n"
        "                    else if (k2t == WF_TOK_IDENT) g_c5276.stmt_ident_typedef_lparen_ident += 1u;\n"
        "                    else if (k2t == WF_TOK_LPAREN) g_c5276.stmt_ident_typedef_lparen_lparen += 1u;\n"
        "                    else g_c5276.stmt_ident_typedef_lparen_other += 1u;\n"
        "                    if (g_c5276.tdef_lp_samples < 64u) {\n"
        "                        const uint32_t si = g_c5276.tdef_lp_samples++;\n"
        "                        for (uint32_t ti = 0u; ti < 8u; ti += 1u) g_c5276.tdef_lp_toks[si][ti] = (p + ti < body_end) ? kinds[p + ti] : 0u;\n"
        "                    }\n"
        "                }\n"
        "                goto wf_stmt_local_decl;\n            }\n"
        "            if (k1 == WF_TOK_LPAREN) {\n"
        "                uint32_t cp = p + 2u; uint32_t cd = 1u;\n"
        "                while (cp < body_end && cd > 0u) { if (kinds[cp] == WF_TOK_LPAREN) cd++; else if (kinds[cp] == WF_TOK_RPAREN) cd--; cp++; }\n"
        "                if (cp < body_end && kinds[cp] == WF_TOK_SEMI) g_c5276.stmt_ident_call_stmt += 1u;\n"
        "            }"
    ),
    (
        "                        eng->mop_count = mc;\n                        p += 4u;\n                        goto wf_stmt_after;",
        "                        g_c5276.stmt_ident_assign_fast += 1u;\n                        eng->mop_count = mc;\n                        p += 4u;\n                        goto wf_stmt_after;"
    ),
    (
        "        wf_stmt_expr:;\n            const uint32_t before = p;",
        "            g_c5276.stmt_ident_expr_fallthrough += 1u;\n        wf_stmt_expr:;\n            const uint32_t before = p;"
    ),
    (
        "        else if (__builtin_expect(k == WF_TOK_RBRACE, 1))\n        {\n            const uint8_t closed_d = (uint8_t)(bdepths[p] + 1u);",
        "        else if (__builtin_expect(k == WF_TOK_RBRACE, 1))\n        {\n            g_c5276.stmt_rbrace += 1u;\n            const uint8_t closed_d = (uint8_t)(bdepths[p] + 1u);"
    ),
    (
        "            const bool is_while = (k == WF_TOK_KW_WHILE);\n            p += 1u;",
        "            const bool is_while = (k == WF_TOK_KW_WHILE);\n            if (is_while) g_c5276.stmt_while += 1u; else g_c5276.stmt_if += 1u;\n            p += 1u;"
    ),
    (
        "            if (__builtin_expect(sig8 == pat_vv0_9, 1))\n            {\n                p += 9u;\n            }\n            else\n            {\n                goto wf_stmt_expr;\n            }",
        "            if (__builtin_expect(sig8 == pat_vv0_9, 1))\n            {\n                g_c5276.stmt_lparen_void0 += 1u;\n                p += 9u;\n            }\n            else\n            {\n                g_c5276.stmt_lparen_other += 1u;\n                goto wf_stmt_expr;\n            }"
    ),
    (
        "        else if (k == WF_TOK_KW_RETURN)\n        {\n            p += 1u;",
        "        else if (k == WF_TOK_KW_RETURN)\n        {\n            g_c5276.stmt_return += 1u;\n            p += 1u;"
    ),
    (
        "        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_DECL_KW) != 0u)\n        {\n        wf_stmt_local_decl:;",
        "        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_DECL_KW) != 0u)\n        {\n            g_c5276.stmt_decl_kw += 1u;\n        wf_stmt_local_decl:;"
    ),
    (
        "        else if (k == WF_TOK_SEMI)\n        {\n            p += 1u;\n        }",
        "        else if (k == WF_TOK_SEMI)\n        {\n            g_c5276.stmt_semi += 1u;\n            p += 1u;\n        }"
    ),
    (
        "        else if (k == WF_TOK_LBRACE)\n        {\n            uint32_t csp = ctrl_st >> 8;",
        "        else if (k == WF_TOK_LBRACE)\n        {\n            g_c5276.stmt_lbrace += 1u;\n            uint32_t csp = ctrl_st >> 8;"
    ),
    (
        "        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u)\n        {\n            goto wf_stmt_expr;\n        }\n        else\n        {\n            const uint64_t cr = wf_stmt_ctrl_warm(eng, p, ctrl_st >> 8);",
        "        else if ((wf_role_lut[k] & BUSTER_WF_ROLE_UNARY) != 0u)\n        {\n            g_c5276.stmt_unary += 1u;\n            goto wf_stmt_expr;\n        }\n        else\n        {\n            g_c5276.stmt_ctrl_warm += 1u;\n            const uint64_t cr = wf_stmt_ctrl_warm(eng, p, ctrl_st >> 8);"
    ),
    (
        "    wf_stmt_after:;\n        if (__builtin_expect((uint8_t)ctrl_st == 255u, 0))\n        {",
        "    wf_stmt_after:;\n        g_c5276.stmt_after_checked += 1u;\n        if (__builtin_expect((uint8_t)ctrl_st == 255u, 0))\n        {\n            g_c5276.stmt_after_255 += 1u;"
    ),

    # ---- PART C2: wf_lower_function & wf_scan_addr_taken_cold ----
    (
        "    eng->fn_at_bloom = 0u;\n    eng->fn_nat = 0u;\n    if (__builtin_expect(tile->has_amp && body_start + 2u < body_end, 1))",
        "    eng->fn_at_bloom = 0u;\n    eng->fn_nat = 0u;\n"
        "    g_c5276.fn_total += 1u;\n"
        "    g_c5276.fn_body_toks += (body_end > body_start ? (body_end - body_start) : 0u);\n"
        "    bool c_has_raw_amp = false;\n"
        "    bool c_has_decl_in_body = false;\n"
        "    for (uint32_t ci = body_start + 1u; ci < body_end; ci += 1u) {\n"
        "        const uint8_t ck = tile->kind[ci];\n"
        "        if (ck == WF_TOK_AMP) c_has_raw_amp = true;\n"
        "        if ((wf_role_lut[ck] & BUSTER_WF_ROLE_DECL_KW) != 0u || (ck == WF_TOK_IDENT && wf_bind_sym_kind(eng->binds[tile->data[ci]]) == WF_SYM_TYPEDEF)) c_has_decl_in_body = true;\n"
        "    }\n"
        "    if (!c_has_raw_amp) g_c5276.fn_zero_raw_amp += 1u;\n"
        "    if (!tile->has_amp || body_start + 2u >= body_end) g_c5276.fn_no_tile_amp += 1u;\n"
        "    if (__builtin_expect(tile->has_amp && body_start + 2u < body_end, 1))"
    ),
    (
        "        if (any != 0u)\n        {\n            wf_scan_addr_taken_cold(eng, body_start, body_end);\n        }",
        "        if (any != 0u)\n        {\n"
        "            g_c5276.fn_scan_called += 1u;\n"
        "            if (nparams == 0u && !c_has_decl_in_body) g_c5276.fn_scan_no_params_no_decls += 1u;\n"
        "            wf_scan_addr_taken_cold(eng, body_start, body_end);\n"
        "            if (eng->fn_nat == 0u) g_c5276.fn_scan_nat_zero += 1u;\n"
        "        } else {\n"
        "            g_c5276.fn_mask_zero_skipped += 1u;\n"
        "            if (c_has_raw_amp) g_c5276.fn_only_bin_amp_skipped += 1u;\n"
        "        }"
    ),
    # Inside wf_scan_addr_taken_cold: word & bit census
    (
        "        const uint32_t end_w = (body_end + 63u) >> 6;\n        uint32_t w = s >> 6;\n        uint64_t bits = tile->amp_mask[w] & (~UINT64_C(0) << (s & 63u));",
        "        const uint32_t end_w = (body_end + 63u) >> 6;\n        uint32_t w = s >> 6;\n        uint64_t bits = tile->amp_mask[w] & (~UINT64_C(0) << (s & 63u));\n"
        "        bool c_seen_nz_w = false;\n        uint32_t c_fn_real_unary = 0u;\n        uint32_t c_fn_in_range_bits = 0u;\n        uint32_t c_fn_past_end_bits = 0u;\n"
        "        {\n"
        "            for (uint32_t cw = w; cw < end_w; cw += 1u) {\n"
        "                uint64_t cb = tile->amp_mask[cw];\n"
        "                if (cw == w) cb &= (~UINT64_C(0) << (s & 63u));\n"
        "                g_c5276.scan_total_words += 1u;\n"
        "                if (cb == 0u) {\n"
        "                    g_c5276.scan_all_zero_words += 1u;\n"
        "                    if (!c_seen_nz_w) g_c5276.scan_leading_zero_words += 1u;\n"
        "                } else {\n"
        "                    c_seen_nz_w = true;\n"
        "                    g_c5276.scan_nonzero_words += 1u;\n"
        "                }\n"
        "            }\n"
        "        }"
    ),
    (
        "                const uint32_t ai = (w << 6) + (uint32_t)__builtin_ctzll(bits);\n                if (ai + 1u >= body_end)",
        "                const uint32_t ai = (w << 6) + (uint32_t)__builtin_ctzll(bits);\n"
        "                g_c5276.scan_total_bits += 1u;\n"
        "                if (ai + 1u >= body_end) { g_c5276.scan_bit_past_end += 1u; c_fn_past_end_bits += 1u; }\n"
        "                if (ai + 1u >= body_end)"
    ),
    (
        "                if (!is_bin_amp)\n                {",
        "                c_fn_in_range_bits += 1u;\n"
        "                if (is_bin_amp) { g_c5276.scan_bit_is_bin_amp += 1u; }\n"
        "                else if (pk == WF_TOK_RPAREN) {\n"
        "                    // Find matching '(' backwards inside body_start..ai-1\n"
        "                    int32_t pd = 1; uint32_t lp = ai - 1u;\n"
        "                    while (lp > body_start && pd > 0) { lp -= 1u; if (kinds[lp] == WF_TOK_RPAREN) pd++; else if (kinds[lp] == WF_TOK_LPAREN) pd--; }\n"
        "                    bool is_cast = false;\n"
        "                    if (pd == 0 && lp + 1u < ai - 1u) {\n"
        "                        const uint8_t tk1 = kinds[lp + 1u];\n"
        "                        if (wf_can_start_type(eng, tk1, datas[lp + 1u]) || tk1 == WF_TOK_KW_TYPEOF) is_cast = true;\n"
        "                    }\n"
        "                    if (is_cast) { g_c5276.scan_bit_rparen_cast += 1u; c_fn_real_unary += 1u; }\n"
        "                    else { g_c5276.scan_bit_rparen_bin_and += 1u; }\n"
        "                } else {\n"
        "                    c_fn_real_unary += 1u;\n"
        "                    uint32_t cq = ai + 1u; while (cq < body_end && kinds[cq] == WF_TOK_LPAREN) cq += 1u;\n"
        "                    if (cq < body_end && kinds[cq] == WF_TOK_IDENT) {\n"
        "                        uint32_t cr = cq + 1u; while (cr < body_end && kinds[cr] == WF_TOK_RPAREN) cr += 1u;\n"
        "                        if (cr < body_end && (kinds[cr] == WF_TOK_ARROW || kinds[cr] == WF_TOK_LBRACKET)) g_c5276.scan_bit_unary_pointee += 1u;\n"
        "                        else g_c5276.scan_bit_unary_real_ident += 1u;\n"
        "                    } else { g_c5276.scan_bit_unary_non_ident += 1u; }\n"
        "                }\n"
        "                if (!is_bin_amp)\n                {"
    ),
    (
        "        if (!done)\n        {\n            eng->fn_at_bloom = bloom;\n            eng->fn_nat = (uint8_t)nat;\n        }",
        "        if (c_fn_real_unary == 0u) g_c5276.fn_scan_zero_real_unary_amp += 1u;\n"
        "        if (c_fn_in_range_bits == 0u && c_fn_past_end_bits > 0u) g_c5276.fn_scan_only_past_end_bits += 1u;\n"
        "        if (!done)\n        {\n            eng->fn_at_bloom = bloom;\n            eng->fn_nat = (uint8_t)nat;\n        }\n"
        "        g_c5276.scan_total_marked_ids += (eng->fn_nat == 255u ? 64u : (uint64_t)eng->fn_nat);"
    ),
])

# 2. Count total emitted mops in wf_encode_flush (c_wavefront_encode.c)
patch_file("src/buster/compiler/c_wavefront_encode.c", [
    (
        "        eng->stats.total_mops += total;",
        "        eng->stats.total_mops += total;\n        g_c5276.total_mops_emitted += (uint64_t)total;"
    ),
])

# 3. Dump census right before _exit(0) in tools/wavefront/wf_driver.c
patch_file("tools/wavefront/wf_driver.c", [
    (
        "                                                                    if (!done)\n                                                                    {\n                                                                        fflush(stdout);\n                                                                        _exit(0);\n                                                                    }",
        "                                                                    if (!done)\n                                                                    {\n                                                                        wf_c5276_dump();\n                                                                        fflush(stdout);\n                                                                        _exit(0);\n                                                                    }"
    ),
])
print("All census probe patches applied cleanly!")
