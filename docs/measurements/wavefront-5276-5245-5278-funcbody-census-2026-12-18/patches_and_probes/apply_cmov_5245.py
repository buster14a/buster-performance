#!/usr/bin/env python3
"""
Apply disposable #5245 Part 1 zero-added-branch cmov IDENT/INT atom fetch at BOTH:
  1. wf_eval_expr (c_wavefront_lower.c:9214, formerly 7618)
  2. wf_eval_direct_call_hot (c_wavefront_lower.c:6897, formerly 5602, CALL_ARG_IDENT)
Uses 0-instruction __asm__("" : "+r"(x)) barriers on combined boolean predicates so
Clang 23.1.4 cannot re-split (fast_id | fast_int) or (role & is_id) back into
unpredictable IDENT-vs-INT conditional branches (verified via llvm-objdump -d).
Zero production edits; applied to a disposable copy only.
"""
import os, sys

repo = sys.argv[1]
path = os.path.join(repo, "src/buster/compiler/c_wavefront_lower.c")
with open(path, "r") as f:
    text = f.read()

old_site1 = """                const uint8_t k = kinds[p];
                if (__builtin_expect(k == WF_TOK_IDENT, 1))
                {
                    const uint32_t id = eng->tok_data[p];
                    const uint8_t k1 = kinds[p + 1u];
                    d_osp &= ~UINT32_C(0xf000);
                    if (__builtin_expect(k1 == WF_TOK_LPAREN, 0))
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
                    if (__builtin_expect(wf_bind_is_fast(bv), 1))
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
                    if (__builtin_expect((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u, 1))
                    {
                        goto wf_infix;
                    }
                    break;
                }
                if (__builtin_expect(k == WF_TOK_INT, 1))
                {
                    vtop = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)eng->tok_data[p++]);
                    d_osp &= ~UINT32_C(0xf000);
                    goto wf_infix;
                }"""

new_site1 = """                const uint8_t k = kinds[p];
                const uint32_t d = eng->tok_data[p];
                const uint8_t k1 = kinds[p + 1u];
                const uint32_t is_id = (uint32_t)(k == WF_TOK_IDENT);
                const uint32_t id_idx = is_id != 0u ? d : 0u;
                const WfBind bv = eng->binds[id_idx];
                const WfVal imm_v = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)d);
                const uint32_t fast_id = is_id & (uint32_t)wf_bind_is_fast(bv) & (uint32_t)(k1 != WF_TOK_LPAREN);
                const uint32_t fast_int = (uint32_t)(k == WF_TOK_INT);
                uint32_t fast_ok = fast_id | fast_int;
                __asm__("" : "+r"(fast_ok));
                if (__builtin_expect(fast_ok != 0u, 1))
                {
                    vtop = is_id != 0u ? bv : imm_v;
                    d_osp &= ~UINT32_C(0xf000);
                    p += 1u;
                    uint32_t has_post = (uint32_t)(wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) & is_id;
                    __asm__("" : "+r"(has_post));
                    if (__builtin_expect(has_post == 0u, 1))
                    {
                        goto wf_infix;
                    }
                    break;
                }
                if (__builtin_expect(is_id != 0u, 0))
                {
                    d_osp &= ~UINT32_C(0xf000);
                    if (__builtin_expect(k1 == WF_TOK_LPAREN, 1))
                    {
                        eng->expr_io[0] = (uint64_t)p;
                        eng->expr_io[2] = (uint64_t)d_osp;
                        eng->expr_io[3] = (uint64_t)vsp;
                        eng->mop_count = mc;
                        vtop = wf_eval_direct_call_hot(eng, d);
                        p = (uint32_t)eng->expr_io[0];
                        mc = eng->mop_count;
                        break;
                    }
                    eng->mop_count = mc;
                    vtop = wf_leaf_warm(eng, p, wf_sreg[((d_osp >> 16) & 7u) + vsp]);
                    mc = eng->mop_count;
                    p += 1u;
                    if (__builtin_expect((wf_role_lut[k1] & BUSTER_WF_ROLE_POSTFIX) == 0u, 1))
                    {
                        goto wf_infix;
                    }
                    break;
                }"""

old_site2 = """                    WfVal lv = 0u;
                    bool is_lf = false;
                    if (__builtin_expect(ak == WF_TOK_IDENT, 1))
                    {
                        lv = binds[datas[p]];
                        const uint32_t aty = wf_val_type(lv);
                        const uint32_t rm = (aty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
                        is_lf = wf_bind_is_fast(lv) && (aty & rm) == 0u;
                    }
                    else if ((uint32_t)(ak - WF_TOK_INT) <= 2u)
                    {
                        const WfVal imm_v = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)datas[p]);
                        const WfVal str_v = ((uint64_t)p << 32) | (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM);
                        lv = (ak == WF_TOK_STR) ? str_v : imm_v;
                        is_lf = true;
                    }
                    if (__builtin_expect(is_lf, 1))"""

new_site2 = """                    const uint32_t d = datas[p];
                    const uint32_t is_id = (uint32_t)(ak == WF_TOK_IDENT);
                    const uint32_t id_idx = is_id != 0u ? d : 0u;
                    const WfVal id_v = binds[id_idx];
                    const uint32_t aty = wf_val_type(id_v);
                    const uint32_t rm = (aty & BUSTER_WF_TY_PTR_MASK) != 0u ? BUSTER_WF_TY_ARRAY : ~7u;
                    const uint32_t id_ok = is_id & (uint32_t)wf_bind_is_fast(id_v) & (uint32_t)((aty & rm) == 0u);
                    const uint32_t lit_ok = (uint32_t)((uint32_t)(ak - WF_TOK_INT) <= 2u);
                    const WfVal imm_v = wf_val_pack(0u, BUSTER_WF_VAL_IMM, 2u, (int32_t)d);
                    const WfVal str_v = ((uint64_t)p << 32) | (BUSTER_WF_VAL_LVAL | BUSTER_WF_VAL_IMM);
                    const WfVal lit_v = (ak == WF_TOK_STR) ? str_v : imm_v;
                    const WfVal lv = is_id != 0u ? id_v : lit_v;
                    uint32_t leaf_ok = id_ok | lit_ok;
                    __asm__("" : "+r"(leaf_ok));
                    if (__builtin_expect(leaf_ok != 0u, 1))"""

for label, old, new in [("site1_7618", old_site1, new_site1), ("site2_5602", old_site2, new_site2)]:
    cnt = text.count(old)
    if cnt != 1:
        raise RuntimeError(f"{label} matched {cnt} times")
    text = text.replace(old, new, 1)
    print(f"patched {label}")

with open(path, "w") as f:
    f.write(text)
print("cmov #5245 Part 1 (true branch-free) patch complete!")
