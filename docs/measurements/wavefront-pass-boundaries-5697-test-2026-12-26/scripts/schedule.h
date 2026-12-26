// The generated table is specific to the SHA-checked SQLite dump.
#include "windows.h"

static BUSTER_B2_NOINLINE bool by_stage(WfOptB2Work* work, const WfOptSoAModule* smod,
                                         uint64_t* sink, WfOptMopDumpWriter* writer)
{
    WfB2SoaCtx ctx[MAX_COUNT];
    WfOptB2FuncOut out[MAX_COUNT];
    uint32_t first = 0;
    for (size_t n = 0; n < sizeof(ends) / sizeof(*ends); ++n)
    {
        const uint32_t count = ends[n] - first;
        if (ends[n] > smod->func_count || !count || count > MAX_COUNT)
            return false;
        const WfOptSoAFunc* sf = smod->funcs + first;
        wf_b2_work_reset_fn(work);
        for (uint32_t i = 0; i < count; ++i)
            if (!wf_b2_soa_live_dce(work, sf + i, first + i, out + i, ctx + i))
                return false;
        for (uint32_t i = 0; i < count; ++i)
            if (!wf_b2_soa_match(work, sf + i, out + i, ctx + i))
                return false;
        const size_t mark = work->arena.used;
        for (uint32_t i = 0; i < count; ++i)
        {
            work->arena.used = mark;
            if (!wf_b2_soa_ra(work, sf + i, out + i, ctx + i, false))
                return false;
            *sink += out[i].pmop_count + out[i].edge_mop_count + out[i].live_inst_count;
            if (writer)
                wf_b2_mop_writer_add_func(writer, sf[i].base_fn, out + i);
        }
        first = ends[n];
    }
    return first == smod->func_count;
}
