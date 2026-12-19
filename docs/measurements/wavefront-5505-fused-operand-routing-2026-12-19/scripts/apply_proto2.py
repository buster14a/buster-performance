#!/usr/bin/env python3
import os

work = os.path.expanduser("~/buster-fast-bench/5505-agy")
src = f"{work}/src_p2b"
lp = f"{src}/src/buster/compiler/c_wavefront_lower.c"
s = open(lp).read()

eval_anchor = "BUSTER_WF_HOT_BE_PM\nstatic WfExprOut wf_eval_expr(WfEngine* eng, uint32_t p, uint32_t d_osp)\n{"
assert s.count(eval_anchor) == 1
s = s.replace(eval_anchor, '#include "c5505_proto2.h"\n\n' + eval_anchor)

# Arm 5 entry hook (minimal hot_be, zero refresh branch, ZMM m_root tzcnt!)
entry_anchor = "        uint32_t vsp = 0u;\n        uint32_t otop = 0u;"
assert s.count(entry_anchor) == 1
arm5_hook = """#if WF_C5505_ARM == 5
        if (BUSTER_LIKELY(p < g_wf_c5505_fn.fn_limit && p >= g_wf_c5505_fn.fn_base && kinds == g_wf_c5505_fn.fn_kinds))
        {
            const uint32_t ci = (p - g_wf_c5505_fn.fn_base) >> 6;
            const uint32_t lane = p & 63u;
            const uint64_t dm = g_wf_c5505_fn.m_delim[ci] >> lane;
            if (BUSTER_LIKELY(dm != 0u))
            {
                const uint32_t elen = (uint32_t)__builtin_ctzll(dm);
                if (elen >= 2u && (kinds[p + elen] != WF_TOK_COMMA || (d_osp & 0x40u) == 0u))
                {
                    const uint64_t smask = (UINT64_C(1) << elen) - 1u;
                    if (((g_wf_c5505_fn.m_bad[ci] >> lane) & smask) == 0u)
                    {
                        const uint64_t rm = (g_wf_c5505_fn.m_root[ci] >> lane) & smask;
                        if (rm != 0u && (rm & (rm - 1u)) == 0u)
                        {
                            const uint32_t root = lane + (uint32_t)__builtin_ctzll(rm);
                            if (wf_c5505_eval_tree_arm5(eng, p, ci, elen, root, d_osp, &result))
                            {
                                return result;
                            }
                        }
                    }
                }
            }
        }
#endif
        uint32_t vsp = 0u;
        uint32_t otop = 0u;"""
s = s.replace(entry_anchor, arm5_hook)

# Arm 4 zero-extra-branch postfix replacement inside k == WF_TOK_IDENT
post_anchor = """                    p += 1u;
                    if (BUSTER_LIKELY((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u))
                    {
                        goto wf_infix;
                    }
                    break;"""
assert s.count(post_anchor) == 1
post_repl = """                    p += 1u;
#if WF_C5505_ARM == 4
                    if (BUSTER_LIKELY((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u))
                    {
                        goto wf_infix;
                    }
                    if (BUSTER_LIKELY(p < g_wf_c5505_fn.fn_limit && p >= g_wf_c5505_fn.fn_base && kinds == g_wf_c5505_fn.fn_kinds))
                    {
                        uint32_t ci = (p - g_wf_c5505_fn.fn_base) >> 6;
                        uint32_t ml = p & 63u;
                        if (((g_wf_c5505_fn.m_mem_tok[ci] >> ml) & 1u) != 0u)
                        {
                            const uint8_t sv = wf_sreg[((d_osp >> 16) & 7u) + vsp];
                            do
                            {
                                const bool is_arr = ((g_wf_c5505_fn.m_is_arrow[ci] >> ml) & 1u) != 0u;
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
                                if (BUSTER_UNLIKELY(p >= g_wf_c5505_fn.fn_limit)) break;
                                ci = (p - g_wf_c5505_fn.fn_base) >> 6;
                                ml = p & 63u;
                            }
                            while (((g_wf_c5505_fn.m_mem_tok[ci] >> ml) & 1u) != 0u);
                            if (BUSTER_LIKELY(p < g_wf_c5505_fn.fn_limit && ((g_wf_c5505_fn.m_no_other_post[ci] >> ml) & 1u) != 0u))
                            {
                                goto wf_infix;
                            }
                        }
                    }
                    break;
#else
                    if (BUSTER_LIKELY((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u))
                    {
                        goto wf_infix;
                    }
                    break;
#endif"""
s = s.replace(post_anchor, post_repl)

# Prepare per-function buffer ONCE at wf_lower_function_body_impl entry (and invalidate on tile entry)
fb_anchor = "    uint32_t ctrl_st = UINT32_C(1) << 8; // (ctrl_sp << 8) | top_ctrl_bd; sentinel ctrl[0] eliminates csp>0 branches!"
assert s.count(fb_anchor) == 1
s = s.replace(fb_anchor, fb_anchor + "\n#if WF_C5505_ARM == 4 || WF_C5505_ARM == 5\n    wf_c5505_prep_func_body(kinds, p, body_end);\n#endif")

lt_anchor = "    eng->tok_kind = tile->kind;\n    eng->tok_data = tile->data;"
assert s.count(lt_anchor) >= 1
s = s.replace(lt_anchor, lt_anchor + "\n#if WF_C5505_ARM == 4 || WF_C5505_ARM == 5\n    g_wf_c5505_fn.fn_limit = 0u;\n#endif")

open(lp, "w").write(s)
print("PROTO2_PATCHED_OK")
