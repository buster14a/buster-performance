// How many of B2's allocated operations one existing -O0 micro-op (WfMop) expresses, and how many need BMI.
//   op_map DUMP
//
// Strict: the operand layout of each form as K-Match pushes it; only widths the micro-op has; a two-operand form only when
// the destination is the first source; no index register, no RIP-relative operand and no floating register anywhere.
#include "census.h"

enum { OTHER, ONE_MICRO_OP, EMITS_NOTHING, KINDS };

static bool gpr_or_none(uint8_t reg)
{
    return reg == BUSTER_WF_B2_REG_NONE || reg < 16u;
}

static int kind(const WfOptPhysMop* m)
{
    const bool tied = m->dst_reg == m->src0_reg, wide = m->width >= 4u;
    const bool rip = (m->flags & BUSTER_WF_PMOP_F_MEM_RIP) != 0u;
    const bool base_disp_src1 = m->src1_reg == BUSTER_WF_B2_REG_NONE && !rip; // loads and stores keep the index in src1
    const bool base_disp_idx = m->idx_reg == BUSTER_WF_B2_REG_NONE && !rip;   // ALU and compare forms keep it in idx
    bool one = false;
    if (m->op == WF_MOP2_PARAM_IN || m->op == WF_MOP2_MOV_UNDEF)
    {
        return EMITS_NOTHING;
    }
    if (gpr_or_none(m->dst_reg) && gpr_or_none(m->src0_reg) && gpr_or_none(m->src1_reg) && gpr_or_none(m->idx_reg))
    {
        switch (m->op)
        {
            case WF_MOP2_MOV_RR: case WF_MOP2_MOV_RI32: case WF_MOP2_LEA_FRAME: case WF_MOP2_SPILL_STORE:
            case WF_MOP2_RELOAD_LOAD: case WF_MOP2_STK_ARG: case WF_MOP2_SETCC: case WF_MOP2_TRUNC: case WF_MOP2_ZEXT_RR:
            case WF_MOP2_SEXT_RR: case WF_MOP2_BITCAST: case WF_MOP2_IDIV: case WF_MOP2_UDIV: case WF_MOP2_IREM:
            case WF_MOP2_UREM: case WF_MOP2_CALL_REL: case WF_MOP2_CALL_IND: case WF_MOP2_JMP: case WF_MOP2_JCC:
            case WF_MOP2_RET:
                one = true;
                break;
            case WF_MOP2_ARG_MOV:
                one = (uint32_t)m->imm32 < 16u;
                break;
            case WF_MOP2_LEA_RIP:
                one = m->disp == 0;
                break;
            case WF_MOP2_LEA_SIB:
                one = m->width == 8u && (m->src1_reg == BUSTER_WF_B2_REG_NONE || (m->disp >= -128 && m->disp <= 127));
                break;
            case WF_MOP2_ADD_RR: case WF_MOP2_ADD_RI: case WF_MOP2_SUB_RR: case WF_MOP2_SUB_RI: case WF_MOP2_MUL_RR:
            case WF_MOP2_MUL_RI: case WF_MOP2_AND_RR: case WF_MOP2_AND_RI: case WF_MOP2_OR_RR: case WF_MOP2_OR_RI:
            case WF_MOP2_XOR_RR: case WF_MOP2_XOR_RI: case WF_MOP2_SHL_RI: case WF_MOP2_NEG: case WF_MOP2_NOT:
                one = tied;
                break;
            case WF_MOP2_SHR_RI: case WF_MOP2_SAR_RI:
                one = tied && wide;
                break;
            case WF_MOP2_CMP_RR: case WF_MOP2_CMP_RI: case WF_MOP2_TEST_RR:
                one = wide;
                break;
            case WF_MOP2_ADD_RM: case WF_MOP2_SUB_RM: case WF_MOP2_AND_RM: case WF_MOP2_OR_RM: case WF_MOP2_XOR_RM:
                one = tied && wide && base_disp_idx;
                break;
            case WF_MOP2_CMP_RM:
                one = wide && base_disp_idx;
                break;
            case WF_MOP2_LOAD: case WF_MOP2_ZEXT_RM: case WF_MOP2_SEXT_RM: case WF_MOP2_STORE:
                one = base_disp_src1;
                break;
            default:
                break;
        }
    }
    return one ? ONE_MICRO_OP : OTHER;
}

static const char* op_name(uint32_t op)
{
    switch (op)
    {
        case WF_MOP2_LEA_SIB: return "LEA_SIB";
        case WF_MOP2_SPILL_STORE: return "SPILL_STORE (not a GPR)";
        case WF_MOP2_RELOAD_LOAD: return "RELOAD_LOAD (not a GPR)";
        case WF_MOP2_MUL_RI: return "MUL_RI (three operands)";
        case WF_MOP2_SHLX: return "SHLX";
        case WF_MOP2_SHRX: return "SHRX";
        case WF_MOP2_TEST_RR: return "TEST_RR (8 or 16 bits)";
        case WF_MOP2_ZEXT_RM: return "ZEXT_RM";
        case WF_MOP2_LOAD: return "LOAD";
        case WF_MOP2_STORE: return "STORE";
        case WF_MOP2_STORE_MI: return "STORE_MI";
        default: return "?";
    }
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        die("usage", "op_map DUMP");
    }
    load_dump(argv[1]);
    uint64_t kinds[KINDS] = { 0 }, others[256] = { 0 }, bmi = 0, bmi_functions = 0;
    for (uint32_t fi = 0; fi < mod.func_count; fi++)
    {
        const WfOptB2FuncOut out = run_b2(fi, WF_B2_K_ALL);
        const uint64_t bmi_before = bmi;
        for (uint32_t i = 0; i < out.pmop_count + out.edge_mop_count; i++)
        {
            const WfOptPhysMop* const m = i < out.pmop_count ? &out.pmops[i] : &out.edge_mops[i - out.pmop_count];
            const int k = kind(m);
            kinds[k] += 1u;
            others[m->op] += k == OTHER;
            bmi += (m->op >= WF_MOP2_SHLX && m->op <= WF_MOP2_SARX) || (m->op >= WF_MOP2_ANDN && m->op <= WF_MOP2_BLSI);
        }
        bmi_functions += bmi != bmi_before;
    }
    const uint64_t emitted = kinds[OTHER] + kinds[ONE_MICRO_OP];
    printf("operations that emit code %lu (another %lu, PARAM_IN and UNDEF, emit none); one existing micro-op %lu (%.1f%%)\n",
           emitted, kinds[EMITS_NOTHING], kinds[ONE_MICRO_OP], 100.0 * (double)kinds[ONE_MICRO_OP] / (double)emitted);
    printf("BMI operations %lu, in %lu functions\nthe other kinds, from 0.25%% of the operations up:\n", bmi, bmi_functions);
    for (uint32_t op = 0; op < 256u; op++)
    {
        if (others[op] * 400u > emitted)
        {
            printf("  %-24s %5lu\n", op_name(op), others[op]);
        }
    }
    return 0;
}
