#define main b2_private_driver
#include <tests/compiler/opt/b2.c>
#undef main

static void show_mop(const WfOptPhysMop* m)
{
    printf(" %u:%02x(%u,%u,%u,%d)", m->op, m->flags, m->dst_reg, m->src0_reg, m->src1_reg, m->disp);
}

int main(int argc, char** argv)
{
    static char ir[1024u * 256u];
    const size_t n = fread(ir, 1u, sizeof(ir), stdin);
    B2xSuite s;
    WfOptEmitOut emit;
    const WfOptB2FuncOut* const b2 = b2_mask_compile(&s, ir, n, &emit);
    int rc = 1;
    (void)argv;
    if (b2 != NULL)
    {
        const WfOptFunc* const fn = s.mod.funcs;
        printf("ind_targets=%u jmp=%u jmp_ind=%u frame_flag=%x\n", fn->ind_target_count, WF_MOP2_JMP, WF_MOP2_JMP_IND, BUSTER_WF_PMOP_F_MEM_FRAME);
        uint32_t all = 0u;
        uint32_t direct = 0u;
        for (uint32_t i = 0u; i < b2->rpo_count; i += 1u)
        {
            const uint32_t b = b2->layout[i];
            const WfOptBlock* const blk = &fn->blocks[b];
            const uint32_t end = i + 1u < b2->rpo_count ? emit.label_op[b2->layout[i + 1u]] : emit.op_count;
            const uint32_t at = emit.label_op[b];
            const uint32_t cnt = b2->bb_pmop_cnt[b];
            printf("bb%u label %u flags %x starts %u, preds", b, emit.block_label[b], blk->flags, at);
            for (uint32_t j = 0u; j < blk->pred_count; j += 1u)
            {
                printf(" %u", fn->preds[blk->pred_off + j]);
            }
            printf(" edges");
            for (uint32_t j = blk->succ_off; j < blk->succ_off + blk->succ_count; j += 1u)
            {
                printf(" %u+%u", fn->succs[j], b2->edge_mop_cnt[j]);
            }
            printf("\n%u ops", cnt);
            for (uint32_t k = 0u; k < cnt; k += 1u)
            {
                const WfOptPhysMop* const m = b2->pmops + b2->bb_pmop_off[b] + k;
                if (argc == 1 || m->op == WF_MOP2_JMP_IND || m->op == WF_MOP2_JMP)
                {
                    show_mop(m);
                }
            }
            printf("\nemitted");
            for (uint32_t k = at; k < end; k += 1u)
            {
                const WfOptPhysMop* const m = &emit.ops[k];
                all += m->op == WF_MOP2_JMP_IND;
                direct += m->op == WF_MOP2_JMP && emit.label_op[m->disp] < emit.op_count && emit.ops[emit.label_op[m->disp]].op == WF_MOP2_JMP_IND;
                if (argc == 1 || m->op == WF_MOP2_JMP_IND || m->op == WF_MOP2_JMP)
                {
                    show_mop(m);
                }
            }
            printf("\n");
        }
        printf("indirect=%u direct_to_indirect=%u\n", all, direct);
        rc = 0;
    }
    b2_mask_close(&s);
    return rc;
}
