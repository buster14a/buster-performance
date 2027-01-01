// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Exercise the exact command constructor and copied-driver questions in the disposable harness.
#define main wf_bench_main
#include "bench.c"
#undef main

static bool check_mode(const char* root, const char* name, WfsDriver driver, char* flag, bool expected)
{
    WfsSide side = { .driver = driver, .flag = flag };
    const bool shown = wfs_side_shows_mode(root, name, &side, "buster-cc");
    printf("arm=%s flag=%s observed=%s expected=%s\n", name, flag, shown ? "accept" : "reject", expected ? "accept" : "reject");
    return shown == expected;
}

int main(int argc, char** argv)
{
    WfbWords common = { 0 };
    wfb_words(&common, "-w", "-c", "one.c", "-o", "one.o", NULL);
    WfbWords a = wfb_corpora_side_command("a", &common, "-O2");
    WfbWords b = wfb_corpora_side_command("b", &common, "--wf-opt+-O2");
    WfbWords c = wfb_corpora_side_command("c", &common, "-O0");
    bool ok = argc == 2 && a.count == 7u && b.count == 8u && c.count == 7u;
    ok = ok && strcmp(a.items[6], "-O2") == 0 && strcmp(b.items[6], "--wf-opt") == 0 && strcmp(b.items[7], "-O2") == 0;
    ok = ok && strcmp(c.items[6], "-O0") == 0 && !wfb_corpora_same_footprint(&a, &b, true) && wfb_corpora_same_footprint(&a, &c, true);
    ok = ok && wfs_side_flag_ok(WFS_DRIVER_OPT, "--wf-opt+-O2") && !wfs_side_flag_ok(WFS_DRIVER_CC, "--wf-opt+-O2");
    ok = ok && !wfs_side_flag_ok(WFS_DRIVER_OPT, "--wf-opt+-O0") && !wfs_side_flag_ok(WFS_DRIVER_OPT, "--wf-opt+-O2+extra");
    if (ok)
    {
        puts("timed -O2 and --wf-opt -O2 differ in stack footprint and request equalization");
        ok = check_mode(argv[1], "cc", WFS_DRIVER_CC, "-O0", true) &&
             check_mode(argv[1], "opt", WFS_DRIVER_OPT, "-O2", true) &&
             check_mode(argv[1], "embed2", WFS_DRIVER_OPT, "--wf-opt+-O2", true) &&
             check_mode(argv[1], "lean", WFS_DRIVER_CC, "-O0", true) &&
             check_mode(argv[1], "lean", WFS_DRIVER_OPT, "--wf-opt+-O2", true) &&
             check_mode(argv[1], "packed", WFS_DRIVER_CC, "-O0", true) &&
             check_mode(argv[1], "packed", WFS_DRIVER_OPT, "--wf-opt+-O2", true) &&
             check_mode(argv[1], "packed", WFS_DRIVER_OPT, "-O2", false) &&
             check_mode(argv[1], "opt", WFS_DRIVER_CC, "-O0", false) &&
             check_mode(argv[1], "cc", WFS_DRIVER_OPT, "--wf-opt+-O2", false);
    }
    free(a.items);
    free(b.items);
    free(c.items);
    free(common.items);
    puts(ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
