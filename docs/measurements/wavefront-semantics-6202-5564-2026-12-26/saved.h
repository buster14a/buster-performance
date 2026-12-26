// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included once in the driver's scratch copy. Read terminal state only, after writing the object.
static void audit_saved(const WfEngine* e, const char* file)
{
    uint64_t all_tokens = 0;
    uint64_t pending_tokens = 0;
    uint64_t lazy_tokens = 0;
    uint32_t pending = 0;
    uint32_t lazy = 0;
    uint32_t pending_from_pre = 0;
    uint32_t lazy_from_pre = 0;
    uint32_t held = 0;
#if BUSTER_WF_OPT
    const WfOptUnitStore* store = &e->opt->store;
    for (uint32_t i = 0; i < store->fn_count; ++i)
    {
        const WfOptFnDesc* fn = &store->fns[i];
        if ((fn->flags & BUSTER_WF_OPT_FN_DEFERRED_INLINE) != 0u)
        {
            ++held;
            all_tokens += fn->tok_count;
            if ((fn->flags & BUSTER_WF_OPT_FN_EMITTED) == 0u)
            {
                ++pending;
                pending_tokens += fn->tok_count;
            }
        }
    }
#else
    const WfDeferredInline* bodies = (const WfDeferredInline*)e->inl_defs;
    held = e->inl_def_count;
    for (uint32_t i = 0; i < e->inl_def_count; ++i)
    {
        all_tokens += bodies[i].tok_count;
        if (!bodies[i].emitted)
        {
            ++pending;
            pending_tokens += bodies[i].tok_count;
            pending_from_pre += i < e->pre_hwm_inl;
        }
    }
#endif
    for (uint32_t sid = 1; sid <= e->struct_count; ++sid)
    {
        if (e->structs[sid].has_lazy)
        {
            ++lazy;
            lazy_tokens += e->lazy_structs[sid].tok_len;
            lazy_from_pre += sid <= e->pre_hwm_struct;
        }
    }
    const char* last = strrchr(file, '/');
    fprintf(stderr, "END\t%s\t%u\t%llu\t%u\t%llu\t%u\t%u\t%u\t%llu\t%u\t%u\t%u\t%u\t%u\n",
            last == NULL ? file : last + 1, held, (unsigned long long)all_tokens,
            pending, (unsigned long long)pending_tokens, pending_from_pre, e->struct_count, lazy,
            (unsigned long long)lazy_tokens, lazy_from_pre, e->lazy_proto_count, e->redeclared_count,
            e->type_row_count, e->fn_sig_count);
}
