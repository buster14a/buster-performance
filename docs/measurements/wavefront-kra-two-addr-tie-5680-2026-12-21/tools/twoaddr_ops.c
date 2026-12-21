#define main b2_test_main
#include "wf_opt_b2_test.c"
#undef main
int main(int argc, char** argv)
{
    size_t len = 0; uint8_t* buf = b2_read_file(argv[1], &len);
    WfOptModule mod; memset(&mod, 0, sizeof(mod)); WfOptSoAModule smod; memset(&smod, 0, sizeof(smod));
    if (!wf_opt_mod_init_ex(&mod, 512u << 20, 65536u, 16384u, 131072u, 4u << 20, 32u << 20, 131072u) || !wf_opt_load_bin(buf, len, &mod) || !wf_b2_soa_build_from_mod(&mod, &smod, 512u << 20)) return 1;
    WfOptB2Work work; memset(&work, 0, sizeof(work)); wf_b2_work_init(&work, 512u << 20);
    static uint64_t two[256], all[256];
    for (uint32_t fi = 0; fi < mod.func_count; fi++)
    {
        WfOptB2FuncOut out; memset(&out, 0, sizeof(out));
        if (!wf_b2_soa_run_func(&work, &smod.funcs[fi], fi, WF_B2_K_LIVE | WF_B2_K_MATCH, false, &out)) return 1;
        const WfOptSoAFunc* sf = &smod.funcs[fi];
        for (uint32_t k = 0; k < out.vmop_count; k++)
        {
            const WfOptMop* m = &out.vmops[k];
            if (m->v_dst < sf->inst_count) { all[sf->op[m->v_dst]]++; if (m->flags & BUSTER_WF_VMOP_F_TWO_ADDR) two[sf->op[m->v_dst]]++; }
        }
    }
    for (int op = 0; op < 256; op++) if (two[op]) printf("op %3d two=%7lu of %7lu defs\n", op, two[op], all[op]);
    uint64_t ta = 0, tt = 0; for (int op = 0; op < 256; op++) { ta += all[op]; if (two[op]) tt += all[op]; }
    printf("values defined by a vmop: %lu; with an op that is ever two-address: %lu\n", ta, tt);
    return 0;
}
