#!/usr/bin/env python3
"""
Disposable counterfactual patcher for Census #5491 Part 2 (strictly inside ~/buster-fast-bench/census-5491-fb-semantic-bmiss/exp_mopt/).
Applies the 7 genuinely branchless-convertible (M) sites to measure exact hot_be bytes,
retired insns, net branch-misses (checking #5245 branch migration), and 3-pad wall/cycles delta.
"""
import sys

path = sys.argv[1]
src = open(path).read()

def sub_exact(s, old, new, label):
    cnt = s.count(old)
    assert cnt == 1, f"{label}: expected 1 match, got {cnt}"
    return s.replace(old, new, 1)

# 1. M#23 (wf_emit_load_warm:3735) + M#17 (wf_load_widen_warm:3805): branchless speculative mop write
old_load_widen = """static inline __attribute__((always_inline)) void wf_emit_load_lval(WfEngine* eng, WfVal v, uint8_t dst_reg)
{
    const uint32_t vlo = (uint32_t)v;
    if (!BUSTER_LIKELY((vlo & 63u) == (uint32_t)dst_reg))
    {
        const uint32_t ty = vlo >> 8;
        const bool is_lval = (vlo & (uint32_t)BUSTER_WF_VAL_LVAL) != 0u;
        const bool is_ptr = (ty & BUSTER_WF_TY_PTR_MASK) != 0u;
        if (BUSTER_UNLIKELY(is_lval && !is_ptr && (ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_BITFIELD))
        {
            wf_emit_load_lval_slow(eng, v, dst_reg);
        }
        else
        {
            const bool is_arr = is_lval && (ty & BUSTER_WF_TY_ARRAY) != 0u;
            const uint32_t disp = (uint32_t)(v >> 32);
            const uint32_t tcls = is_ptr ? 3u : (ty & 7u);
            const uint32_t base_op = is_arr ? (WF_MOP_LEA_DISP | (3u << 6)) : wf_load_mop_lut[(((vlo >> 4) & 3u) << 3) | tcls];
            const uint32_t mc = eng->mop_count;
            wf_store_mop32(eng, mc, base_op | ((uint32_t)dst_reg << 8) | ((vlo & 15u) << 12), disp);
            eng->mop_count = mc + (uint32_t)(!is_arr || disp != 0u || (vlo & 15u) != (uint32_t)dst_reg);
        }
    }
}"""

new_load_widen = """static inline __attribute__((always_inline)) void wf_emit_load_lval(WfEngine* eng, WfVal v, uint8_t dst_reg)
{
    const uint32_t vlo = (uint32_t)v;
    const uint32_t ty = vlo >> 8;
    const uint32_t need_mv = (uint32_t)((vlo & 63u) != (uint32_t)dst_reg);
    const bool is_lval = (vlo & (uint32_t)BUSTER_WF_VAL_LVAL) != 0u;
    const bool is_ptr = (ty & BUSTER_WF_TY_PTR_MASK) != 0u;
    if (BUSTER_UNLIKELY(is_lval && !is_ptr && (ty & (BUSTER_WF_TY_STRUCT | BUSTER_WF_TY_BITFIELD)) == BUSTER_WF_TY_BITFIELD))
    {
        wf_emit_load_lval_slow(eng, v, dst_reg);
    }
    else
    {
        const bool is_arr = is_lval && (ty & BUSTER_WF_TY_ARRAY) != 0u;
        const uint32_t disp = (uint32_t)(v >> 32);
        const uint32_t tcls = is_ptr ? 3u : (ty & 7u);
        const uint32_t base_op = is_arr ? (WF_MOP_LEA_DISP | (3u << 6)) : wf_load_mop_lut[(((vlo >> 4) & 3u) << 3) | tcls];
        const uint32_t mc = eng->mop_count;
        wf_store_mop32(eng, mc, base_op | ((uint32_t)dst_reg << 8) | ((vlo & 15u) << 12), disp);
        const uint32_t emit = need_mv & (uint32_t)(!is_arr || disp != 0u || (vlo & 15u) != (uint32_t)dst_reg);
        eng->mop_count = mc + emit;
    }
}"""
src = sub_exact(src, old_load_widen, new_load_widen, "M#23 wf_emit_load_lval")

old_lw = """BUSTER_WF_WARM_OZ
static void wf_load_widen_warm(WfEngine* eng, WfVal v, uint8_t reg, bool widen64)
{
    wf_emit_load_warm(eng, v, reg);
    const uint32_t ty = wf_val_type(v);
    if (widen64 && (ty & BUSTER_WF_TY_PTR_MASK) == 0u &&
        ((ty & BUSTER_WF_TY_UNSIGNED) == 0u || ((uint32_t)v & 0x3fu) == (uint32_t)reg))
    {
        wf_emit_widen32_warm(eng, ty, reg);
    }
}"""

new_lw = """BUSTER_WF_WARM_OZ
static void wf_load_widen_warm(WfEngine* eng, WfVal v, uint8_t reg, bool widen64)
{
    wf_emit_load_warm(eng, v, reg);
    const uint32_t ty = wf_val_type(v);
    const uint32_t uns = (ty & BUSTER_WF_TY_UNSIGNED) != 0u ? 1u : 0u;
    const uint32_t emit = (uint32_t)widen64 &
                          (uint32_t)((ty & BUSTER_WF_TY_PTR_MASK) == 0u) &
                          (uint32_t)((ty & 3u) < 3u) &
                          ((1u - uns) | (uint32_t)(((uint32_t)v & 0x3fu) == (uint32_t)reg));
    const uint32_t op_sz = uns != 0u ? (WF_MOP_MOV_RR | (2u << 6)) : (WF_MOP_MOVSXD_RR | (3u << 6));
    const uint32_t mc = eng->mop_count;
    wf_store_mop32(eng, mc, op_sz | ((uint32_t)reg << 8) | ((uint32_t)reg << 12), 0u);
    eng->mop_count = mc + emit;
}"""
src = sub_exact(src, old_lw, new_lw, "M#17 wf_load_widen_warm")

# 2. M#26 (wf_eval_direct_call_hot:7620): branchless speculative MOV_RR when call_dst != RAX
old_call_ret = """            if (call_dst != WF_REG_RAX)
            {
                wf_emit_mop_fast(eng, wf_mop_pack(WF_MOP_MOV_RR, 3u, call_dst, WF_REG_RAX, 0u, 0u, 0));
            }"""
new_call_ret = """            {
                const uint32_t rmc = eng->mop_count;
                wf_store_mop32(eng, rmc, (WF_MOP_MOV_RR | (3u << 6)) | ((uint32_t)call_dst << 8), 0u);
                eng->mop_count = rmc + (uint32_t)(call_dst != WF_REG_RAX);
            }"""
src = sub_exact(src, old_call_ret, new_call_ret, "M#26 call_dst != RAX")

# 3. M#11 (wf_expr_binop_io_cold:9181): bitwise | instead of short-circuit || for lv_not_r11
old_r11 = """    const bool lv_not_r11 = wf_val_is_imm(lv) || wf_val_is_stack(lv) || wf_val_reg(lv) != WF_REG_R11;"""
new_r11 = """    const bool lv_not_r11 = ((((uint32_t)lv & (BUSTER_WF_VAL_IMM | BUSTER_WF_VAL_STACK)) != 0u) | (((uint32_t)lv & 15u) != WF_REG_R11)) != 0u;"""
src = sub_exact(src, old_r11, new_r11, "M#11 lv_not_r11")

# 4. M#18 (wf_eval_expr:10125 & 10211): branchless packed nibble target_reg
old_tr = """                    const uint8_t target_reg = ((push_op | otop) == 0u) ? (uint8_t)((d_osp >> 8) & 15u) : wf_sreg[((d_osp >> 16) & 7u) + vsp];"""
new_tr = """                    const uint32_t sr_idx = ((d_osp >> 16) & 7u) + vsp;
                    const uint32_t sr_r = sr_idx < 8u ? ((UINT32_C(0x01276a98) >> (sr_idx << 2)) & 15u) : 0u;
                    const uint8_t target_reg = (uint8_t)(((push_op | otop) == 0u) ? ((d_osp >> 8) & 15u) : sr_r);"""
assert src.count(old_tr) == 2, f"M#18 target_reg: expected 2 matches, got {src.count(old_tr)}"
src = src.replace(old_tr, new_tr)

# 5. M#14 (wf_is_addr_taken_slow_cold:10515): branchless AVX-512 vpcmpeqd scan
old_at = """BUSTER_WF_WARM_OZ
static bool wf_is_addr_taken_slow_cold(const uint32_t* at_ids, uint32_t nat, uint32_t id)
{
    bool result;
    bool done = false;
    if (BUSTER_UNLIKELY(nat > 64u))
    {
        result = true;
    }
    else
    {
#pragma clang loop vectorize(disable) unroll(disable)
        for (uint32_t i = 0u; i < nat; i += 1u)
        {
            if (at_ids[i] == id)
            {
                result = true;
                done = true;
                break;
            }
        }
        if (!done)
        {
            result = false;
        }
    }
    return result;
}"""

new_at = """BUSTER_WF_WARM_OZ
static bool wf_is_addr_taken_slow_cold(const uint32_t* at_ids, uint32_t nat, uint32_t id)
{
    bool result;
    if (BUSTER_UNLIKELY(nat > 64u))
    {
        result = true;
    }
    else
    {
        const __m512i vid = _mm512_set1_epi32((int)id);
        const uint64_t full = nat == 64u ? ~UINT64_C(0) : ((UINT64_C(1) << nat) - 1u);
        const __mmask16 m0 = (__mmask16)(full & 0xffffu);
        __mmask16 hit = _mm512_mask_cmpeq_epi32_mask(m0, _mm512_loadu_si512((const void*)at_ids), vid);
        if (BUSTER_UNLIKELY(nat > 16u))
        {
            const __mmask16 m1 = (__mmask16)((full >> 16) & 0xffffu);
            const __mmask16 m2 = (__mmask16)((full >> 32) & 0xffffu);
            const __mmask16 m3 = (__mmask16)((full >> 48) & 0xffffu);
            hit |= _mm512_mask_cmpeq_epi32_mask(m1, _mm512_loadu_si512((const void*)(at_ids + 16)), vid);
            hit |= _mm512_mask_cmpeq_epi32_mask(m2, _mm512_loadu_si512((const void*)(at_ids + 32)), vid);
            hit |= _mm512_mask_cmpeq_epi32_mask(m3, _mm512_loadu_si512((const void*)(at_ids + 48)), vid);
        }
        result = hit != 0u;
    }
    return result;
}"""
src = sub_exact(src, old_at, new_at, "M#14 wf_is_addr_taken_slow_cold")

# 6. M#10 (wf_stmt_local_decl_warm:18453): branchless nb pack
old_nb = """                preg = ur != 0u ? creg : 0xffu;
                nb = ur != 0u ? wf_bind_local_reg(creg, ty) : wf_bind_local_stack(nslot, ty);"""
new_nb = """                const uint64_t umask = 0u - (uint64_t)ur;
                preg = (uint8_t)(((uint32_t)creg & (uint32_t)umask) | (0xffu & ~(uint32_t)umask));
                const WfBind nb_reg = wf_bind_local_reg(creg, ty);
                const WfBind nb_stk = wf_bind_local_stack(nslot, ty);
                nb = (nb_reg & umask) | (nb_stk & ~umask);"""
src = sub_exact(src, old_nb, new_nb, "M#10 branchless nb")

# 7. M#9 (wf_lower_function:19288): AVX-512 branchless amp_mask OR for <= 8 words
old_amp = """        if (w0 == w1)
        {
            any = tile->amp_mask[w0] & m0 & m1;
        }
        else
        {
            any = (tile->amp_mask[w0] & m0) | (tile->amp_mask[w1] & m1);
            for (uint32_t w = w0 + 1u; w < w1; w += 1u)
            {
                any |= tile->amp_mask[w];
            }
        }"""
new_amp = """        if (w0 == w1)
        {
            any = tile->amp_mask[w0] & m0 & m1;
        }
        else
        {
            any = (tile->amp_mask[w0] & m0) | (tile->amp_mask[w1] & m1);
            const uint32_t mid = w1 - w0 - 1u;
            if (BUSTER_LIKELY(mid <= 8u))
            {
                const __mmask8 km = (__mmask8)((1u << mid) - 1u);
                const __m512i v = _mm512_maskz_loadu_epi64(km, (const void*)&tile->amp_mask[w0 + 1u]);
                any |= (uint64_t)(_mm512_test_epi64_mask(v, v) != 0u);
            }
            else
            {
                for (uint32_t w = w0 + 1u; w < w1; w += 1u)
                {
                    any |= tile->amp_mask[w];
                }
            }
        }"""
src = sub_exact(src, old_amp, new_amp, "M#9 amp_mask AVX-512")

open(path, "w").write(src)
print("APPLIED ALL 7 M-OPT COUNTERFACTUALS SUCCESSFULLY!")
