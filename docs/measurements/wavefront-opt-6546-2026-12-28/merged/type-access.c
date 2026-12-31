// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Check every expected load in type-uses.awk from the encoding of its declaration.
// Use only the neutral module loader from the older comparison.
#define main diff_main
#include "../irdiff.c"
#undef main

int main(int argc, char** argv)
{
    Dump d = { 0 };
    if (argc != 3 || !read_dump(argv[1], &d)) return 1;
    unsigned used = (unsigned)atoi(argv[2]);
    if (used > 1024u || d.module.func_count != used + 1u) return 2;
    unsigned char seen[1024] = { 0 };
    unsigned total = 0, loads = 0, stores = 0, vol = 0, atomics = 0;
    unsigned lost = 0, added = 0, wrong = 0;
    for (unsigned i = 0; i < d.module.func_count; ++i)
    {
        WfOptFunc* f = &d.module.funcs[i];
        WfOptSymbol* s = &d.module.syms[f->sym_id];
        char name[48] = { 0 };
        if (s->name_len >= sizeof name) return 3;
        memcpy(name, d.module.str_pool + s->name_off, s->name_len);
        if (strcmp(name, "tag") == 0) continue;
        unsigned n = 0;
        if (sscanf(name, "query%u", &n) != 1 || n >= sizeof seen || seen[n]++) return 4;
        ++total;
        // callback, argument, local, then four pairs of indirect loads.
        // A non-volatile local remains an SSA value and has no stack slot.
        const bool outer = (n & 128u) != 0u;
        const bool middle = (n & 16u) != 0u;
        const bool inner = (n & 2u) != 0u;
        const bool atomic = (n & 4u) != 0u;
        const bool expected[] = {
            false, outer, outer, middle, inner, outer, middle, inner,
            outer, middle, inner, outer, middle, inner,
        };
        unsigned pos = 0, written = 0;
        for (unsigned j = 0; j < f->inst_count; ++j)
        {
            const WfOptInst* in = &f->insts[j];
            const bool v = (in->flags & BUSTER_WF_IR_F_VOLATILE) != 0;
            if (in->op == WF_IR_OP_STORE)
            {
                ++written;
                ++stores;
                if (!v || !outer || pos != 2u) ++wrong;
                continue;
            }
            if (in->op != WF_IR_OP_LOAD && in->op != WF_IR_OP_ATOMIC_LOAD) continue;
            if (pos == 2u && !outer) ++pos;
            if (pos >= 14u) return 5;
            bool scalar = pos >= 4u && (pos - 4u) % 3u == 0;
            bool a = in->op == WF_IR_OP_ATOMIC_LOAD;
            ++loads;
            atomics += a;
            vol += v;
            if (in->ty != (scalar ? WF_IR_TY_I32 : WF_IR_TY_PTR) ||
                a != (atomic && scalar) || (a && wf_ir_get_mo(in->flags) != WF_IR_MO_SEQ_CST))
                ++wrong;
            if (v != expected[pos])
            {
                fprintf(stderr, "%s\t%u\t%u\t%d\t%d\n", name, j, pos, expected[pos], v);
                lost += !v;
                added += v;
            }
            ++pos;
        }
        if (written != (unsigned)outer || pos != 14u) ++wrong;
    }
    for (unsigned i = 0; i < used; ++i)
        if (!seen[(i * 621u + 117u) % 1024u]) return 6;
    printf("%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n", total, loads, stores, vol, atomics, lost, added, wrong);
    wf_opt_mod_destroy(&d.module);
    free(d.buf);
    return total != used;
}
