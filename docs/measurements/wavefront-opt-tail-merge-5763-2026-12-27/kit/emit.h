// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Count rows passed to K-Enc, including expanded restores and actual branches.
// A linear disassembly also decodes data embedded in .text for switch tables.
static void log_emission(const WfOptModule* mod, const WfOptFunc* fn, const WfOptEmitOut* emit, uint32_t bytes)
{
    const WfOptSymbol* sym = mod->syms + fn->sym_id;
    uint32_t n[256] = { 0u };
    for (uint32_t i = 0u; i < emit->op_count; i += 1u)
    {
        n[emit->ops[i].op] += 1u;
    }
    fprintf(stderr, "%.*s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",
            (int)sym->name_len, mod->str_pool + sym->name_off, bytes, emit->op_count,
            n[WF_MOP2_RET], n[WF_MOP2_JMP], n[WF_MOP2_JCC], n[WF_MOP2_JMP_IND],
            n[WF_MOP2_CALL_REL], n[WF_MOP2_CALL_IND], emit->table_count, emit->entry_count);
}
