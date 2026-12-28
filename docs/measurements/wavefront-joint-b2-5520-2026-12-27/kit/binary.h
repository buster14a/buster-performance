#pragma once

// Alternatives for an integer ALU expression. Everything that changes with the choice
// fits here, including the actual output, input registers, evictions and a memory input.
// The compare is read-only. Only the winner changes the incoming contract.
typedef struct JointPlan JointPlan;
struct JointPlan
{
    WfOptPhysMop pm;
    uint32_t src[2];
    uint32_t evict;
    uint32_t cost;
    bool new_slot;
    bool tied;
};

static inline uint32_t joint_plan_reg(Joint* j, JointPlan* p, uint32_t pinned, uint32_t free, uint32_t want)
{
    const uint32_t possible = BUSTER_JOINT_GPR & ~pinned;
    const uint32_t available = possible & free;
    uint32_t r;
    if (available)
    {
        r = joint_first(available, want);
    }
    else
    {
        r = joint_farthest(j, possible);
        p->evict |= joint_bit(r);
        p->cost += 12u;
    }
    return r;
}

// Scores discriminate choices for the same expression. They are static preferences, not cycles.
// One copy or rematerialization costs four, one reload six, an existing memory operand one.
// A new spill costs eight with a folded read, twelve with a separate reload.
static JointPlan joint_candidate(Joint* j, uint8_t op, uint8_t w, uint32_t a, uint32_t x, int32_t imm, bool lea)
{
    const uint32_t n = j->sf->val_count;
    const bool ri = x == n;
    const bool tied = !lea && !(ri && op == WF_IR_OP_MUL);
    const uint8_t mop = lea ? WF_MOP2_LEA_SIB : ri ? wf_b2_soa_alu_ri_lut[op & 31u] : wf_b2_soa_alu_rr_lut[op & 31u];
    const uint8_t none = BUSTER_JOINT_NO_REG;
    const uint8_t scale = ri ? wf_b2_pack_cc_scale(0u, 0u, wf_b2_fits_i8(imm)) : 0u;
    JointPlan p = {
        .pm = { mop, w, scale, ri && !lea ? BUSTER_WF_PMOP_F_HAS_IMM : 0u, none, none, none, none, imm, 0 },
        .src = { a, x },
        .cost = lea ? 1u : 0u,
        .tied = tied,
    };
    const uint32_t dest = j->need[j->row];
    uint32_t free = (~j->occupied | joint_bit(dest)) & BUSTER_JOINT_GPR;
    uint32_t pinned = joint_bit(j->need[a]) | joint_bit(j->need[x]);
    const uint32_t rd = dest < 32u ? dest : joint_plan_reg(j, &p, pinned, free, joint_hint(j, a, dest));
    p.pm.dst_reg = (uint8_t)rd;
    free |= joint_bit(rd);
    for (uint32_t k = 0u; k < (ri ? 1u : 2u); k += 1u)
    {
        const uint32_t v = p.src[k];
        const uint32_t loc = j->need[v];
        const bool same = k == 1u && v == a;
        const bool remat = wf_b2_soa_is_remat(j->sf, v);
        const bool new_spill = loc == BUSTER_JOINT_NONE && !remat && (free & ~pinned) == 0u;
        if (k == 1u && !lea && !same && (joint_slot(loc) || new_spill))
        {
            p.new_slot = new_spill;
            p.pm.flags |= BUSTER_JOINT_MEM | BUSTER_WF_PMOP_F_FOLDED_SPILL;
            p.cost += new_spill ? 8u : 1u;
        }
        else
        {
            const uint32_t pref = joint_hint(j, v, rd);
            const uint32_t reg = same ? p.pm.src0_reg : k == 0u && tied ? rd : loc < 32u ? loc
                                     : joint_plan_reg(j, &p, pinned, free, pref);
            if (!same)
            {
                p.cost += joint_slot(loc) ? 6u : remat || (loc < 32u && reg != loc) ? 4u : 0u;
                // Keeping an incoming register can save a future edge shuffle.
                p.cost += loc == BUSTER_JOINT_NONE && !remat && reg != pref && (free & joint_bit(pref)) ? 2u : 0u;
            }
            if (k == 0u)
            {
                p.pm.src0_reg = (uint8_t)reg;
            }
            else
            {
                p.pm.src1_reg = (uint8_t)reg;
            }
            pinned |= joint_bit(reg);
        }
    }
    return p;
}

static void joint_issue(Joint* j, JointPlan p)
{
    const uint32_t d = j->row;
    const uint32_t dest = j->need[d];
    const uint32_t rd = p.pm.dst_reg;
    const uint32_t n = j->sf->val_count;
    const uint8_t width = p.pm.width;
    j->occupied &= ~joint_bit(dest);
    j->need[d] = BUSTER_JOINT_NONE;
    j->touched |= joint_bit(rd) | joint_bit(p.pm.src0_reg) | joint_bit(p.pm.src1_reg);
    while (p.evict)
    {
        const uint32_t r = (uint32_t)__builtin_ctz(p.evict);
        p.evict &= p.evict - 1u;
        joint_split(j, r, 0u);
    }
    if (joint_slot(dest))
    {
        joint_after(j, dest, rd, d);
    }
    uint32_t witness = UINT32_MAX;
    if (j->record)
    {
        // Verification reconstructs only the winner's logical operation. This is
        // the only WfOptMop made for an ordinary integer binary instruction.
        const uint8_t flags = (p.tied ? BUSTER_WF_VMOP_F_TWO_ADDR : 0u) | (p.pm.flags & BUSTER_WF_PMOP_F_HAS_IMM);
        const WfOptMop m = { p.pm.op, width, p.pm.cc_scale, flags, d, d, p.src[0], p.src[1], n, p.pm.disp, 0u };
        witness = joint_witness(j, m);
    }
    uint16_t slot = BUSTER_WF_B2_SLOT_NONE;
    if (p.pm.flags & BUSTER_WF_PMOP_F_FOLDED_SPILL)
    {
        const uint32_t v = p.src[1];
        const uint32_t loc = p.new_slot ? joint_space(j, v, BUSTER_JOINT_NONE) : j->need[v];
        slot = (uint16_t)(loc - BUSTER_JOINT_BASE);
        p.pm.disp = wf_b2_slot_disp(&j->slots, slot);
        BUSTER_JOINT_COUNT(crushed, p.new_slot);
        BUSTER_JOINT_COUNT(slot, 1u);
    }
    joint_prepend(j, p.pm, wf_b2_cert_selected(witness, slot));
    for (uint32_t k = 0u; k < 2u; k += 1u)
    {
        const uint32_t v = p.src[k];
        const uint32_t r = k == 0u ? p.pm.src0_reg : p.pm.src1_reg;
        if (r >= 32u || (k == 1u && p.src[0] == v))
        {
            continue;
        }
        const uint32_t loc = j->need[v];
        if (r == loc)
        {
            j->stamp[r] = d;
        }
        else if (loc != BUSTER_JOINT_NONE)
        {
            joint_after(j, r, loc, v);
            BUSTER_JOINT_COUNT(tied, loc < 32u);
        }
        else if (wf_b2_soa_is_remat(j->sf, v))
        {
            WfOptPhysMop pm;
            WfOptPhysCert pc;
            WfB2MopBuf buf = { .mops = &pm, .certs = &pc, .cap = 1u };
            wf_b2_emit_remat_to_reg(&buf, j->sf->base_fn, j->ctx->alloca_off, v, (uint8_t)r, false);
            joint_prepend(j, pm, pc);
        }
        else
        {
            joint_bind(j, v, r);
        }
    }
    if (joint_slot(dest))
    {
        joint_release(j, dest);
    }
    joint_end_lease(j, d);
}

static void joint_binary(Joint* j, uint8_t op, uint8_t w, uint32_t a, uint32_t x, int32_t imm)
{
    const bool ri = x == j->sf->val_count;
    const bool lea = op == WF_IR_OP_ADD && (w == 4u || w == 8u);
    const bool natural = lea && j->ctx->use_cnt[a] > 1u && (ri || j->ctx->use_cnt[x] > 1u);
    JointPlan best = joint_candidate(j, op, w, a, x, imm, natural);
#ifndef BUSTER_JOINT_BLIND
    if (!ri && op != WF_IR_OP_SUB && a != x)
    {
        const JointPlan flip = joint_candidate(j, op, w, x, a, 0, false);
        best = flip.cost < best.cost ? flip : best;
        BUSTER_JOINT_COUNT(alternatives, 1u);
    }
    if (lea)
    {
        const JointPlan other = joint_candidate(j, op, w, a, x, imm, !natural);
        best = other.cost < best.cost ? other : best;
        BUSTER_JOINT_COUNT(alternatives, 1u);
    }
#endif
    BUSTER_JOINT_COUNT(binaries, 1u);
    BUSTER_JOINT_COUNT(swaps, best.src[0] != a);
    BUSTER_JOINT_COUNT(lea, best.pm.op == WF_MOP2_LEA_SIB);
    BUSTER_JOINT_COUNT(turns, (best.pm.op == WF_MOP2_LEA_SIB) != natural);
    joint_issue(j, best);
}

static WfOptMop* joint_alu(Joint* j, const WfOptSoAFunc* sf, const WfB2SoaCtx* ctx,
                           const uint64_t* bars, uint8_t* folded, uint64_t* remain, WfOptMop* end,
                           uint32_t b, uint32_t i, uint8_t op, uint8_t w, uint32_t d)
{
    const bool commutes = op != WF_IR_OP_SUB;
    const bool native = w == 4u || w == 8u;
    uint32_t a = sf->op0[i];
    uint32_t x = sf->op1[i];
    WfOptMop* cur = end;
    if (native && (op == WF_IR_OP_AND || (op == WF_IR_OP_ADD && sf->op[x] == WF_IR_OP_SHL)))
    {
        cur = wf_b2_soa_match_alu_bmi(sf, ctx, folded, remain, end, b, i, op, w, d, a, x);
    }
    if (cur == end)
    {
        const bool ai = sf->op[a] == WF_IR_OP_ICONST && wf_b2_fits_i32(sf->imm_u64[a]);
        const bool xi = sf->op[x] == WF_IR_OP_ICONST && wf_b2_fits_i32(sf->imm_u64[x]);
        if (xi || (commutes && ai))
        {
            const uint32_t constant = xi ? x : a;
            wf_b2_soa_leave_out(ctx, folded, remain, constant);
            joint_binary(j, op, w, xi ? a : x, sf->val_count, (int32_t)sf->imm_u64[constant]);
        }
        else if (wf_b2_soa_can_fold_load(sf, ctx, bars, b, i, x, false))
        {
            cur = wf_b2_soa_match_alu_rm(sf, ctx, folded, remain, end, b, i, op, w, d, a, x);
        }
        else if (commutes && wf_b2_soa_can_fold_load(sf, ctx, bars, b, i, a, false))
        {
            cur = wf_b2_soa_match_alu_rm(sf, ctx, folded, remain, end, b, i, op, w, d, x, a);
        }
        else
        {
            joint_binary(j, op, w, a, x, 0);
        }
    }
    return cur;
}
