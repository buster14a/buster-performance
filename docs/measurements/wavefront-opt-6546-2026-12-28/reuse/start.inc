// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Snapshot the final file bindings just before the first stored body is lowered.
{
    if (eng->ident_count >= 524288u || eng->lazy_proto_count >= 65536u || eng->struct_count >= 524288u)
    {
        __builtin_trap();
    }
    reach_count = eng->ident_count;
    reach_lists = eng->lazy_proto_count;
    reach_records = eng->struct_count;
    for (uint32_t id = 1u; id <= reach_count; id += 1u)
    {
        const uint32_t k = wf_bind_sym_kind(eng->binds[id]);
        if ((k >= WF_SYM_GLOBAL_DATA && k <= WF_SYM_TYPEDEF) || k == WF_SYM_TLS)
        {
            reach_kind[id] = k;
            reach_typed[id] = opt->ident_meta[id].opt_ty != 0u;
        }
        if (k == WF_SYM_FUNC && eng->fn_proto_idx[id] != 0u)
        {
            reach_pending[eng->fn_proto_idx[id]] = 1u;
        }
    }
    for (uint32_t fi = 0u; fi < s->fn_count; fi += 1u)
    {
        reach_definition[s->fns[fi].name_id] = 1u;
    }
    for (uint32_t sid = 1u; sid <= reach_records; sid += 1u)
    {
        reach_lazy[sid] = wf_si_is_lazy(&eng->structs[sid]);
    }
    for (uint32_t pi = 1u; pi <= reach_lists; pi += 1u)
    {
        // Bit 2 distinguishes a list the frontend already read during initial capture.
        reach_pending[pi] |= (reach_read[pi] != 0u) << 1;
    }
}
