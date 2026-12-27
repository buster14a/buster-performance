#define main b2_program_main
#include "wf_opt_b2_test.c"
#undef main
int main(void)
{
    WfOptPhysMop ops[8];
    WfEmit e = {
        .ops = ops,
        .op_cap = 8u,
        .bias = 48,
        .special = wf_ke_each,
        .slots_at = 32,
        .slots_base = BUSTER_WF_EMIT_RSP,
    };
    WfOptPhysMop x = wf_ke_mop(WF_MOP2_LOAD, 8u, BUSTER_WF_EMIT_RAX, BUSTER_WF_B2_GPR_RDI, BUSTER_WF_EMIT_NONE);
    x.flags = BUSTER_WF_PMOP_F_HAS_MEM;
    x.disp = INT32_MIN;
    wf_ke_ops(&e, &x, 1u);
    x.disp = INT32_MAX;
    wf_ke_ops(&e, &x, 1u);
    x.disp = INT32_MIN + 48;
    x.flags |= BUSTER_WF_PMOP_F_MEM_FRAME;
    x.src0_reg = BUSTER_WF_EMIT_NONE;
    wf_ke_ops(&e, &x, 1u);
    printf("count=%u refused=%s\n", e.op_count, e.refused == NULL ? "no" : e.refused);
    for (uint32_t i = 0u; i < e.op_count; i += 1u)
    {
        printf("op=%u frame=%d disp=%d\n", ops[i].op, (ops[i].flags & BUSTER_WF_PMOP_F_MEM_FRAME) != 0, ops[i].disp);
    }
    return e.op_count == 3 && e.refused == NULL && ops[0].disp == INT32_MIN && ops[1].disp == INT32_MAX &&
           ops[2].disp == INT32_MIN ? 0 : 1;
}
