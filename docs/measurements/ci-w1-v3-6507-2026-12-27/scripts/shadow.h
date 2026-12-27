// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Included once, inside wf_gate_build in a disposable rehearsal binary.
// Only after inventory pair and full controls, only at these two pinned trees.
// No hosted reader, policy, output reuse, or production switch.
    WfGateCfg owner = *cfg;
    owner.only = "build,opt,san";
    owner.except = NULL;
    const char* const mode = getenv("BUSTER_6507_REHEARSAL");
    bool rehearsal = mode && !strcmp(mode, "offline") && BUSTER_WF_BUILD_COUNT == 27u &&
                     alone && cfg->only && !strcmp(cfg->only, "build") && !cfg->except &&
                     cfg->host_v3 && cfg->ld_clang && cfg->keep_tmp && cfg->require_qemu;
    for (uint32_t slot = 0u; slot < BUSTER_WF_BUILD_COUNT; slot += 1u)
    {
        const bool current = slot != 3u && slot != 4u && slot != 5u;
        const bool covered = slot == 2u || (slot >= 7u && slot <= 16u) || slot == 22u;
        rehearsal = rehearsal && want[slot] == current && wf_build_wanted(&owner, slot, NULL) == covered;
    }
    if (rehearsal)
    {
        for (uint32_t slot = 0u; slot < BUSTER_WF_BUILD_COUNT; slot += 1u)
        {
            want[slot] = want[slot] && !wf_build_wanted(&owner, slot, NULL);
        }
        puts("6507 offline rehearsal, comparison subset with independent B2 probes");
    }
