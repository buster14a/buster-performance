#define main b2_test_main
#include "wf_opt_b2_test.c"
#undef main

int main(int argc, char** argv)
{
    size_t len = 0;
    uint8_t* buf = b2_read_file(argv[1], &len);
    WfOptModule mod;
    memset(&mod, 0, sizeof(mod));
    WfOptSoAModule smod;
    memset(&smod, 0, sizeof(smod));
    if (buf == NULL || !wf_opt_mod_init_ex(&mod, 512u * 1024u * 1024u, 65536u, 16384u, 131072u, 4u * 1024u * 1024u, 32u * 1024u * 1024u, 131072u) || !wf_opt_load_bin(buf, len, &mod) || !wf_b2_soa_build_from_mod(&mod, &smod, 512u * 1024u * 1024u))
    {
        fprintf(stderr, "load fail\n");
        return 1;
    }
    WfOptB2Work work;
    memset(&work, 0, sizeof(work));
    wf_b2_work_init(&work, 512u * 1024u * 1024u);
    for (uint32_t fi = 0; fi < mod.func_count; fi++)
    {
        const WfOptFunc* fn = &mod.funcs[fi];
        if (!b2_func_name_eq(&mod, fn, argv[2])) continue;
        WfOptB2FuncOut out;
        memset(&out, 0, sizeof(out));
        if (!wf_b2_soa_run_func(&work, &smod.funcs[fi], fi, WF_B2_K_LIVE | WF_B2_K_MATCH | WF_B2_K_RA, false, &out)) { fprintf(stderr, "run fail\n"); return 1; }
        uint32_t hist[12] = {0}, ihist[12] = {0}, nhdr = 0;
        uint32_t* rel = calloc(fn->block_count, 4);
        wf_b2_fanout_rel(fn, out.rpo_order, out.rpo_num, out.rpo_count, rel);
        double relhist[12] = {0};
        uint32_t bad_dom = 0;
        for (uint32_t ri = 1; ri < out.rpo_count; ri++) { uint32_t b = out.rpo_order[ri]; uint32_t d = fn->blocks[b].dom_parent; if (d >= fn->block_count || out.rpo_num[d] >= ri) bad_dom++; }
        printf("bad dom=%u\n", bad_dom);
        for (uint32_t b = 0; b < fn->block_count; b++)
        {
            uint32_t d = out.loop_depth[b];
            hist[d < 11 ? d : 11]++;
            ihist[fn->blocks[b].loop_depth < 11 ? fn->blocks[b].loop_depth : 11]++;
            relhist[d < 11 ? d : 11] += rel[b] / 65536.0;
        }
        for (uint32_t ri = 0; ri < out.rpo_count; ri++)
        {
            uint32_t u = out.rpo_order[ri];
            const WfOptBlock* blk = &fn->blocks[u];
            for (uint32_t s = 0; s < blk->succ_count; s++)
            {
                uint32_t h = fn->succs[blk->succ_off + s];
                if (out.rpo_num[h] <= ri) { nhdr++; if (argc > 3) printf("  back edge %u -> %u (d=%u/%u, hdr preds=%u succ=%u)\n", u, h, out.loop_depth[u], out.loop_depth[h], fn->blocks[h].pred_count, fn->blocks[h].succ_count); }
            }
        }
        printf("%s: back edges=%u\n  exact depth hist:", argv[2], nhdr);
        for (int i = 0; i < 12; i++) if (hist[i]) printf(" d%d:%u(rel sum %.1f)", i, hist[i], relhist[i]);
        printf("\n  ir depth hist:");
        for (int i = 0; i < 12; i++) if (ihist[i]) printf(" d%d:%u", i, ihist[i]);
        printf("\n");
    }
    return 0;
}
