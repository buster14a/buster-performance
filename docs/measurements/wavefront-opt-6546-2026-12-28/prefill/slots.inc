// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Separately count the size of a proposed projection pass, without performing it.
// Use one process per corpus, the same ordering as the matched pair.
{
    uint32_t skip = 0u;
    uint32_t ready = 0u;
    for (uint32_t id = 1u; id <= eng->ident_count && !eng->failed; id += 1u)
    {
        const uint32_t kind = wf_bind_sym_kind(eng->binds[id]);
        if (kind == WF_SYM_FUNC && eng->fn_proto_idx[id] != 0u)
        {
            skip += 1u;
        }
        else if ((kind >= WF_SYM_GLOBAL_DATA && kind <= WF_SYM_TYPEDEF) || kind == WF_SYM_TLS)
        {
            ready += 1u;
        }
    }
    fprintf(stderr, "slots %u %u %u %u\n", eng->ident_count, ready, skip, eng->struct_field_count);
}
