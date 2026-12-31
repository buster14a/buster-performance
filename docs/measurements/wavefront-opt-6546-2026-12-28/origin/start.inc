// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Experimental snapshot. Keys 1/2 are resolved bindings in main/includes.
// Keys 4/8 would also open the frontend's outstanding lists.
{
    extern volatile uint32_t wf_experiment_mask;
    _Static_assert(sizeof(trial_token) >= BUSTER_WF_TILE_MAX, "origin buffer");
    if (eng->ident_count >= sizeof(trial_origin) || trial_total == 0u || trial_headers == 0u)
    {
        __builtin_trap();
    }
    trial_current = 0u;
    for (uint32_t id = 1u; id <= eng->ident_count && !eng->failed; id += 1u)
    {
        const uint32_t k = wf_bind_sym_kind(eng->binds[id]);
        if ((k >= WF_SYM_GLOBAL_DATA && k <= WF_SYM_TYPEDEF) || k == WF_SYM_TLS)
        {
            const uint32_t pi = k == WF_SYM_FUNC ? eng->fn_proto_idx[id] : 0u;
            const uint32_t bit = trial_origin[id] << (pi != 0u ? 2u : 0u);
#ifdef ORIGIN_REPORT
            if (!bit) fprintf(stderr,"unknown %u %.*s\n", k, (int)eng->ident_str_len[id],wf_ident_ptr(eng,id));
            trial_state[id] = bit != 0u ? bit : 16u;
            trial_prototype[id] = (unsigned short)pi;
#endif
            if ((wf_experiment_mask & bit) != 0u)
            {
                (void)wf_opt_ident_type(eng, id);
            }
        }
    }
}
