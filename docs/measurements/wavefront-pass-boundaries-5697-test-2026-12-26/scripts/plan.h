// Count-only pass. All allocations made by the unmodified kernels, including
// padding and untouched capacity, are charged to the window. Release RA
// scratch after consuming each function's result, as in schedule.h.
static size_t array_bytes(size_t size)
{
    return (size + 63u) & ~(size_t)63u;
}

static size_t inputs(const WfOptSoAFunc* sf)
{
    const WfOptFunc* f = sf->base_fn;
    return sizeof(*f) + sizeof(*sf) + sizeof(WfB2SoaCtx) + sizeof(WfOptB2FuncOut) +
           32u * (size_t)sf->inst_pad +
           array_bytes(f->block_count * sizeof(*f->blocks)) +
           array_bytes(f->pred_count * sizeof(*f->preds)) +
           array_bytes(f->succ_count * sizeof(*f->succs)) +
           array_bytes(f->phi_arg_count * sizeof(*f->phi_args)) +
           array_bytes(f->call_arg_count * sizeof(*f->call_args)) +
           array_bytes(f->switch_case_count * sizeof(*f->switch_cases)) +
           array_bytes(f->ind_target_count * sizeof(*f->ind_targets)) +
           array_bytes(f->const_pool_count * sizeof(*f->const_pool));
}

static bool plan(const WfOptSoAModule* smod)
{
    WfOptB2Work work;
    if (!wf_b2_work_init(&work, 512u << 20))
        return false;
    visits = fopen("bin/visits", "w");
    FILE* sizes = fopen("bin/sizes", "w");
    if (!visits || !sizes)
        return false;
    for (uint32_t fi = 0; fi < smod->func_count; ++fi)
    {
        const WfOptSoAFunc* sf = &smod->funcs[fi];
        WfB2SoaCtx ctx;
        WfOptB2FuncOut out;
        wf_b2_work_reset_fn(&work);
        if (!wf_b2_soa_live_dce(&work, sf, fi, &out, &ctx) ||
            !wf_b2_soa_match(&work, sf, &out, &ctx))
            return false;
        size_t mid = work.arena.used;
        if (!wf_b2_soa_ra(&work, sf, &out, &ctx, false))
            return false;
        fprintf(sizes, "%u %u %zu %zu %zu\n", fi, sf->inst_count, inputs(sf),
                array_bytes(mid - work.persist_end), array_bytes(work.arena.used - mid));
    }
    wf_b2_work_destroy(&work);
    return fclose(visits) == 0 && fclose(sizes) == 0;
}
