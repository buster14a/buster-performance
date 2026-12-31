// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Single-use experimental build, inserted where eager.inc goes.
// Even the no-fill control walks exactly the same binding and physical field ranges.
// Reading a volatile flag at each eligible name keeps the sweep in all arms.
{
    extern volatile uint32_t wf_experiment_mask;
    for (uint32_t id = 1u; id <= eng->ident_count && !eng->failed; id += 1u)
    {
        const uint32_t kind = wf_bind_sym_kind(eng->binds[id]);
        if (((kind >= WF_SYM_GLOBAL_DATA && kind <= WF_SYM_TYPEDEF) || kind == WF_SYM_TLS) &&
            !(kind == WF_SYM_FUNC && eng->fn_proto_idx[id] != 0u))
        {
            const uint32_t bit = kind == WF_SYM_FUNC ? 1u : kind == WF_SYM_TYPEDEF ? 2u : 4u;
            if ((wf_experiment_mask & bit) != 0u)
            {
                (void)wf_opt_ident_type(eng, id);
            }
        }
    }
    for (uint32_t fi = 1u; fi <= eng->struct_field_count && !eng->failed; fi += 1u)
    {
        if ((wf_experiment_mask & 8u) != 0u)
        {
            (void)wf_opt_field_type(eng, fi);
        }
    }
}
