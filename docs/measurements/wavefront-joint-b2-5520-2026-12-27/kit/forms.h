#pragma once
#include <abi.inc>
#include <binary.h>

// Decode only this IR row. The largest recipe is a System V call including its arguments.
// Non-calls expand to at most a handful of operations. No recipes survive the row.
static WfOptMop* joint_row(Joint* j, WfOptMop* end, uint32_t i, bool has_live_hw)
{
    const WfOptSoAFunc* sf = j->sf;
    WfB2SoaCtx* ctx = j->ctx;
    const WfOptFunc* fn = sf->base_fn;
    const uint32_t nval = sf->val_count;
    uint8_t* folded = j->out->folded_away;
    uint64_t* match_bits = j->remain;
    const uint64_t* live_bar_bits = j->bars;
    const uint32_t* alloca_off = ctx->alloca_off;
    const uint8_t* sf_op = sf->op;
    uint32_t* use_cnt = ctx->use_cnt;
    const uint8_t* hw_written_bb = j->written;
    const bool shared_dispatch = j->shared_dispatch;
    uint32_t frame_off = j->frame;
    const uint32_t w_idx = i >> 6;
    uint64_t mw = match_bits[w_idx];
    const uint32_t b = ctx->inst_bb[i]; // region key, also for every ordinary fold in the shared recipes
    const uint8_t op = sf_op[i];
    const uint8_t ty = sf->ty[i];
    const uint8_t w = wf_b2_type_width(ty);
    const uint32_t vd = ty != WF_IR_TY_VOID ? i : nval;
    WfOptMop* cur_m = end;
    if ((op == WF_IR_OP_CALL || op == WF_IR_OP_CALL_IND) && wf_ir_aux_hi(sf->imm_u64[i]) > 64u)
    {
        BUSTER_JOINT_FAIL(j);
    }
    else
    {
#include <forms.inc>
    }
    j->frame = frame_off;
    return cur_m;
}
