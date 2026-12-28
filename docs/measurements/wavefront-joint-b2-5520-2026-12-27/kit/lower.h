#pragma once

// A register argument can read its slot or rematerialization directly. Every source stays pinned
// in the incoming contract through the rest of the parallel group. No moves between ARG_MOVs.
static void joint_argument(Joint* j, const WfOptMop* m, uint32_t witness)
{
    const uint32_t v = m->v_src0;
    const uint32_t loc = joint_request(j, v, m->cc_scale & 31u, 0u);
    if (loc < 32u)
    {
        const WfOptPhysMop pm = {
            m->op, m->width, m->cc_scale, (uint8_t)(m->flags & BUSTER_WF_PMOP_F_COPY_MASK),
            BUSTER_JOINT_NO_REG, (uint8_t)loc, BUSTER_JOINT_NO_REG, BUSTER_JOINT_NO_REG, m->disp, (int32_t)m->aux
        };
        joint_prepend(j, pm, wf_b2_cert_selected(witness, BUSTER_WF_B2_SLOT_NONE));
    }
    else
    {
        WfOptPhysMop pm;
        WfOptPhysCert pc;
        WfB2MopBuf buf = { .mops = &pm, .certs = &pc, .cap = 1u };
        WfB2SoaEmitCtx ec = { .sf = j->sf, .fn = j->sf->base_fn, .ctx = j->ctx, .mbuf = &buf, .slots = &j->slots };
        const uint32_t slot = joint_slot(loc) ? loc - BUSTER_JOINT_BASE : BUSTER_WF_B2_SLOT_NONE;
        wf_b2_soa_emit_arg(&ec, witness, m, slot << 8);
        pm.flags |= joint_slot(loc) ? BUSTER_JOINT_ARG_SLOT : 0u;
        j->arg_slot |= joint_slot(loc);
        joint_prepend(j, pm, pc);
    }
}

static inline bool joint_folds(uint8_t op)
{
    return op == WF_MOP2_ADD_RR || op == WF_MOP2_MUL_RR || op == WF_MOP2_AND_RR || op == WF_MOP2_OR_RR ||
           op == WF_MOP2_XOR_RR || op == WF_MOP2_FADD_RR || op == WF_MOP2_FMUL_RR || op == WF_MOP2_SUB_RR ||
           op == WF_MOP2_FSUB_RR || op == WF_MOP2_FDIV_RR || op == WF_MOP2_CMP_RR || op == WF_MOP2_UCOMIS_RR ||
           op == WF_MOP2_CMOVCC;
}

static void joint_clobber(Joint* j, uint32_t clobber, uint32_t reserved)
{
    uint32_t victims = clobber & j->occupied;
    while (victims)
    {
        const uint32_t r = (uint32_t)__builtin_ctz(victims);
        victims &= victims - 1u;
        joint_split(j, r, ~(clobber | reserved));
    }
}

static inline WfOptPhysMop joint_template(const WfOptMop* m)
{
    const uint8_t none = BUSTER_JOINT_NO_REG;
    const WfOptPhysMop pm = { m->op, m->width, m->cc_scale, (uint8_t)(m->flags & BUSTER_WF_PMOP_F_COPY_MASK),
                              none, none, none, none, m->disp, (int32_t)m->aux };
    return pm;
}

// Discharge a definition and make its input demands, atomically in reverse order. A value
// still needed by the suffix cannot be destroyed. It needs a copy, a memory form or a split.
// RESULT must stay next to its call, ahead of any restores from that call.
static void joint_lower(Joint* j, const WfOptMop* m, const WfOptMop* result)
{
    const WfOptSoAFunc* sf = j->sf;
    const uint32_t n = sf->val_count;
    const uint32_t d = m->v_dst;
    const uint8_t op = m->op;
    const uint8_t none = BUSTER_JOINT_NO_REG;
    const uint32_t rw = result ? joint_witness(j, *result) : 0u;
    const uint32_t witness = joint_witness(j, *m);
    if (d < sf->inst_count && wf_b2_soa_is_remat(sf, d))
    {
        // No physical definition. A use asks for exactly the place and representation it needs.
    }
    else if (op == WF_MOP2_ARG_MOV && m->v_src0 < n)
    {
        joint_argument(j, m, witness);
    }
    else
    {
        const uint32_t dest = j->need[d];
        const uint32_t haz = wf_b2_soa_mop_info[op].haz;
        const bool div = (haz >> 16 & 1u) != 0u;
        const bool cas = op == WF_MOP2_ATOMIC_CAS;
        const bool call = op == WF_MOP2_CALL_REL || op == WF_MOP2_CALL_IND;
        const uint32_t clobber = (haz & 1u) != 0u ? BUSTER_JOINT_CALL : div ? 5u : cas ? 1u : 0u;
        const bool tied = (m->flags & BUSTER_WF_VMOP_F_TWO_ADDR) != 0u;
        const bool param = op == WF_MOP2_PARAM_IN;
        WfOptPhysMop pm = joint_template(m);
        uint16_t slot = BUSTER_WF_B2_SLOT_NONE;
        if (d < n)
        {
            // Reserve a result's slot until all the live-through splits have acquired theirs.
            j->need[d] = BUSTER_JOINT_NONE;
            j->occupied &= ~joint_bit(dest);
        }
        if (clobber & j->occupied)
        {
            joint_clobber(j, clobber, joint_bit(dest));
        }
        const uint32_t src[3] = { m->v_src0, m->v_src1, m->v_src2 };
        uint32_t pinned = joint_bit(j->need[src[0]]) | joint_bit(j->need[src[1]]) | joint_bit(j->need[src[2]]);
        if (d < n)
        {
            if (param && joint_slot(dest))
            {
                slot = (uint16_t)(dest - BUSTER_JOINT_BASE);
                pm.flags |= BUSTER_JOINT_MEM;
                pm.disp = wf_b2_slot_disp(&j->slots, slot);
            }
            else
            {
                const uint32_t bank = joint_class(j, d);
                const uint32_t rd = call ? (bank == BUSTER_JOINT_GPR ? 0u : 16u)
                                    : div ? (op == WF_MOP2_IREM || op == WF_MOP2_UREM ? 2u : 0u)
                                    : dest < 32u ? dest : joint_take(j, bank & ~pinned, BUSTER_JOINT_NONE);
                pm.dst_reg = (uint8_t)rd;
                j->touched |= joint_bit(rd);
                if (dest != BUSTER_JOINT_NONE && dest != rd)
                {
                    joint_after(j, dest, rd, d);
                }
            }
        }
        if (result)
        {
            joint_prepend(j, joint_template(result), wf_b2_cert_selected(rw, BUSTER_WF_B2_SLOT_NONE));
        }

        // At most one prep operation per input. The prefix is emitted last.
        WfOptPhysMop prep[3];
        WfOptPhysCert cert[3];
        WfB2MopBuf before = { .mops = prep, .certs = cert, .cap = 3u };
        uint8_t regs[3] = { none, none, none };
        const uint32_t fixed = div ? 5u : cas ? 1u : 0u;
        pinned |= fixed;
        if (tied || (!j->bmi2 && op >= WF_MOP2_SHLX && op <= WF_MOP2_SARX))
        {
            pinned |= joint_bit(pm.dst_reg);
        }
        for (uint32_t k = 0u; k < 3u; k += 1u)
        {
            const uint32_t v = src[k];
            if (v == n)
            {
                continue;
            }
            const bool indirect = k == 0u && (op == WF_MOP2_CALL_IND || op == WF_MOP2_JMP_IND || op == WF_MOP2_JMP_TABLE);
            const bool fold = k == 1u && (m->flags & BUSTER_WF_VMOP_F_HAS_MEM) == 0u && joint_folds(op);
            uint32_t loc = j->need[v];
#ifndef BUSTER_JOINT_LOCAL
            if (loc == BUSTER_JOINT_NONE && j->lease[v] != BUSTER_JOINT_NONE)
            {
                loc = joint_space(j, v, j->lease[v]);
            }
#endif
            // Buy a memory operand directly when a new register demand would evict a live value.
            if (fold && loc == BUSTER_JOINT_NONE && (joint_class(j, v) & ~(pinned | j->occupied)) == 0u &&
                !wf_b2_soa_is_remat(sf, v))
            {
                loc = joint_space(j, v, BUSTER_JOINT_NONE);
                BUSTER_JOINT_COUNT(crushed, 1u);
            }
            if (joint_slot(loc) && (indirect || fold))
            {
                slot = (uint16_t)(loc - BUSTER_JOINT_BASE);
                pm.flags |= BUSTER_JOINT_MEM | (fold ? BUSTER_WF_PMOP_F_FOLDED_SPILL : 0u);
                pm.disp = wf_b2_slot_disp(&j->slots, slot);
                BUSTER_JOINT_COUNT(slot, fold);
                continue;
            }
            const bool remat = wf_b2_soa_is_remat(sf, v);
            const bool force = k == 0u && (tied || div || (call && remat));
            const uint32_t target = div ? 0u : call ? 11u : pm.dst_reg;
            // A repeated operand can reuse the first even when made from a slot/constant.
            const uint32_t duplicate = k > 0u && src[0] == v ? regs[0] : k == 2u && src[1] == v ? regs[1] : none;
            const uint32_t prefer = op == WF_MOP2_RET ? (joint_class(j, v) == BUSTER_JOINT_GPR ? 0u : 16u) : pm.dst_reg;
            const uint32_t reg = force ? target : duplicate < 32u && !(joint_bit(duplicate) & fixed) ? duplicate
                                 : loc < 32u && !(joint_bit(loc) & fixed) ? loc
                                 : joint_take(j, joint_class(j, v) & ~pinned, joint_hint(j, v, prefer));
            if (reg >= 32u)
            {
                BUSTER_JOINT_FAIL(j);
                break;
            }
            if (reg == loc)
            {
                j->stamp[reg] = j->row;
            }
            else if (reg != duplicate)
            {
                if (remat)
                {
                    wf_b2_emit_remat_to_reg(&before, sf->base_fn, j->ctx->alloca_off, v, (uint8_t)reg, false);
                }
                else if (loc != BUSTER_JOINT_NONE)
                {
                    wf_b2_emit_pmop(&before, joint_move(j, reg, loc, wf_b2_type_width(sf->ty[v])), joint_move_cert(reg, loc));
                    BUSTER_JOINT_COUNT(tied, force && loc < 32u);
                }
                else
                {
                    joint_bind(j, v, reg);
                }
            }
            regs[k] = (uint8_t)reg;
            pinned |= joint_bit(reg);
        }
        pm.src0_reg = regs[0];
        pm.src1_reg = regs[1];
        pm.idx_reg = regs[2];
        if (op == WF_MOP2_COPY)
        {
            const uint32_t bank = m->width == 16u ? BUSTER_JOINT_XMM : BUSTER_JOINT_GPR;
            pm.dst_reg = (uint8_t)joint_take(j, bank & ~pinned, BUSTER_JOINT_NONE);
        }
        else if (op == WF_MOP2_JMP_TABLE)
        {
            const uint32_t free = BUSTER_JOINT_GPR & ~(pinned | j->occupied);
            if (__builtin_popcount(free) >= 2)
            {
                pm.dst_reg = (uint8_t)joint_first(free, BUSTER_JOINT_NONE);
                pm.src1_reg = (uint8_t)joint_first(free & ~joint_bit(pm.dst_reg), BUSTER_JOINT_NONE);
                j->touched |= joint_bit(pm.dst_reg) | joint_bit(pm.src1_reg);
            }
        }
        joint_prepend(j, pm, wf_b2_cert_selected(witness, slot));
        for (uint32_t k = before.count; k > 0u; k -= 1u)
        {
            joint_prepend(j, prep[k - 1u], cert[k - 1u]);
        }
        if (joint_slot(dest))
        {
            joint_release(j, dest);
        }
        if (d < n)
        {
            joint_end_lease(j, d);
        }
        if (before.oom)
        {
            BUSTER_JOINT_FAIL(j);
        }
    }
}
