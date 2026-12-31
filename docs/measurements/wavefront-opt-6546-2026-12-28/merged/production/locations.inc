// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Record offsets of the rows in this function, relative to this compiler's IR arena.
// At no point does the diagnostic need to read discarded or uninitialized memory.
if (built)
{
    const WfOptFunc* const current = &cg->mod.funcs[funcs];
    const WfOptSymbol* const sym = &cg->mod.syms[current->sym_id];
    const uintptr_t origin = (uintptr_t)cg->mod.arena.base;
    fprintf(stderr, "row\t%u\t%u\t%.*s\t%zu\t%zu", fi, funcs + 1u, (int)sym->name_len,
            cg->mod.str_pool + sym->name_off, mc->arena_before, cg->mod.arena.used);
#define LOG_BYTES(field, count) \
    fprintf(stderr, "\t%lld\t%zu", (long long)(current->count ? ((uintptr_t)current->field - origin) : 0u), \
            (size_t)current->count * sizeof(*current->field))
    LOG_BYTES(blocks, block_count);
    LOG_BYTES(insts, inst_count);
    LOG_BYTES(aux, inst_count);
    LOG_BYTES(preds, pred_count);
    LOG_BYTES(succs, succ_count);
    LOG_BYTES(phi_args, phi_arg_count);
    LOG_BYTES(call_args, call_arg_count);
    LOG_BYTES(switch_cases, switch_case_count);
    LOG_BYTES(ind_targets, ind_target_count);
    LOG_BYTES(const_pool, const_pool_count);
    LOG_BYTES(home_tys, home_count);
    LOG_BYTES(home_writes, home_write_count);
#undef LOG_BYTES
    fputc('\n', stderr);
}
