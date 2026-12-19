#!/usr/bin/env python3
import os

work = os.path.expanduser("~/buster-fast-bench/5505-agy")
src = f"{work}/src_p2"
lp = f"{src}/src/buster/compiler/c_wavefront_lower.c"
s = open(lp).read()

# 1. Include c5505_proto.h right before wf_eval_expr
eval_anchor = "BUSTER_WF_HOT_BE_PM\nstatic WfExprOut wf_eval_expr(WfEngine* eng, uint32_t p, uint32_t d_osp)\n{"
assert s.count(eval_anchor) == 1
s = s.replace(eval_anchor, '#include "c5505_proto.h"\n\n' + eval_anchor)

# 2. Add entry hook inside wf_eval_expr's else branch (after stack-cap check)
entry_anchor = "        uint32_t vsp = 0u;\n        uint32_t otop = 0u;"
assert s.count(entry_anchor) == 1

arm23_hook = """#if WF_C5505_ARM == 2 || WF_C5505_ARM == 3
        {
            const uint32_t wb = p & ~UINT32_C(63);
            if (BUSTER_UNLIKELY(wb != g_wf_c5505.win_base || kinds != g_wf_c5505.win_kinds))
            {
                wf_c5505_refresh_win(kinds, wb);
            }
            const uint32_t lane = p & 63u;
            const uint64_t dm = g_wf_c5505.m_delim >> lane;
            if (BUSTER_LIKELY(dm != 0u))
            {
                const uint32_t elen = (uint32_t)__builtin_ctzll(dm);
                if (elen >= 2u && (kinds[p + elen] != WF_TOK_COMMA || (d_osp & 0x40u) == 0u))
                {
                    const uint64_t smask = (UINT64_C(1) << elen) - 1u;
                    if (((g_wf_c5505.m_bad >> lane) & smask) == 0u)
                    {
#if WF_C5505_ARM == 2
                        if (wf_c5505_eval_tree_arm2(eng, p, elen, d_osp, &result))
                        {
                            return result;
                        }
#else
                        const uint64_t opm = ((g_wf_c5505.m_asg | g_wf_c5505.m_alu) >> lane) & smask;
                        if (wf_c5505_eval_flat_arm3(eng, p, elen, opm, d_osp, &result))
                        {
                            return result;
                        }
#endif
                    }
                }
            }
        }
#endif
        uint32_t vsp = 0u;
        uint32_t otop = 0u;"""

s = s.replace(entry_anchor, arm23_hook)

# 3. For Arm 1 & Arm 2: fused ./-> member consumption inside wf_eval_expr's k == WF_TOK_IDENT arm
ident_anchor = """                    const uint32_t id = eng->tok_data[p];
                    const uint8_t k1 = kinds[p + 1u];
                    d_osp &= ~UINT32_C(0xf000);
                    if (BUSTER_UNLIKELY(k1 == WF_TOK_LPAREN))
                    {
                        eng->expr_io[0] = (uint64_t)p;
                        eng->expr_io[2] = (uint64_t)d_osp;
                        eng->expr_io[3] = (uint32_t)vsp;"""
# Let's match exact lines from origin/main
ident_exact = """                    const uint32_t id = eng->tok_data[p];
                    const uint8_t k1 = kinds[p + 1u];
                    d_osp &= ~UINT32_C(0xf000);
                    if (BUSTER_UNLIKELY(k1 == WF_TOK_LPAREN))
                    {
                        eng->expr_io[0] = (uint64_t)p;
                        eng->expr_io[2] = (uint64_t)d_osp;
                        eng->expr_io[3] = (uint64_t)vsp;
                        eng->mop_count = mc;
                        vtop = wf_eval_direct_call_hot(eng, id);
                        p = (uint32_t)eng->expr_io[0];
                        mc = eng->mop_count;
                        break;
                    }
                    const WfBind bv = eng->binds[id];
                    if (BUSTER_LIKELY(wf_bind_is_fast(bv)))
                    {
                        vtop = bv;
                    }
                    else
                    {
                        eng->mop_count = mc;
                        vtop = wf_leaf_warm(eng, p, wf_sreg[((d_osp >> 16) & 7u) + vsp]);
                        mc = eng->mop_count;
                    }
                    p += 1u;
                    if (BUSTER_LIKELY((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u))
                    {
                        goto wf_infix;
                    }
                    break;"""
assert s.count(ident_exact) == 1

ident_repl = """                    const uint32_t id = eng->tok_data[p];
                    d_osp &= ~UINT32_C(0xf000);
#if WF_C5505_ARM == 1 || WF_C5505_ARM == 2
                    {
                        const uint32_t wb = p & ~UINT32_C(63);
                        if (BUSTER_UNLIKELY(wb != g_wf_c5505.win_base || kinds != g_wf_c5505.win_kinds))
                        {
                            wf_c5505_refresh_win(kinds, wb);
                        }
                        const uint32_t lane = p & 63u;
                        if (((g_wf_c5505.m_mem_start >> lane) & 1u) != 0u)
                        {
                            const WfBind bv = eng->binds[id];
                            if (BUSTER_LIKELY(wf_bind_is_fast(bv)))
                            {
                                vtop = bv;
                                p += 1u;
                                const uint8_t sv = wf_sreg[((d_osp >> 16) & 7u) + vsp];
                                do
                                {
                                    const uint32_t ml = p & 63u;
                                    const bool is_arr = ((g_wf_c5505.m_is_arrow >> ml) & 1u) != 0u;
                                    if (BUSTER_UNLIKELY(is_arr && ((uint32_t)vtop & (BUSTER_WF_VAL_IMM | (BUSTER_WF_TY_ARRAY << 8))) != 0u))
                                    {
                                        goto wf_postfix_cold;
                                    }
                                    uint8_t base_reg = wf_val_reg(vtop);
                                    const WfVal mf = wf_member_lookup(eng, wf_val_struct_id(vtop), eng->tok_data[p + 1u]);
                                    const uint32_t need_ld = (uint32_t)(is_arr && (vtop & BUSTER_WF_VAL_LVAL) != 0u);
                                    wf_mop_put(eng, mc, wf_mop_pack(WF_MOP_LOAD_DISP, 3u, sv, base_reg, 0u, 0u, wf_val_disp(vtop)));
                                    mc += need_ld;
                                    base_reg = need_ld ? sv : base_reg;
                                    const uint32_t add_disp = is_arr ? 0u : (uint32_t)wf_val_disp(vtop);
                                    const uint32_t add_fl = is_arr ? 0u : ((uint32_t)vtop & BUSTER_WF_VAL_STACK);
                                    vtop = (uint64_t)((uint32_t)mf | (uint32_t)base_reg | add_fl) | ((uint64_t)((uint32_t)wf_val_disp(mf) + add_disp) << 32);
                                    p += 2u;
                                }
                                while ((p & ~UINT32_C(63)) == g_wf_c5505.win_base &&
                                       ((g_wf_c5505.m_mem_tok >> (p & 63u)) & 1u) != 0u &&
                                       kinds[p + 1u] == WF_TOK_IDENT);
                                if ((p & ~UINT32_C(63)) == g_wf_c5505.win_base &&
                                    ((g_wf_c5505.m_no_other_post >> (p & 63u)) & 1u) != 0u)
                                {
                                    goto wf_infix;
                                }
                                break;
                            }
                        }
                    }
#endif
                    const uint8_t k1 = kinds[p + 1u];
                    if (BUSTER_UNLIKELY(k1 == WF_TOK_LPAREN))
                    {
                        eng->expr_io[0] = (uint64_t)p;
                        eng->expr_io[2] = (uint64_t)d_osp;
                        eng->expr_io[3] = (uint64_t)vsp;
                        eng->mop_count = mc;
                        vtop = wf_eval_direct_call_hot(eng, id);
                        p = (uint32_t)eng->expr_io[0];
                        mc = eng->mop_count;
                        break;
                    }
                    const WfBind bv = eng->binds[id];
                    if (BUSTER_LIKELY(wf_bind_is_fast(bv)))
                    {
                        vtop = bv;
                    }
                    else
                    {
                        eng->mop_count = mc;
                        vtop = wf_leaf_warm(eng, p, wf_sreg[((d_osp >> 16) & 7u) + vsp]);
                        mc = eng->mop_count;
                    }
                    p += 1u;
                    if (BUSTER_LIKELY((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u))
                    {
                        goto wf_infix;
                    }
                    break;"""

s = s.replace(ident_exact, ident_repl)

# 4. Invalidate window cache on function body entry (prevents stale tile data at same offset)
fb_anchor = "    uint32_t ctrl_st = UINT32_C(1) << 8; // (ctrl_sp << 8) | top_ctrl_bd; sentinel ctrl[0] eliminates csp>0 branches!"
assert s.count(fb_anchor) == 1
s = s.replace(fb_anchor, fb_anchor + "\n#if WF_C5505_ARM != 0\n    g_wf_c5505.win_base = UINT32_MAX;\n#endif")

# Also invalidate at wf_lower_tile entry
lt_anchor = "    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;"
assert s.count(lt_anchor) >= 1
s = s.replace(lt_anchor, lt_anchor + "\n#if WF_C5505_ARM != 0\n    g_wf_c5505.win_base = UINT32_MAX;\n#endif")

open(lp, "w").write(s)
print("PROTO_PATCHED_OK")
