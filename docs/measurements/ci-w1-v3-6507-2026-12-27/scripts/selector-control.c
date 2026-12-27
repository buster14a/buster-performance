// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compile exactly as for targets.c. Test the disposable selector in shadow.h
// against the real wf_build_wanted. This never grants credit for an owner.
#undef main

static void check_guard(const WfGateCfg* cfg, const char* setting, uint32_t local_flip, uint32_t owner_flip, bool reduce)
{
    const uint32_t end = BUSTER_WF_BUILD_COUNT;
    const bool retained[BUSTER_WF_BUILD_COUNT] = {
        [0] = true, [1] = true, [6] = true, [17] = true, [18] = true, [19] = true,
        [20] = true, [21] = true, [23] = true, [24] = true, [25] = true, [26] = true,
    };
    bool alone = false;
    bool want[BUSTER_WF_BUILD_COUNT];
    bool initial[BUSTER_WF_BUILD_COUNT];
    if ((setting ? setenv("BUSTER_6507_REHEARSAL", setting, 1) : unsetenv("BUSTER_6507_REHEARSAL")) != 0)
    {
        perror("rehearsal setting");
        exit(1);
    }
    for (uint32_t i = 0; i < end; i += 1)
    {
        want[i] = wf_build_wanted(cfg, i, &alone) != (i == local_flip);
        initial[i] = want[i];
    }
    // Reverse exactly one answer from the owner's selector, or none at END.
#define wf_build_wanted(c, i, a) (wf_build_wanted((c), (i), (a)) != ((i) == owner_flip))
#include "shadow.h"
#undef wf_build_wanted
    for (uint32_t i = 0; i < end; i += 1)
    {
        if (rehearsal != reduce || want[i] != (reduce ? retained[i] : initial[i]))
        {
            fprintf(stderr, "unexpected choice at %u, local flip %u, owner flip %u\n", i, local_flip, owner_flip);
            exit(1);
        }
    }
}

int main(void)
{
    _Static_assert(BUSTER_WF_BUILD_COUNT == 27u, "review the new inventory");
    const uint32_t end = BUSTER_WF_BUILD_COUNT;
    const WfGateCfg original = {
        .only = "build",
        .ld_clang = true,
        .host_v3 = true,
        .keep_tmp = true,
        .require_qemu = true,
    };
    check_guard(&original, NULL, end, end, false);
    check_guard(&original, "other", end, end, false);
    check_guard(&original, "offline", end, end, true);
    puts("unchanged build without the exact opt-in, 12 expected slots with it");
    WfGateCfg variant = original;
    variant.only = "build,opt,san";
    check_guard(&variant, "offline", end, end, false);
    variant.only = NULL;
    variant.except = "opt,san";
    check_guard(&variant, "offline", end, end, false);
    variant = original;
    variant.host_v3 = false;
    check_guard(&variant, "offline", end, end, false);
    variant = original;
    variant.ld_clang = false;
    variant.ld_build = true;
    check_guard(&variant, "offline", end, end, false);
    variant = original;
    variant.keep_tmp = false;
    check_guard(&variant, "offline", end, end, false);
    variant = original;
    variant.require_qemu = false;
    check_guard(&variant, "offline", end, end, false);
    puts("6 changed requests kept their original selection");
    for (uint32_t i = 0; i < end; i += 1)
    {
        check_guard(&original, "offline", i, end, false);
        check_guard(&original, "offline", end, i, false);
    }
    puts("27 local and 27 owner single-slot changes prevented subtraction");
    return ferror(stdout) || fflush(stdout) != 0;
}
