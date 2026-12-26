// Adapted from compare.c in buster-performance@ad0eab555, wavefront-opt-5692-two-pass-2026-12-26.
// Add home write masks and per-value use counts. Do not compare unused slot padding.
#define main b2_runner_main
#include "wf_opt_b2_test.c"
#undef main

int main(int argc, char** argv)
{
    size_t bytes = 0u;
    char why[256] = "load failed";
    uint8_t* buf = argc == 2 ? b2_read_file(argv[1], &bytes) : NULL;
    WfOptModule mod = { 0 };
    WfOptSoAModule smod = { 0 };
    WfOptB2Work work = { 0 };
    const size_t cap = 512u * 1024u * 1024u;
    const bool loaded = buf && wf_opt_mod_init_ex(&mod, cap, 65536u, 16384u, 131072u, 4u * 1024u * 1024u, 32u * 1024u * 1024u, 131072u) &&
                        wf_opt_load_bin(buf, bytes, &mod, why, sizeof(why));
    const bool built = loaded && wf_b2_soa_build_from_mod(&mod, &smod, cap);
    const bool ready = built && wf_b2_work_init(&work, cap);
    bool ok = ready;
    uint32_t wide = 0u;
    size_t writes = 0u;
    size_t uses = 0u;
    uint32_t cyclic = 0u;
    size_t rows = 0u;
    size_t peak = 0u;
    for (uint32_t i = 0u; i < smod.func_count && ok; i += 1u)
    {
        WfOptB2FuncOut out;
        WfB2SoaCtx ctx;
        wf_b2_work_reset_fn(&work);
        const WfOptSoAFunc* sf = &smod.funcs[i];
        ok = wf_b2_soa_live_dce(&work, sf, i, &out, &ctx);
        if (ok)
        {
            peak = work.arena.used > peak ? work.arena.used : peak;
            const size_t nx = out.live_in_xbb_count;
            const size_t stride = out.live_in_stride_u64;
            const size_t values = (out.val_count + 63u) >> 6;
            uint32_t counts[] = {i, out.block_count, out.live_inst_count, (uint32_t)nx, (uint32_t)stride};
            ok = fwrite(counts, sizeof(counts), 1, stdout) == 1;
            if (values != 0u)
            {
                ok = ok && fwrite(out.live_bits, sizeof(uint64_t), values, stdout) == values;
            }
            if (sf->base_fn->home_write_count != 0u)
            {
                const uint32_t count = sf->base_fn->home_write_count;
                ok = ok && ctx.hw_live && fwrite(ctx.hw_live, sizeof(uint8_t), count, stdout) == count;
                writes += count;
            }
            if (sf->val_count != 0u)
            {
                ok = ok && fwrite(ctx.use_cnt, sizeof(uint32_t), sf->val_count, stdout) == sf->val_count;
                uses += sf->val_count;
            }
            if (nx != 0u)
            {
                ok = ok && fwrite(out.live_in_xbb_val, sizeof(uint32_t), nx, stdout) == nx;
                for (uint32_t ri = 0u; ri < out.rpo_count && ok; ri += 1u)
                {
                    uint32_t b = out.rpo_order[ri];
                    rows += 1u;
                    ok = fwrite(&b, sizeof(b), 1, stdout) == 1 && fwrite(out.live_in_bits + (size_t)b * stride, sizeof(uint64_t), stride, stdout) == stride;
                }
            }
            if (nx > 64u)
            {
                wide += 1u;
                cyclic += (sf->base_fn->flags & BUSTER_WF_IR_FN_ACYCLIC) == 0u;
            }
        }
    }
    fprintf(stderr, "%s functions %u, %zu block live-ins, %zu write flags, %zu use counts, %u wide, %u wide cyclic, peak %zu bytes\n",
            ok ? "OK" : why, smod.func_count, rows, writes, uses, wide, cyclic, peak);
    if (ready)
    {
        wf_b2_work_destroy(&work);
    }
    if (built)
    {
        wf_b2_soa_destroy(&smod);
    }
    if (loaded)
    {
        wf_opt_mod_destroy(&mod);
    }
    free(buf);
    return ok ? 0 : 1;
}
