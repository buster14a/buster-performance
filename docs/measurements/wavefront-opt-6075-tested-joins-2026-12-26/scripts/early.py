# early.py TREE: makes the tree's wf_opt_b1_test print, for --file, how many homes each function may read before any write
import sys
p=sys.argv[1]+'/tools/wavefront/wf_opt_b1_test.c'; s=open(p).read()
f='''static inline uint64_t early_bit(const WfOptFunc* fn, uint32_t val, uint32_t base)
{
    const uint32_t h = val - fn->inst_count;
    return val >= fn->inst_count && h < fn->home_count && h - base < 64u ? UINT64_C(1) << (h - base) : 0u;
}
static uint32_t b1_early(const WfOptFunc* fn)
{
    static uint64_t in[8192];
    uint32_t total = 0u;
    for (uint32_t base = 0u; base < fn->home_count && fn->block_count <= 8192u; base += 64u)
    {
        memset(in, 0, sizeof(in));
        for (bool changed = true; changed;)
        {
            changed = false;
            for (uint32_t bb = fn->block_count; bb > 0u; bb -= 1u)
            {
                const WfOptBlock* const blk = &fn->blocks[bb - 1u];
                uint64_t live = 0u;
                for (uint32_t s = 0u; s < blk->succ_count; s += 1u) live |= in[fn->succs[blk->succ_off + s]];
                for (uint32_t w = 0u; w < blk->hw_count; w += 1u) live &= ~early_bit(fn, fn->inst_count + fn->home_writes[blk->hw_off + w].home, base);
                for (uint32_t w = 0u; w < blk->hw_count; w += 1u) live |= early_bit(fn, fn->home_writes[blk->hw_off + w].val, base);
                for (uint32_t i = blk->inst_off; i < blk->inst_off + blk->inst_count; i += 1u)
                {
                    live |= early_bit(fn, fn->insts[i].op0, base) | early_bit(fn, fn->insts[i].op1, base) | early_bit(fn, fn->insts[i].op2, base);
                    const bool call = fn->insts[i].op == WF_IR_OP_CALL || fn->insts[i].op == WF_IR_OP_CALL_IND;
                    for (uint32_t k = 0u; k < (call ? wf_ir_aux_hi(fn->aux[i].imm_u64) : 0u); k += 1u) live |= early_bit(fn, fn->call_args[wf_ir_aux_lo(fn->aux[i].imm_u64) + k], base);
                }
                changed = changed || live != in[bb - 1u];
                in[bb - 1u] = live;
            }
        }
        total += (uint32_t)__builtin_popcountll(in[0]);
    }
    return total;
}

'''
a='static bool b1_run_op_families(bool dump_ir)\n{'; assert s.count(a)==1; s=s.replace(a,f+a)
a='            if (vr.ok && !b1_fe_only && b1_t1_report)\n'; assert s.count(a)==1; k=s.index(a)
s=s[:k]+'''for (uint32_t fi = 0u; getenv("EARLY") != NULL && fi < mod.func_count; fi += 1u) { const uint32_t e = b1_early(&mod.funcs[fi]); if (e != 0u) printf("early %u of %u %s\\n", e, mod.funcs[fi].home_count, mod.str_pool + mod.syms[mod.funcs[fi].sym_id].name_off); }
            '''+s[k:]
open(p,'w').write(s)
