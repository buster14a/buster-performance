// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// In a disposable copy only. Insert after "s->name_max = 0u; // nothing is declared any more".
// Ask for every *resolved* name and physical field at the end of capture. Leave the frontend's
// deferred prototypes and record bodies alone. This makes cache population order observable
// in the control, without a second header reader or a different IR builder.
{
    const uint32_t first_type = opt->type_count;
    const uint32_t first_sig = opt->fn_sig_count;
    uint32_t names = 0u;
    uint32_t pending = 0u;
    uint32_t members = 0u;
    for (uint32_t id = 1u; id <= eng->ident_count && !eng->failed; id += 1u)
    {
        const uint32_t kind = wf_bind_sym_kind(eng->binds[id]);
        if (kind == WF_SYM_FUNC && eng->fn_proto_idx[id] != 0u)
        {
            pending += 1u;
        }
        else if ((kind >= WF_SYM_GLOBAL_DATA && kind <= WF_SYM_TYPEDEF) || kind == WF_SYM_TLS)
        {
            names += wf_opt_ident_type(eng, id) != 0u;
        }
    }
    for (uint32_t fi = 1u; fi <= eng->struct_field_count && !eng->failed; fi += 1u)
    {
        members += wf_opt_field_type(eng, fi) != 0u;
    }
    fprintf(stderr, "eager names=%u pending=%u fields=%u types=%u sigs=%u\n", names, pending, members,
            opt->type_count - first_type, opt->fn_sig_count - first_sig);
}
