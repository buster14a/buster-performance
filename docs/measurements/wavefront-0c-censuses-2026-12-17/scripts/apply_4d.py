#!/usr/bin/env python3
"""
Apply disposable Sub-Census 4D (#5274) cold-call escape reason census probe to a disposable repo copy.
Zero production changes; produces 100% SHA-256 byte-identical .o outputs.
"""
import os, shutil, sys

repo = sys.argv[1]
probe_hdr = sys.argv[2]
shutil.copyfile(probe_hdr, os.path.join(repo, "src/buster/compiler/probe_4d.h"))

def patch_file(rel, replacements):
    path = os.path.join(repo, rel)
    with open(path, "r") as f:
        text = f.read()
    for old, new in replacements:
        if old not in text:
            raise RuntimeError(f"Anchor not found in {rel}:\n{old[:240]}")
        if text.count(old) != 1:
            raise RuntimeError(f"Anchor matched {text.count(old)} times in {rel}:\n{old[:240]}")
        text = text.replace(old, new, 1)
    with open(path, "w") as f:
        f.write(text)
    print(f"patched {rel}")

# 1. Include probe_4d.h before c_wavefront_lower.c in c_wavefront.c
patch_file("src/buster/compiler/c_wavefront.c", [
    (
        '#include "buster/compiler/c_wavefront_lower.c"',
        '#include "buster/compiler/probe_4d.h"\n#include "buster/compiler/c_wavefront_lower.c"'
    ),
])

# 2. Instrument c_wavefront_lower.c (wf_eval_direct_call_hot, wf_expr_call_slow_cold, postfix indirect call)
LOW_LANE1_OLD = """                result = (WfExprOut){ .v = wf_val_pack(call_dst, 0u, wf_val_type(fb0), 0), .next_p = q + 1u, .cc = 0u };
                done = true;"""
LOW_LANE1_NEW = """                result = (WfExprOut){ .v = wf_val_pack(call_dst, 0u, wf_val_type(fb0), 0), .next_p = q + 1u, .cc = 0u };
                g_wf4d_slow_lane1_var_leaf += 1u;
                done = true;"""

LOW_LANE2_OLD = """                    done = true;
                }
            }
        }
    }
    if (!done)"""
LOW_LANE2_NEW = """                    g_wf4d_slow_lane2_st_fp_leaf += 1u;
                    if (ret_is_struct) g_wf4d_slow_lane2_has_st_ret += 1u;
                    if (wf_ty_is_float(rty)) g_wf4d_slow_lane2_has_sse_ret += 1u;
                    if (n_fp != 0u) g_wf4d_slow_lane2_has_sse_arg += 1u;
                    for (uint32_t a4 = 0u; a4 < na; a4 += 1u)
                    {
                        if (acls[a4] == 3u || acls[a4] == 4u) { g_wf4d_slow_lane2_has_st_arg += 1u; break; }
                    }
                    done = true;
                }
            }
        }
    }
    if (!done)"""

LOW_CALL_SLOW_OLD = """        if (bk != WF_SYM_FUNC && bk != WF_SYM_NONE)
        {
            const WfVal cv = wf_bind_is_fast(fb0) ? fb0 : wf_leaf_slow(eng, lparen - 1u, WF_REG_RAX);
            rv = wf_emit_call_full_cold(eng, 0u, lparen, rp, call_dst, call_live, cv, true);
        }
        else
        {
            if (bk == WF_SYM_FUNC && eng->fn_proto_idx[fid] != 0u)
            {
                wf_materialize_fn_proto_cold(eng, fid);
            }
            rv = wf_emit_call_full_cold(eng, fid, lparen, rp, call_dst, call_live, 0u, false);
        }"""
LOW_CALL_SLOW_NEW = """        if (bk != WF_SYM_FUNC && bk != WF_SYM_NONE)
        {
            const WfVal cv = wf_bind_is_fast(fb0) ? fb0 : wf_leaf_slow(eng, lparen - 1u, WF_REG_RAX);
            g_wf4d_cur_entry_src = 1u;
            rv = wf_emit_call_full_cold(eng, 0u, lparen, rp, call_dst, call_live, cv, true);
        }
        else
        {
            if (bk == WF_SYM_FUNC && eng->fn_proto_idx[fid] != 0u)
            {
                wf_materialize_fn_proto_cold(eng, fid);
                g_wf4d_full_proto_materialized += 1u;
            }
            g_wf4d_cur_entry_src = 0u;
            rv = wf_emit_call_full_cold(eng, fid, lparen, rp, call_dst, call_live, 0u, false);
        }"""

LOW_HOT_OLD = """    const uint32_t lbase = eng->call_leaf_top;
    if (__builtin_expect(wf_bind_sym_kind(bv) == WF_SYM_FUNC && ((bv >> 32) & 1u) == 0u && lbase + 6u <= 128u, 1))
    {"""
LOW_HOT_NEW = """    const uint32_t lbase = eng->call_leaf_top;
    g_wf4d_direct_hot_total += 1u;
    if (__builtin_expect(wf_bind_sym_kind(bv) == WF_SYM_FUNC && ((bv >> 32) & 1u) == 0u && lbase + 6u <= 128u, 1))
    {
        g_wf4d_direct_hot_fast += 1u;"""

LOW_HOT_MULTI_OLD = """            multi = true;
            p = wf_eval_call_multi_cold(eng, p, end, id, sig_p64, (leaf_mask << 16) | (nl_idx << 8) | na, lbase);"""
LOW_HOT_MULTI_NEW = """            multi = true;
            g_wf4d_direct_hot_multi += 1u;
            p = wf_eval_call_multi_cold(eng, p, end, id, sig_p64, (leaf_mask << 16) | (nl_idx << 8) | na, lbase);"""

LOW_HOT_ELSE_OLD = """    else
    {
        const WfExprOut cr = wf_expr_call_slow_cold(eng, p + 1u, end, id, bv, (save_mask << 8) | call_dst);"""
LOW_HOT_ELSE_NEW = """    else
    {
        g_wf4d_slow_cold_entered += 1u;
        const uint32_t prev_ovf = g_wf4d_cur_lbase_ovf;
        g_wf4d_cur_lbase_ovf = (lbase + 6u > 128u) ? 1u : 0u;
        const WfExprOut cr = wf_expr_call_slow_cold(eng, p + 1u, end, id, bv, (save_mask << 8) | call_dst);
        g_wf4d_cur_lbase_ovf = prev_ovf;"""

LOW_POSTFIX_OLD = """            res = wf_emit_call_full_cold(eng, 0u, p, rp, sreg_v, call_live, vtop, true);"""
LOW_POSTFIX_NEW = """            {
                const uint32_t prev_ovf = g_wf4d_cur_lbase_ovf;
                g_wf4d_cur_lbase_ovf = 0u;
                g_wf4d_cur_entry_src = 2u;
                res = wf_emit_call_full_cold(eng, 0u, p, rp, sreg_v, call_live, vtop, true);
                g_wf4d_cur_lbase_ovf = prev_ovf;
            }"""

patch_file("src/buster/compiler/c_wavefront_lower.c", [
    (LOW_LANE1_OLD, LOW_LANE1_NEW),
    (LOW_LANE2_OLD, LOW_LANE2_NEW),
    (LOW_CALL_SLOW_OLD, LOW_CALL_SLOW_NEW),
    (LOW_HOT_OLD, LOW_HOT_NEW),
    (LOW_HOT_MULTI_OLD, LOW_HOT_MULTI_NEW),
    (LOW_HOT_ELSE_OLD, LOW_HOT_ELSE_NEW),
    (LOW_POSTFIX_OLD, LOW_POSTFIX_NEW),
])

# 3. Instrument c_wavefront_c17_cold.c (wf_call_scan_args_slow_cold + wf_emit_call_full_cold)
C17_SCAN_OLD = """    const uint32_t end_w = (rparen_pos + 63u) >> 6;
    uint32_t w = astart >> 6;"""
C17_SCAN_NEW = """    const uint32_t end_w = (rparen_pos + 63u) >> 6;
    uint32_t w = astart >> 6;
    const uint32_t wf4d_w0 = w;"""

C17_SCAN_RET_OLD = """    return nargs;
}

BUSTER_WF_PRESERVE_COLD_OZ
static void wf_call_emit_stack_args_cold("""
C17_SCAN_RET_NEW = """    g_wf4d_scan_slow_calls += 1u;
    g_wf4d_scan_slow_nargs += nargs;
    g_wf4d_scan_slow_words += (end_w > wf4d_w0) ? (end_w - wf4d_w0) : 1u;
    g_wf4d_cur_used_slow_scan = 1u;
    return nargs;
}

BUSTER_WF_PRESERVE_COLD_OZ
static void wf_call_emit_stack_args_cold("""

C17_FULL_START_OLD = """    WfVal result;
    bool done = false;
    const WfTile* const tile = eng->tile;"""
C17_FULL_START_NEW = """    WfVal result;
    bool done = false;
    const uint32_t wf4d_my_src = g_wf4d_cur_entry_src;
    const uint32_t wf4d_my_ovf = g_wf4d_cur_lbase_ovf;
    g_wf4d_cur_used_slow_scan = 0u;
    g_wf4d_full_cold_total += 1u;
    if (wf4d_my_src < 3u) g_wf4d_full_entry_src[wf4d_my_src] += 1u;
    uint32_t wf4d_rmask = 0u;
    if (is_indirect) wf4d_rmask |= WF4D_BIT_INDIRECT;
    if (wf4d_my_ovf != 0u) wf4d_rmask |= WF4D_BIT_LBASE_OVF;
    const WfTile* const tile = eng->tile;"""

C17_SCAN_DONE_OLD = """        if (!parsed_fast)
        {
            nargs = wf_call_scan_args_slow_cold(eng, astart, rparen_pos, arg_pd, arg_bd, arg_s, arg_e);
        }
    }"""
C17_SCAN_DONE_NEW = """        if (!parsed_fast)
        {
            nargs = wf_call_scan_args_slow_cold(eng, astart, rparen_pos, arg_pd, arg_bd, arg_s, arg_e);
        }
    }
    const uint32_t wf4d_my_slow_scan = g_wf4d_cur_used_slow_scan;
    g_wf4d_full_nargs_hist[nargs < 9u ? nargs : 9u] += 1u;"""

C17_BUILTIN_OLD = """            if (wf_eval_extra_builtin_cold(eng, fname + 10u, flen - 10u, arg_s, arg_e, nargs, dst_reg, outer_live, &bval))
            {
                result = bval;
                done = true;
            }"""
C17_BUILTIN_NEW = """            if (wf_eval_extra_builtin_cold(eng, fname + 10u, flen - 10u, arg_s, arg_e, nargs, dst_reg, outer_live, &bval))
            {
                wf4d_rmask |= WF4D_BIT_BUILTIN;
                g_wf4d_combo[wf4d_rmask] += 1u;
                if (wf4d_my_slow_scan != 0u) g_wf4d_combo_slow_scan[wf4d_rmask] += 1u;
                result = bval;
                done = true;
            }"""

C17_RET_OLD = """        const bool use_sret = ret_is_struct && !ret_is_x87 && ret_st_sz > 16u;"""
C17_RET_NEW = """        const bool use_sret = ret_is_struct && !ret_is_x87 && ret_st_sz > 16u;
        if (!is_indirect && sig == NULL) wf4d_rmask |= WF4D_BIT_NO_SIG;
        if (sig != NULL && sig->is_variadic) wf4d_rmask |= WF4D_BIT_VARIADIC;
        if (wf_ty_is_float(rty)) wf4d_rmask |= WF4D_BIT_SSE_RET;
        if (wf_ty_is_bool(rty)) wf4d_rmask |= WF4D_BIT_BOOL;
        if (use_sret || ret_is_x87 || wf_ty_is_i128(rty) || ret_is_ld || (ret_is_struct && ret_st_sz == 0u)) wf4d_rmask |= WF4D_BIT_SRET_GT16;
        else if (ret_is_struct && ret_st_sz > 0u && ret_st_sz <= 16u) wf4d_rmask |= WF4D_BIT_ST_RET_LE16;
        uint32_t wf4d_nonleaf_cnt = 0u;
        bool wf4d_has_small_int_p = false;"""

C17_ARG_LOOP_OLD = """            const bool pty_plain_gp =
                !has_param_ty ||
                (((pty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_I128 | BUSTER_WF_TY_ARRAY)) == 0u) &&
                 !wf_ty_is_ldouble(pty) && !wf_ty_is_bool(pty) && wf_ty_size_log2(pty) >= 2u);"""
C17_ARG_LOOP_NEW = """            const bool pty_plain_gp =
                !has_param_ty ||
                (((pty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_I128 | BUSTER_WF_TY_ARRAY)) == 0u) &&
                 !wf_ty_is_ldouble(pty) && !wf_ty_is_bool(pty) && wf_ty_size_log2(pty) >= 2u);
            if (has_param_ty)
            {
                if (wf_ty_is_bool(pty)) wf4d_rmask |= WF4D_BIT_BOOL;
                if (wf_ty_is_float(pty)) wf4d_rmask |= WF4D_BIT_SSE_ARG;
                if (((pty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_FLOAT | BUSTER_WF_TY_I128 | BUSTER_WF_TY_ARRAY)) == 0u) &&
                    !wf_ty_is_ldouble(pty) && !wf_ty_is_bool(pty) && wf_ty_size_log2(pty) < 2u) wf4d_has_small_int_p = true;
            }
            if (!single_tok)
            {
                wf4d_rmask |= WF4D_BIT_NONLEAF_ARG;
                wf4d_nonleaf_cnt += 1u;
            }
            else if (k0 != WF_TOK_IDENT && k0 != WF_TOK_INT && k0 != WF_TOK_CHAR && k0 != WF_TOK_STR)
            {
                wf4d_rmask |= WF4D_BIT_NONLEAF_ARG;
                wf4d_nonleaf_cnt += 1u;
            }"""

C17_EVAL_OLD = """            if (!have_av)
            {
                av = wf_lower_expr_slice(eng, as, ae, WF_REG_RAX);
            }"""
C17_EVAL_NEW = """            if (!have_av)
            {
                if (single_tok && (k0 == WF_TOK_IDENT || k0 == WF_TOK_CHAR || k0 == WF_TOK_STR))
                {
                    if (k0 == WF_TOK_IDENT && !wf_bind_is_fast(binds[datas[as]]))
                    {
                        wf4d_rmask |= WF4D_BIT_NONLEAF_ARG;
                        wf4d_nonleaf_cnt += 1u;
                    }
                }
                av = wf_lower_expr_slice(eng, as, ae, WF_REG_RAX);
            }"""

C17_ST_OLD = """                if (__builtin_expect(is_ld || wf_ty_is_x87_struct(eng, aty), 0))
                {
                    stack_qwords = (stack_qwords + 1u) & ~1u;
                    arg_cls[a] = 3u;
                    arg_loc[a] = (uint8_t)stack_qwords;
                    stack_qwords += 2u;
                }
                else if (ssz <= 8u && n_gp < 6u)
                {
                    arg_cls[a] = 0u;
                    arg_loc[a] = (uint8_t)n_gp++;
                }
                else if (ssz <= 16u && n_gp + 2u <= 6u)
                {
                    arg_cls[a] = 1u;
                    arg_loc[a] = (uint8_t)n_gp;
                    n_gp += 2u;
                }
                else
                {
                    const uint32_t qws = (ssz + 7u) >> 3;
                    if (wf_type_align(eng, aty) >= 16u) stack_qwords = (stack_qwords + 1u) & ~1u;
                    arg_cls[a] = 3u;
                    arg_loc[a] = (uint8_t)stack_qwords;
                    stack_qwords += (qws > 0u ? qws : 1u);
                }"""
C17_ST_NEW = """                if (__builtin_expect(is_ld || wf_ty_is_x87_struct(eng, aty), 0))
                {
                    wf4d_rmask |= WF4D_BIT_ST_GT16_X87;
                    stack_qwords = (stack_qwords + 1u) & ~1u;
                    arg_cls[a] = 3u;
                    arg_loc[a] = (uint8_t)stack_qwords;
                    stack_qwords += 2u;
                }
                else if (ssz <= 8u && n_gp < 6u)
                {
                    if (wf_ty_is_i128(aty) || ssz == 0u) wf4d_rmask |= WF4D_BIT_ST_GT16_X87;
                    else { wf4d_rmask |= WF4D_BIT_ST_LE16_GP; g_wf4d_full_gp1_struct_args += 1u; }
                    arg_cls[a] = 0u;
                    arg_loc[a] = (uint8_t)n_gp++;
                }
                else if (ssz <= 16u && n_gp + 2u <= 6u)
                {
                    if (wf_ty_is_i128(aty)) wf4d_rmask |= WF4D_BIT_ST_GT16_X87;
                    else { wf4d_rmask |= WF4D_BIT_ST_LE16_GP; g_wf4d_full_gp2_struct_args += 1u; }
                    arg_cls[a] = 1u;
                    arg_loc[a] = (uint8_t)n_gp;
                    n_gp += 2u;
                }
                else
                {
                    if (wf_ty_is_i128(aty) || ssz > 16u || ssz == 0u) wf4d_rmask |= WF4D_BIT_ST_GT16_X87;
                    else
                    {
                        wf4d_rmask |= WF4D_BIT_ST_LE16_GP | WF4D_BIT_GT6_GP;
                        if (ssz <= 8u) g_wf4d_full_gp1_struct_args += 1u;
                        else g_wf4d_full_gp2_struct_args += 1u;
                    }
                    const uint32_t qws = (ssz + 7u) >> 3;
                    if (wf_type_align(eng, aty) >= 16u) stack_qwords = (stack_qwords + 1u) & ~1u;
                    arg_cls[a] = 3u;
                    arg_loc[a] = (uint8_t)stack_qwords;
                    stack_qwords += (qws > 0u ? qws : 1u);
                }"""

C17_SCALAR_OLD = """                if (__builtin_expect(wf_ty_is_float(aty), 0))
                {
                    arg_tys[a] = aty;
                    if (n_fp < 8u) { arg_cls[a] = 2u; arg_loc[a] = (uint8_t)n_fp++; }
                    else { arg_cls[a] = 3u; arg_loc[a] = (uint8_t)stack_qwords; stack_qwords += 1u; }
                }
                else if (__builtin_expect(n_gp < 6u, 1))
                {
                    arg_cls[a] = 0u;
                    arg_loc[a] = (uint8_t)n_gp++;
                }
                else
                {
                    arg_tys[a] = aty;
                    arg_cls[a] = 3u;
                    arg_loc[a] = (uint8_t)stack_qwords;
                    stack_qwords += 1u;
                }"""
C17_SCALAR_NEW = """                if (wf_ty_is_bool(aty)) wf4d_rmask |= WF4D_BIT_BOOL;
                if (__builtin_expect(wf_ty_is_float(aty), 0))
                {
                    wf4d_rmask |= WF4D_BIT_SSE_ARG;
                    g_wf4d_full_sse_args_total += 1u;
                    arg_tys[a] = aty;
                    if (n_fp < 8u) { arg_cls[a] = 2u; arg_loc[a] = (uint8_t)n_fp++; }
                    else { arg_cls[a] = 3u; arg_loc[a] = (uint8_t)stack_qwords; stack_qwords += 1u; }
                }
                else if (__builtin_expect(n_gp < 6u, 1))
                {
                    arg_cls[a] = 0u;
                    arg_loc[a] = (uint8_t)n_gp++;
                }
                else
                {
                    wf4d_rmask |= WF4D_BIT_GT6_GP;
                    arg_tys[a] = aty;
                    arg_cls[a] = 3u;
                    arg_loc[a] = (uint8_t)stack_qwords;
                    stack_qwords += 1u;
                }"""

C17_RECORD_OLD = """        // Reserve 16-byte-aligned outgoing stack argument area if any stack args exist!
        const uint32_t stack_bytes = ((stack_qwords * 8u) + 15u) & ~15u;"""
C17_RECORD_NEW = """        // Reserve 16-byte-aligned outgoing stack argument area if any stack args exist!
        const uint32_t stack_bytes = ((stack_qwords * 8u) + 15u) & ~15u;
        if (stack_bytes != 0u) g_wf4d_full_stack_bytes_nonzero += 1u;
        if (wf4d_has_small_int_p) g_wf4d_full_small_int_param += 1u;
        g_wf4d_full_nonleaf_cnt_hist[wf4d_nonleaf_cnt < 4u ? wf4d_nonleaf_cnt : 4u] += 1u;
        g_wf4d_combo[wf4d_rmask] += 1u;
        if (wf4d_my_slow_scan != 0u) g_wf4d_combo_slow_scan[wf4d_rmask] += 1u;"""

patch_file("src/buster/compiler/c_wavefront_c17_cold.c", [
    (C17_SCAN_OLD, C17_SCAN_NEW),
    (C17_SCAN_RET_OLD, C17_SCAN_RET_NEW),
    (C17_FULL_START_OLD, C17_FULL_START_NEW),
    (C17_SCAN_DONE_OLD, C17_SCAN_DONE_NEW),
    (C17_BUILTIN_OLD, C17_BUILTIN_NEW),
    (C17_RET_OLD, C17_RET_NEW),
    (C17_ARG_LOOP_OLD, C17_ARG_LOOP_NEW),
    (C17_EVAL_OLD, C17_EVAL_NEW),
    (C17_ST_OLD, C17_ST_NEW),
    (C17_SCALAR_OLD, C17_SCALAR_NEW),
    (C17_RECORD_OLD, C17_RECORD_NEW),
])

# 4. tools/wavefront/wf_cc.c: dump report before _exit(0)
patch_file("tools/wavefront/wf_cc.c", [
    (
        "                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);\n                    _exit(0);",
        "                    if (preamble_stats) wf_pre_pool_report(&eng, stderr);\n                    wf4d_dump_report();\n                    _exit(0);"
    ),
])

print("4D patch complete.")
