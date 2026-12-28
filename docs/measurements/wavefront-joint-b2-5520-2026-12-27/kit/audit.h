#pragma once
#include <unistd.h>

// Validation build only. Dump the actual inputs on fd 3, with no addresses or arena
// capacities, and route/stream identities on fd 4. Compare the streams byte for byte.
static bool joint_write(const void* data, size_t len)
{
    size_t off = 0u;
    bool ok = true;
    while (off < len && ok)
    {
        const ssize_t sent = write(3, (const uint8_t*)data + off, len - off);
        ok = sent > 0;
        off += ok ? (size_t)sent : 0u;
    }
    return ok;
}

static bool joint_input(const WfOptB2Work* work, const WfOptSoAFunc* sf, uint32_t fi, uint32_t kernels)
{
    const WfOptFunc* fn = sf->base_fn;
    const uint32_t header[] = {
        fi, kernels, work->isa, work->unshared_slots, sf->val_count, sf->val_pad, fn->sym_id, fn->ret_ty, fn->ret_agg_size,
        fn->flags, fn->param_off, fn->param_count, fn->loop_count, fn->irreducible_scc_count, fn->call_site_count,
        (uint32_t)fn->isa, (uint32_t)(fn->isa >> 32), fn->block_count, fn->inst_count, fn->pred_count, fn->succ_count,
        fn->phi_arg_count, fn->call_arg_count, fn->switch_case_count, fn->ind_target_count, fn->const_pool_count,
        fn->home_count, fn->home_write_count
    };
    bool ok = joint_write(header, sizeof(header)) && joint_write(sf->op, (size_t)sf->val_pad * 32u) &&
              joint_write(fn->insts, (size_t)fn->inst_count * sizeof(*fn->insts)) &&
              joint_write(fn->aux, (size_t)fn->inst_count * sizeof(*fn->aux)) &&
              joint_write(fn->blocks, (size_t)fn->block_count * sizeof(*fn->blocks)) &&
              joint_write(fn->preds, (size_t)fn->pred_count * sizeof(*fn->preds)) &&
              joint_write(fn->succs, (size_t)fn->succ_count * sizeof(*fn->succs)) &&
              joint_write(fn->phi_args, (size_t)fn->phi_arg_count * sizeof(*fn->phi_args)) &&
              joint_write(fn->call_args, (size_t)fn->call_arg_count * sizeof(*fn->call_args)) &&
              joint_write(fn->switch_cases, (size_t)fn->switch_case_count * sizeof(*fn->switch_cases)) &&
              joint_write(fn->ind_targets, (size_t)fn->ind_target_count * sizeof(*fn->ind_targets)) &&
              joint_write(fn->const_pool, (size_t)fn->const_pool_count * sizeof(*fn->const_pool)) &&
              joint_write(fn->home_tys, (size_t)fn->home_count * sizeof(*fn->home_tys)) &&
              joint_write(fn->home_writes, (size_t)fn->home_write_count * sizeof(*fn->home_writes));
    for (uint32_t i = 0u; i < sf->inst_count && ok; i += 1u)
    {
        if (sf->op[i] == WF_IR_OP_SYMADDR && work->syms)
        {
            const uint32_t flags = work->syms[wf_ir_aux_lo(sf->imm_u64[i])].flags;
            ok = joint_write(&flags, sizeof(flags));
        }
    }
    return ok;
}

static bool joint_audit(WfOptB2Work* work, const WfOptSoAFunc* sf, uint32_t fi, uint32_t kernels,
                        bool record, WfOptB2FuncOut* out)
{
    bool masks = false;
    const uint32_t wide = wf_b2_soa_widest(sf, &masks);
    bool ok = joint_input(work, sf, fi, kernels);
#ifdef BUSTER_JOINT_MAIN
    ok = ok && wf_b2_soa_run_func(work, sf, fi, kernels, record, out);
    const char* route = "main";
#else
    ok = ok && joint_run(work, sf, fi, kernels, record, out);
    const char* route = kernels != WF_B2_K_ALL ? "partial" : work->unshared_slots ? "twice" : wide > 16u ? "wide" : masks ? "mask" : "direct";
#endif
    if (ok)
    {
        const uint32_t pm = wf_opt_crc32c((const uint8_t*)out->pmops, (size_t)out->pmop_count * sizeof(WfOptPhysMop));
        const uint32_t edge = wf_opt_crc32c((const uint8_t*)out->edge_mops, (size_t)out->edge_mop_count * sizeof(WfOptPhysMop));
        ok = dprintf(4, "%u\t%u\t%u\t%u\t%u\t%s\t%08x\t%08x\n", fi, sf->inst_count, work->unshared_slots, wide, masks, route, pm, edge) > 0;
    }
    return ok;
}
