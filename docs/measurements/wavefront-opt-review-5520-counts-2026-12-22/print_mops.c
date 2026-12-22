// B2's machine operations for a small dump, with the registers K-RA chose.
//   print_mops DUMP
#include "census.h"

static const char* reg(uint8_t r)
{
    static const char* const gpr[16] = { "rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi",
                                         "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15" };
    static char xmm[4][8];
    static uint32_t turn;
    const char* name = r < 16u ? gpr[r] : "-";
    if (r >= 16u && r < 48u)
    {
        turn = (turn + 1u) & 3u;
        snprintf(xmm[turn], sizeof(xmm[turn]), "xmm%u", r - 16u);
        name = xmm[turn];
    }
    return name;
}

static const char* op_name(uint32_t op)
{
    switch (op)
    {
        case WF_MOP2_MOV_RR: return "mov";
        case WF_MOP2_LEA_FRAME: return "lea_frame";
        case WF_MOP2_ARG_MOV: return "arg_mov";
        case WF_MOP2_PARAM_IN: return "param_in";
        case WF_MOP2_SHLX: return "shlx";
        case WF_MOP2_ANDN: return "andn";
        case WF_MOP2_FADD_RR: return "fadd";
        case WF_MOP2_AGG_LOAD: return "agg_load";
        case WF_MOP2_AGG_STORE: return "agg_store";
        case WF_MOP2_CALL_REL: return "call";
        case WF_MOP2_RET: return "ret";
        default: return "op";
    }
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        die("usage", "print_mops DUMP");
    }
    load_dump(argv[1]);
    for (uint32_t fi = 0; fi < mod.func_count; fi++)
    {
        const WfOptB2FuncOut out = run_b2(fi, WF_B2_K_ALL);
        printf("%s:\n", fn_name(fi));
        for (uint32_t i = 0; i < out.pmop_count; i++)
        {
            const WfOptPhysMop* const m = &out.pmops[i];
            printf("  %-9s (op %3u, %2u bytes)  dst %-5s src %s, %s", op_name(m->op), m->op, m->width, reg(m->dst_reg),
                   reg(m->src0_reg), reg(m->src1_reg));
            if (m->op == WF_MOP2_ARG_MOV)
            {
                printf("  into argument register %s", reg((uint8_t)m->imm32));
            }
            printf("\n");
        }
    }
    return 0;
}
