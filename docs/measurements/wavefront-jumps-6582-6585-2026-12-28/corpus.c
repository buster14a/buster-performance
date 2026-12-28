// Compile one side of the gate's exact inventory for a separate, unmodified-parent comparison.
// From the Buster tree, clang -O2 -I. /path/to/corpus.c -o build/parent-inventory
// Arguments are absolute paths to a scratch directory, wf-inputs, buster-cc and buster-opt.
#define main wf_test_program_main
#include "src/tests/compiler/gates.c"
#undef main

int main(int argc, char** argv)
{
    WfGateCfg c = { 0 };
    WfCorporaRoots roots;
    WfOptPool pool = { 0 };
    bool ok = argc == 5 && wf_guard_start();
    if (ok)
    {
        snprintf(c.tmp_dir, sizeof(c.tmp_dir), "%s", argv[1]);
        snprintf(c.corpus, sizeof(c.corpus), "%s/corpus", argv[2]);
        snprintf(c.ctest, sizeof(c.ctest), "%s/c-testsuite/tests/single-exec", argv[2]);
        snprintf(c.lua_src, sizeof(c.lua_src), "%s/lua/src", argv[2]);
        snprintf(c.rad_root, sizeof(c.rad_root), "%s/raddebugger", argv[2]);
        snprintf(c.clang_bin, sizeof(c.clang_bin), "clang");
        snprintf(c.wf_cc_bin, sizeof(c.wf_cc_bin), "%s", argv[3]);
        snprintf(c.wf_opt_cc_bin, sizeof(c.wf_opt_cc_bin), "%s", argv[4]);
        ok = getcwd(c.repo, sizeof(c.repo)) != NULL && wf_mkdir_p(c.tmp_dir) &&
             wf_opt_pool_open(&pool, &c, "objcheck") && wf_rad_layout(&c, true) &&
             wf_oc_load(&c, &roots) && wf_oc_collect(&c);
        for (uint32_t m = 0u; m < 2u && ok; ++m)
        {
            for (uint32_t g = 0u; g < WF_OC_GROUPS && ok; ++g)
            {
                char dir[PATH_MAX];
                wf_oc_dir(&pool, m, (enum WfOcGroup)g, dir);
                ok = wf_mkdir_p(dir);
            }
        }
        const uint32_t runs = ok ? wf_oc_split(false) : 0u;
        uint32_t n = 0u;
        for (uint32_t i = 0u; i < runs && ok; ++i)
        {
            if (wf_oc_runs[i].mode < 2u)
            {
                ok = wf_oc_compile(&pool, i);
                n += wf_oc_runs[i].count;
            }
        }
        printf("%u units, %u compilations\n", wf_oc_count, n);
        wf_opt_pool_close(&pool);
        wf_guard_stop();
    }
    return ok ? 0 : 1;
}
