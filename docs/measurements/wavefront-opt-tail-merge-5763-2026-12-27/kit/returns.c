// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Two blocks with a fallthrough predecessor and a third entered only by a branch.
#define main existing_b2_main
#include <tests/compiler/opt/b2.c>
#undef main

static bool check_returns(void)
{
    static const char ir[] =
        "fn @same(i1, i1) -> i64 [auto] {\n"
        "bb0:\n  %0:i1 = param 0\n  %1:i1 = param 1\n  cond_br %0, bb1, bb2\n"
        "bb1:\n  %2:i64 = iconst 17\n  ret %2\n"
        "bb2:\n  cond_br %1, bb3, bb4\n"
        "bb3:\n  %3:i64 = iconst 17\n  ret %3\n"
        "bb4:\n  %4:i64 = iconst 17\n  ret %4\n}\n";
    B2xSuite s;
    WfOptEmitOut emit;
    const WfOptB2FuncOut* const out = b2_mask_compile(&s, ir, sizeof(ir) - 1u, NULL);
    bool ok = out != NULL;
    if (ok)
    {
        uint32_t layout[] = { 0u, 1u, 2u, 3u, 4u };
        WfOptB2FuncOut body = *out;
        body.layout = layout;
        WfOptFunc fn = s.mod.funcs[0];
        WfOptPhysMop* const p = body.pmops + body.bb_pmop_off[4];
        ok = body.rpo_count == 5u && body.bb_pmop_cnt[4] == 2u && p[0].op == WF_MOP2_MOV_RI32 && p[1].op == WF_MOP2_RET;
        const WfOptPhysMop original[2] = { p[0], p[1] };
        for (unsigned i = 0u; i < 10u && ok; i += 1u)
        {
            fn.flags = s.mod.funcs[0].flags;
            fn.ind_target_count = s.mod.funcs[0].ind_target_count;
            p[0] = original[0];
            p[1] = original[1];
            if (i == 1u) p[0].disp += 16;
            if (i == 2u) p[0].flags ^= BUSTER_WF_PMOP_F_EDGE_MOVE;
            if (i == 3u) p[1].width = 4u;
            if (i == 4u) p[1].src0_reg ^= 1u;
            if (i == 5u) fn.flags |= BUSTER_WF_IR_FN_HAS_INDIRECT_BR;
            if (i == 6u) fn.flags |= BUSTER_WF_IR_FN_HAS_ADDR_TAKEN_BB;
            if (i == 7u) fn.ind_target_count = 1u;
            if (i == 8u) body.loop_depth[4] = 1u;
            if (i == 9u)
            {
                body.loop_depth[4] = 0u;
                const uint32_t edge = fn.blocks[2].succ_off + 1u;
                static WfOptPhysMop move;
                move = original[0];
                move.dst_reg = BUSTER_WF_B2_GPR_RDX;
                move.flags |= BUSTER_WF_PMOP_F_EDGE_MOVE;
                body.edge_mops = &move;
                body.edge_mop_count = 1u;
                body.edge_mop_cnt[edge] = 1u;
                body.edge_mop_off[edge] = 0u;
            }
            const bool emitted = wf_opt_emit_func(&s.code.work.arena, &s.mod, &fn, &body, s.code.work.isa, false, &emit);
            ok = emitted && emit.label_op[1] != emit.label_op[3] && ((emit.label_op[3] == emit.label_op[4]) == (i == 0u)) &&
                 emit.label_op[1] != emit.label_op[4];
            if (emitted)
            {
                printf("fixture %u: labels %u %u %u, %s\n", i, emit.label_op[1], emit.label_op[3], emit.label_op[4], ok ? "pass" : "FAIL");
            }
        }
    }
    b2_mask_close(&s);
    return ok;
}

int main(void)
{
    return check_returns() ? 0 : 1;
}
