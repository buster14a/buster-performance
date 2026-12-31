// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read load metadata without changing the IR. Compare against the written types.
#define main diff_main
#include "../../irdiff.c"
#undef main

static unsigned expected(unsigned n, unsigned which, bool inferred)
{
    if (inferred)
    {
        // The plain slots and the int accessed via a may_alias pointer slot.
        return n == 2 || n == 11 || n == 13 || (n == 3 && which == 1) ? 3 : 0;
    }
    // Non-aliasing pointer slots whose targets carry may_alias.
    if ((n == 10 || n == 16 || n == 71) && which == 0) return 13;
    // A may_alias pointer slot followed by an ordinary int.
    if ((n == 5 || n == 13 || n == 49 || n == 75 || n == 84 || n == 87) && which == 1) return 3;
    // Ordinary ints, explicit casts, promotions and an adjusted array typedef.
    if (n == 8 || n == 14 || n == 47 || n == 53 || n == 55 || n == 56 || n == 72 || n == 80 || n == 82) return 3;
    return 0;
}

int main(int argc, char** argv)
{
    Dump d = { 0 };
    const bool inferred = argc == 3 && strcmp(argv[2], "auto") == 0;
    const unsigned functions = inferred ? 16 : 87;
    if ((!inferred && argc != 2) || !read_dump(argv[1], &d) || d.module.func_count != functions) return 1;
    unsigned char seen[88] = { 0 };
    unsigned loads = 0;
    for (unsigned i = 0; i < d.module.func_count; ++i)
    {
        WfOptFunc* f = &d.module.funcs[i];
        WfOptSymbol* s = &d.module.syms[f->sym_id];
        char name[4] = { 0 };
        unsigned n = 0, l = 0;
        if (s->name_len != 3) return 2;
        memcpy(name, d.module.str_pool + s->name_off, 3);
        if (sscanf(name, "f%u", &n) != 1 || n < 1 || n > functions || seen[n]++) return 3;
        for (unsigned j = 0; j < f->inst_count; ++j)
        {
            const WfOptInst x = f->insts[j];
            const unsigned atomic = x.op == WF_IR_OP_ATOMIC_LOAD;
            if (x.op != WF_IR_OP_LOAD && !atomic) continue;
            const unsigned vol = (x.flags & BUSTER_WF_IR_F_VOLATILE) != 0;
            if (atomic && wf_ir_get_mo(x.flags) != WF_IR_MO_SEQ_CST) return 4;
            printf("%s\t%u\t%u\t%u\t%u\n", name, f->aux[j].alias_id, vol, atomic, expected(n, l, inferred));
            ++l;
        }
        const bool pair = inferred ? n == 3 : n == 5 || n == 10 || n == 13 || n == 16 || n == 49 || n == 71 || n == 75 || n == 84 || n == 87;
        if (l != (n == 26 ? 0u : pair ? 2u : 1u)) return 5;
        loads += l;
    }
    wf_opt_mod_destroy(&d.module);
    free(d.buf);
    return loads == (inferred ? 17u : 95u) && !ferror(stdout) ? 0 : 6;
}
