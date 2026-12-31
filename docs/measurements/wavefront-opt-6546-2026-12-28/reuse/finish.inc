// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// All functions have run. The names are back at their final bindings.
{
    unsigned total[4] = { 0 };
    unsigned ready[4] = { 0 };
    unsigned full[4] = { 0 };
    unsigned partial[4] = { 0 };
    unsigned seen[4] = { 0 };
    unsigned extra_full = 0u;
    unsigned extra_result = 0u;
    for (uint32_t id = 1u; id <= eng->ident_count; id += 1u)
    {
        const unsigned k = reach_kind[id];
        if (k != 0u)
        {
            const unsigned group = k == WF_SYM_TYPEDEF ? 0u : k != WF_SYM_FUNC ? 1u : reach_definition[id] ? 3u : 2u;
            total[group] += 1u;
            ready[group] += reach_typed[id];
            full[group] += reach_full[id] != 0u;
            partial[group] += reach_full[id] == 0u && reach_result[id] != 0u;
            seen[group] += reach_full[id];
        }
        else
        {
            extra_full += reach_full[id];
            extra_result += reach_result[id];
        }
    }
    for (unsigned g = 0u; g < 4u; g += 1u)
    {
        const char* const group[] = { "typedef", "object", "prototype", "definition" };
        fprintf(stderr, "reach_id %s %u %u %u %u %u\n", group[g], total[g], ready[g], full[g], partial[g], seen[g]);
    }
    unsigned stored = 0u;
    unsigned read = 0u;
    unsigned calls = 0u;
    unsigned early = 0u;
    unsigned bound = 0u;
    unsigned bound_read = 0u;
    for (uint32_t pi = 1u; pi <= reach_lists; pi += 1u)
    {
        if (eng->lazy_protos[pi].tok_len != 0u)
        {
            stored += 1u;
            read += reach_read[pi] != 0u;
            calls += reach_read[pi];
            early += (reach_pending[pi] & 2u) != 0u;
            bound += (reach_pending[pi] & 1u) != 0u;
            bound_read += (reach_pending[pi] & 1u) != 0u && reach_read[pi] != 0u;
        }
    }
    unsigned deferred = 0u;
    unsigned parsed = 0u;
    for (uint32_t sid = 1u; sid <= reach_records; sid += 1u)
    {
        if (reach_lazy[sid])
        {
            deferred += 1u;
            parsed += !wf_si_is_lazy(&eng->structs[sid]);
        }
    }
    unsigned emitted = 0u;
    for (uint32_t fi = 0u; fi < s->fn_count; fi += 1u)
    {
        emitted += (s->fns[fi].flags & BUSTER_WF_OPT_FN_EMITTED) != 0u;
    }
    fprintf(stderr, "reach_list %u %u %u %u %u %u %u %u %u %u %u %u\n",
            stored, read, calls, early, bound, bound_read, deferred, parsed, s->fn_count, emitted, extra_full, extra_result);
}
