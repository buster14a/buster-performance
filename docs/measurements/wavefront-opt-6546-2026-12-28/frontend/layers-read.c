// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Decode a B1 module, then derive the expected classes independently
// from the function name. Report mismatches for either compiler.
#define main diff_main
#include "../irdiff.c"
#undef main

int main(int argc, char** argv)
{
    Dump d = { 0 };
    if (argc != 2 || !read_dump(argv[1], &d)) return 1;
    unsigned loads = 0;
    unsigned wrong = 0;
    unsigned narrow = 0;
    unsigned flags = 0;
    for (unsigned i = 0; i < d.module.func_count; ++i)
    {
        const WfOptFunc* f = &d.module.funcs[i];
        const WfOptSymbol* s = &d.module.syms[f->sym_id];
        char name[16] = { 0 };
        if (s->name_len != 6) return 2;
        memcpy(name, d.module.str_pool + s->name_off, s->name_len);
        unsigned number = 0;
        if (sscanf(name, "f%u", &number) != 1) return 3;
        const unsigned id = number / 10;
        if (id < 2 || id >= 8192) return 4;
        const unsigned count = 31u - (unsigned)__builtin_clz(id);
        unsigned l = 0;
        for (unsigned j = 0; j < f->inst_count; ++j)
        {
            const WfOptInst x = f->insts[j];
            const unsigned atomic = x.op == WF_IR_OP_ATOMIC_LOAD;
            if (x.op != WF_IR_OP_LOAD && !atomic) continue;
            if (l >= count) return 5;
            const unsigned layer = count - l - 1;
            const unsigned expected = (id >> layer & 1) ? 0 : layer == 0 ? 3 : 13;
            const unsigned expect_atomic = number % 10 == 6 && !l;
            const unsigned tag = f->aux[j].alias_id;
            const unsigned vol = (x.flags & BUSTER_WF_IR_F_VOLATILE) != 0;
            printf("%s\t%u\t%u\t%u\t%u\t%u\n", name, layer, expected, tag, atomic, vol);
            wrong += tag != expected;
            narrow += tag != expected && tag != 0;
            flags += atomic != expect_atomic || vol || (atomic && wf_ir_get_mo(x.flags) != WF_IR_MO_SEQ_CST);
            l += 1;
        }
        if (l != count)
        {
            fprintf(stderr, "%s has %u loads, expected %u\n", name, l, count);
            return 6;
        }
        loads += l;
    }
    fprintf(stderr, "%u functions %u loads %u differences %u narrow %u wrong flags\n",
            d.module.func_count, loads, wrong, narrow, flags);
    wf_opt_mod_destroy(&d.module);
    free(d.buf);
    return !!ferror(stdout);
}
