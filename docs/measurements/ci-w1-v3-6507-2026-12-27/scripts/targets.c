// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Compile with -Dmain=wf_original_main -include PATH/TO/GATES.C.
// Print the checked-out selector's predictions before comparing with the
// actual executable traces and the independent expectations in inventory.c.
#undef main

static bool select_program(uint32_t slot, const char* only, const char* except, bool v3)
{
    WfGateCfg settings = {
        .only = only,
        .except = except,
        .ld_build = !v3,
        .ld_clang = v3,
        .host_v3 = v3,
    };
    return wf_build_wanted(&settings, slot, NULL);
}

int main(void)
{
    _Static_assert(BUSTER_WF_BUILD_COUNT == 27u, "review the new inventory");
    puts("slot\tbuild-table-name\tw1-vector\tw1-v3\tv3-1\tv3-2\tv3-3\tv3-4\tw2\tm1\tt1\tusers");
    for (uint32_t slot = 0u; slot < BUSTER_WF_BUILD_COUNT; ++slot)
    {
        const char* opt = "build,opt,san";
        const char* memory = "msan,equiv";
        const char* thread = "tsan,csmith,number,gen";
        printf("%u\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n",
               slot, wf_build_names[slot],
               select_program(slot, NULL, "opt,san", false),
               select_program(slot, "build", NULL, true),
               select_program(slot, NULL, "opt,san", true),
               select_program(slot, opt, NULL, true),
               select_program(slot, memory, NULL, true),
               select_program(slot, thread, NULL, true),
               select_program(slot, opt, NULL, false),
               select_program(slot, memory, NULL, false),
               select_program(slot, thread, NULL, false),
               wf_build_users[slot]);
    }
    return ferror(stdout) || fflush(stdout) != 0;
}
