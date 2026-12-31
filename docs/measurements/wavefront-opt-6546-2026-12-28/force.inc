// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Generated controls only, in a disposable compiler. Insert just after
// "s->name_max = 0u; // nothing is declared any more" in wf_opt_finish_unit_cold.
// Visit all declaration versions visible to functions. Resolve even the
// frontend's deferred parameter lists, including those of unused functions.
{
    const uint32_t first_sig = opt->fn_sig_count;
    uint32_t names = 0u;
    uint32_t params = 0u;
    for (uint32_t i = 0u; i <= s->fn_count && !eng->failed; i += 1u)
    {
        const uint32_t at = i < s->fn_count ? i : BUSTER_WF_OPT_NAMES_END;
        (void)wf_opt_names_for(eng, at);
        if (s->name_at != s->name_mark)
        {
            for (uint32_t id = 1u; id <= eng->ident_count; id += 1u)
            {
                wf_opt_own_name_cold(eng, id);
            }
        }
        if (i < s->fn_count)
        {
            wf_opt_require_params(eng, i);
            const WfOptFnDesc* const fn = &s->fns[i];
            for (uint32_t p = 0u; p < fn->nparams && !eng->failed; p += 1u)
            {
                params += wf_opt_param_type(eng, fn, p) != 0u;
            }
        }
        for (uint32_t id = 1u; id <= eng->ident_count && !eng->failed; id += 1u)
        {
            const uint32_t kind = wf_bind_sym_kind(eng->binds[id]);
            if ((kind >= WF_SYM_GLOBAL_DATA && kind <= WF_SYM_TYPEDEF) || kind == WF_SYM_TLS)
            {
                names += wf_opt_ident_type(eng, id) != 0u;
            }
        }
    }
    for (uint32_t fi = 1u; fi <= eng->struct_field_count && !eng->failed; fi += 1u)
    {
        (void)wf_opt_field_type(eng, fi);
    }
    const uint32_t signatures = opt->fn_sig_count;
    for (uint32_t i = 1u; i < signatures && !eng->failed; i += 1u)
    {
        const WfOptFnSig* const sig = &opt->fn_sigs[i];
        for (uint32_t p = 0u; p < sig->nparams && !eng->failed; p += 1u)
        {
            params += wf_opt_project(eng, wf_opt_sig_param(eng, sig, p)) != 0u;
        }
    }
    fprintf(stderr, "forced names=%u signatures=%u parameters=%u\n", names, signatures - first_sig, params);
}
