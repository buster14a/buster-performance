// Invoke the repository's wide SysV gate with an independently built driver.
#define main wf_full_gates_entry
#include "src/tests/compiler/gates.c"
#undef main

int main(int argc, char** argv)
{
    static WfGateCfg cfg;
    bool ok = argc == 3 && getcwd(cfg.repo, sizeof(cfg.repo)) != NULL &&
              realpath(argv[1], cfg.wf_opt_cc_bin) != NULL && realpath(argv[2], cfg.tmp_dir) != NULL;
    strcpy(cfg.clang_bin, "clang");
    cfg.ld_clang = true;
    cfg.ld_lld = true;
    ok = ok && wf_guard_supported() && wf_guard_start() && wf_opt_wide_abi(&cfg);
    if (wf_guard_pid > 0)
    {
        wf_guard_stop();
    }
    return ok ? 0 : 1;
}
