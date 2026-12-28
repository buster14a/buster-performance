#pragma once
#include <forms.h>

static void joint_frame(Joint* j)
{
    WfB2SoaCtx* ctx = j->ctx;
    const WfOptSoAFunc* sf = j->sf;
    const WfOptFunc* fn = sf->base_fn;
    const uint8_t* sf_op = sf->op;
    const uint64_t* live_bits = j->out->live_bits;
    const uint32_t pwords = sf->inst_pad >> 6;
    uint32_t* alloca_off = ctx->alloca_off;
    const size_t sz_alloca = (size_t)sf->inst_pad * sizeof(uint32_t);
#include <frame.inc>
    j->shared_dispatch = shared_dispatch;
    j->frame = frame_off;
    j->slots.static_alloca_bytes = frame_off;
    j->slots.wide_first = UINT16_MAX;
}

// Number fragments of long blocks separately, leaving the CFG intact. Only leaves which
// can be made from their literal bits, symbol or frame address can fold across this cut.
static bool joint_keys(Joint* j)
{
    const WfOptFunc* fn = j->sf->base_fn;
    const uint32_t nb = fn->block_count;
    const uint32_t extra = fn->inst_count / BUSTER_JOINT_ROWS;
    uint32_t* depth = wf_b2_soa_alloc(j->arena, ((size_t)nb + extra + 1u) * sizeof(uint32_t));
    if (depth)
    {
        memcpy(depth, j->out->loop_depth, (size_t)nb * sizeof(uint32_t));
        uint32_t key = nb;
        for (uint32_t b = 0u; b < nb; b += 1u)
        {
            const WfOptBlock* block = &fn->blocks[b];
            const uint32_t last = block->inst_off + block->inst_count;
            for (uint32_t lo = block->inst_off + block->phi_count + BUSTER_JOINT_ROWS; lo < last; lo += BUSTER_JOINT_ROWS)
            {
                const uint32_t end = last - lo < BUSTER_JOINT_ROWS ? last : lo + BUSTER_JOINT_ROWS;
                for (uint32_t i = lo; i < end; i += 16u)
                {
                    const __mmask16 mask = end - i >= 16u ? 0xffffu : (__mmask16)((1u << (end - i)) - 1u);
                    _mm512_mask_storeu_epi32(j->ctx->inst_bb + i, mask, _mm512_set1_epi32((int)key));
                }
                depth[key++] = depth[b];
            }
        }
        j->ctx->loop_depth = depth;
    }
    return depth != NULL;
}

// The terminator reads its old home. The new homes exist only on edges. The witness
// spells out their simultaneous meaning for the unchanged checker.
static void joint_commit(Joint* j, uint32_t block, uint32_t i, bool homes)
{
    WfOptMop recipe[160];
    WfOptMop* end = recipe + 160u;
    WfOptMop* start = joint_row(j, end, i, homes);
    const WfOptSoAFunc* sf = j->sf;
    const uint32_t ni = sf->inst_count;
    const uint32_t n = sf->val_count;
    uint32_t old = n;
    if (homes && wf_b2_soa_is_written_home(sf->op0[i], ni, ni + sf->home_count, j->written))
    {
        old = sf->op0[i];
        if (j->next_temp >= n)
        {
            BUSTER_JOINT_FAIL(j);
        }
        for (WfOptMop* m = start; m != end; m += 1)
        {
            m->v_src0 = m->v_src0 == old ? j->next_temp : m->v_src0;
            m->v_src1 = m->v_src1 == old ? j->next_temp : m->v_src1;
            m->v_src2 = m->v_src2 == old ? j->next_temp : m->v_src2;
        }
    }
    while (end != start && !j->failed)
    {
        end -= 1;
        WfOptMop* result = NULL;
        if (end->op == WF_MOP2_RESULT && end != start)
        {
            result = end;
            end -= 1;
        }
        joint_lower(j, end, result);
    }
    if (homes && !j->failed)
    {
        const WfOptFunc* fn = sf->base_fn;
        const WfOptBlock* bb = &fn->blocks[block];
        for (uint32_t k = bb->hw_count; j->record && k > 0u; k -= 1u)
        {
            const uint32_t h = bb->hw_off + k - 1u;
            if (j->ctx->hw_live[h])
            {
                const WfOptHomeWrite hw = fn->home_writes[h];
                const uint32_t v = ni + hw.home;
                const WfOptMop* m = wf_b2_soa_push_m(recipe + 1, WF_MOP2_HOME_MOV, wf_b2_type_width(sf->ty[v]), 0u,
                                                      0u, UINT32_MAX, v, hw.val, n, n, 0, 0u);
                (void)joint_witness(j, *m);
            }
        }
        if (old < n)
        {
            const WfOptMop* m = wf_b2_soa_push_m(recipe + 1, WF_MOP2_MOV_RR, 8u, 0u, 0u, UINT32_MAX, j->next_temp,
                                                  old, n, n, 0, 0u);
            j->next_temp += 1u;
            joint_lower(j, m, NULL);
        }
    }
}

static void joint_block(Joint* j, uint32_t b)
{
    WfOptB2FuncOut* out = j->out;
    const WfOptBlock* block = &j->sf->base_fn->blocks[b];
    const uint32_t first = block->inst_off + block->phi_count;
    const uint32_t last = block->inst_off + block->inst_count;
    const uint32_t pend = j->p;
    const uint32_t vend = j->v;
    const bool homes = joint_exit(j, b);
    uint32_t end = last;
    while (end > first && !j->failed)
    {
        const uint32_t lo = first + ((end - first - 1u) / BUSTER_JOINT_ROWS) * BUSTER_JOINT_ROWS;
        BUSTER_JOINT_COUNT(regions, 1u);
        BUSTER_JOINT_COUNT(cuts, lo != first);
        BUSTER_JOINT_COUNT(rows, end - lo);
        while (end > lo && !j->failed)
        {
            const uint32_t w = (end - 1u) >> 6;
            const uint32_t floor = lo > w * 64u ? lo : w * 64u;
            uint64_t mask = (UINT64_MAX >> ((64u - end) & 63u)) & (UINT64_MAX << (floor & 63u));
            while ((j->remain[w] & mask) != 0u && !j->failed)
            {
                const uint32_t bit = 63u - (uint32_t)__builtin_clzll(j->remain[w] & mask);
                const uint32_t i = (w << 6) + bit;
                mask &= (UINT64_C(1) << bit) - 1u;
                j->row = i;
                joint_commit(j, b, i, homes && i + 1u == last);
            }
            end = floor;
        }
        // Cut: no open instruction or def-use search. Only the physical contract
        // and function facts (liveness, rematerializable leaves, frame) cross.
    }
    if (!j->failed)
    {
        joint_entry(j, b);
    }
    out->bb_pmop_off[b] = j->p;
    out->bb_pmop_cnt[b] = pend - j->p;
    if (j->record)
    {
        out->bb_vmop_off[b] = j->v;
        out->bb_vmop_cnt[b] = vend - j->v;
    }
}

static void joint_finish(Joint* j)
{
    WfOptB2FuncOut* out = j->out;
    out->pmops += j->p;
    out->pmop_count -= j->p;
    if (j->record)
    {
        out->vmops += j->v;
        out->vmop_count -= j->v;
        out->pcerts += j->p;
        for (uint32_t i = 0u; i < out->pmop_count; i += 1u)
        {
            WfOptPhysCert* c = out->pcerts + i;
            c->vmop = c->vmop != UINT32_MAX ? c->vmop - j->v : UINT32_MAX;
        }
    }
    for (uint32_t r = 0u; r < out->rpo_count; r += 1u)
    {
        const uint32_t b = out->rpo_order[r];
        out->bb_pmop_off[b] -= j->p;
        if (j->record)
        {
            out->bb_vmop_off[b] -= j->v;
        }
    }
    // Aggregate recipes can grow the frame. Only stack references to spill slots
    // need rebasing. Final edge repairs will use the actual frame from the start.
    const uint32_t old = (j->slots.static_alloca_bytes + 15u) & ~15u;
    const uint32_t now = (j->frame + 15u) & ~15u;
    if (now != old || j->arg_slot)
    {
        for (uint32_t i = 0u; i < out->pmop_count; i += 1u)
        {
            WfOptPhysMop* m = out->pmops + i;
            const uint8_t op = m->op;
            const bool stack = (m->flags & BUSTER_JOINT_MEM) == BUSTER_JOINT_MEM;
            if (op == WF_MOP2_SPILL_STORE || op == WF_MOP2_RELOAD_LOAD || (m->flags & BUSTER_WF_PMOP_F_FOLDED_SPILL) ||
                (stack && (op == WF_MOP2_PARAM_IN || (op == WF_MOP2_ARG_MOV && (m->flags & BUSTER_JOINT_ARG_SLOT)) || op == WF_MOP2_CALL_IND ||
                           op == WF_MOP2_JMP_TABLE || op == WF_MOP2_JMP_IND)))
            {
                m->disp -= (int32_t)(now - old);
                m->flags &= (uint8_t)~BUSTER_JOINT_ARG_SLOT;
            }
        }
    }
    j->slots.static_alloca_bytes = j->frame;
    out->static_alloca_bytes = j->frame;
    out->spill_slot_count = j->slots.scratch;
    out->scratch_slot = j->slots.scratch;
    out->frame_bytes = now + ((uint32_t)j->slots.scratch + 2u) * 16u;
}

static bool joint_buffers(Joint* j)
{
    WfOptB2FuncOut* out = j->out;
    const WfOptSoAFunc* sf = j->sf;
    const WfOptFunc* fn = sf->base_fn;
    const size_t nb = (size_t)sf->block_count + 1u;
    const size_t pw = (sf->inst_pad >> 6) + 2u;
    const size_t nh = (size_t)sf->home_count + 1u;
    const size_t logical = 2u * (size_t)sf->inst_count + 2u * (size_t)fn->call_arg_count + fn->home_write_count + nb * 3u + 64u;
    const size_t physical = 3u * logical;
    bool ok = physical <= UINT32_MAX;
    if (ok)
    {
        j->need = wf_b2_soa_alloc(j->arena, ((size_t)sf->val_pad + 1u) * sizeof(uint32_t));
#ifndef BUSTER_JOINT_LOCAL
        j->hint = wf_b2_soa_alloc(j->arena, 2u * ((size_t)sf->val_pad + 1u) * sizeof(uint32_t));
        if (j->hint)
        {
            j->lease = j->hint + sf->val_pad + 1u;
            memset(j->hint, 0xff, 2u * ((size_t)sf->val_pad + 1u) * sizeof(uint32_t));
        }
        else
        {
            j->need = NULL;
        }
#endif
        j->remain = wf_b2_soa_alloc(j->arena, 2u * pw * sizeof(uint64_t));
        j->written = wf_b2_soa_zalloc(j->arena, nh);
        j->home = wf_b2_soa_alloc(j->arena, nh * sizeof(uint32_t));
        j->ctx->alloca_off = wf_b2_soa_alloc(j->arena, (size_t)sf->inst_pad * sizeof(uint32_t));
        out->folded_away = wf_b2_soa_zalloc(j->arena, (size_t)sf->inst_pad + 1u);
        out->bb_pmop_off = wf_b2_soa_zalloc(j->arena, nb * (j->record ? 4u : 2u) * sizeof(uint32_t));
        out->pmops = wf_b2_soa_alloc(j->arena, physical * sizeof(WfOptPhysMop));
        j->p = out->pmop_count = (uint32_t)physical;
        ok = j->need && j->remain && j->written && j->home && j->ctx->alloca_off && out->folded_away && out->bb_pmop_off && out->pmops;
        if (ok && j->record)
        {
            out->vmops = wf_b2_soa_alloc(j->arena, logical * sizeof(WfOptMop));
            out->pcerts = wf_b2_soa_alloc(j->arena, physical * sizeof(WfOptPhysCert));
            out->bb_vmop_off = out->bb_pmop_off + 2u * nb;
            out->bb_vmop_cnt = out->bb_vmop_off + nb;
            j->v = out->vmop_count = (uint32_t)logical;
            ok = out->vmops && out->pcerts;
        }
        if (ok)
        {
            out->bb_pmop_cnt = out->bb_pmop_off + nb;
            j->need[sf->val_count] = BUSTER_JOINT_NONE;
            j->next_temp = sf->inst_count + sf->home_count;
            j->bars = j->remain + pw;
            for (uint32_t w = 0u; w < sf->inst_pad >> 6; w += 1u)
            {
                j->remain[w] = out->live_bits[w];
                j->bars[w] = out->live_bits[w] & j->ctx->bar_bits[w];
            }
            joint_frame(j);
            ok = joint_keys(j) && joint_contracts(j);
        }
    }
    return ok;
}

static bool joint_direct(WfOptB2Work* work, const WfOptSoAFunc* sf, uint32_t fi, bool record, WfOptB2FuncOut* out,
                         uint8_t widest)
{
    wf_b2_work_reset_fn(work);
    WfB2SoaCtx ctx;
    Joint j = { .sf = sf, .ctx = &ctx, .out = out, .arena = &work->arena, .record = record };
    bool ok = wf_b2_soa_live_dce(work, sf, fi, out, &ctx);
    if (ok)
    {
        ctx.has_bmi1 = (work->isa & BUSTER_WF_B2_ISA_BMI1) != 0u;
        j.bmi2 = (work->isa & BUSTER_WF_B2_ISA_BMI2) != 0u;
        ctx.has_wide = widest != 0u;
        ctx.syms = work->syms;
        ok = joint_buffers(&j);
    }
    if (ok)
    {
        for (uint32_t r = out->rpo_count; r > 0u && !j.failed; r -= 1u)
        {
            joint_block(&j, out->rpo_order[r - 1u]);
        }
        ok = !j.failed;
    }
    if (ok)
    {
        joint_finish(&j);
        ok = joint_edges(&j);
        out->callee_saved_mask = (uint16_t)(j.touched & BUSTER_WF_B2_GPR_CALLEE_MASK);
    }
    return ok;
}

// Partial-kernel calls belong to the stock unit tests only. Explicit whole-function
// exclusions are decided before any work and counted. A lowering failure is always fatal.
static __attribute__((unused)) bool joint_run(WfOptB2Work* work, const WfOptSoAFunc* sf, uint32_t fi, uint32_t kernels,
                      bool record, WfOptB2FuncOut* out)
{
    bool masks = false;
    const uint8_t widest = wf_b2_soa_widest(sf, &masks);
    bool ok;
    if (kernels != WF_B2_K_ALL || work->unshared_slots || widest > 16u || masks)
    {
        BUSTER_JOINT_COUNT(declined, 1u);
#ifdef BUSTER_JOINT_STRICT
        ok = false;
#else
        ok = wf_b2_soa_run_func(work, sf, fi, kernels, record, out);
#endif
    }
    else
    {
        BUSTER_JOINT_COUNT(direct, 1u);
        ok = joint_direct(work, sf, fi, record, out, widest);
    }
    return ok;
}
