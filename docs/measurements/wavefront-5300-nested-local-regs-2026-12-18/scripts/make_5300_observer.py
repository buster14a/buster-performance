#!/usr/bin/env python3
"""Create passive register-home observer copies of base, arm1_mono, and head (arm2_reuse).

Measures exact per-corpus placement counts across all 7 corpora and cleanly separates:
  base -> arm1_mono (monotonic relaxation without block-exit reuse)
  arm1_mono -> head (arm2 block-exit register reuse)
while verifying exact .o / .text identity against uninstrumented base and head binaries.
"""
import os
import shutil
import sys

root = sys.argv[1]
base_src = os.path.join(root, "base")
head_src = os.path.join(root, "head")
obs_root = os.path.join(root, "obs_trees")
os.makedirs(obs_root, exist_ok=True)

COUNTER_DECL = """
static uint64_t wf_obs_fns;
static uint64_t wf_obs_loc_reg_top;
static uint64_t wf_obs_loc_reg_nested;
static uint64_t wf_obs_loc_reg_for;
static uint64_t wf_obs_loc_reg_warm;
static uint64_t wf_obs_loc_reg_cold;
static uint64_t wf_obs_loc_stack_vol;
static uint64_t wf_obs_loc_stack_other;
static uint64_t wf_obs_reuse_pops;
static uint64_t wf_obs_saved_used;
static void wf_obs_print(void)
{
    fprintf(stderr,
            "WF_OBS fns=%llu reg_top=%llu reg_nested=%llu reg_for=%llu reg_warm=%llu reg_cold=%llu stack_vol=%llu stack_other=%llu reuse_pops=%llu saved_used=%llu\\n",
            (unsigned long long)wf_obs_fns,
            (unsigned long long)wf_obs_loc_reg_top,
            (unsigned long long)wf_obs_loc_reg_nested,
            (unsigned long long)wf_obs_loc_reg_for,
            (unsigned long long)wf_obs_loc_reg_warm,
            (unsigned long long)wf_obs_loc_reg_cold,
            (unsigned long long)wf_obs_loc_stack_vol,
            (unsigned long long)wf_obs_loc_stack_other,
            (unsigned long long)wf_obs_reuse_pops,
            (unsigned long long)wf_obs_saved_used);
}
"""


def copy_tree(src_dir, dst_dir):
    if os.path.exists(dst_dir):
        shutil.rmtree(dst_dir)
    os.makedirs(os.path.join(dst_dir, "src/buster/compiler"), exist_ok=True)
    os.makedirs(os.path.join(dst_dir, "tools/wavefront"), exist_ok=True)
    for fn in os.listdir(os.path.join(src_dir, "src/buster/compiler")):
        if fn.startswith("c_wavefront") or fn == "host_isa.h":
            shutil.copy2(
                os.path.join(src_dir, "src/buster/compiler", fn),
                os.path.join(dst_dir, "src/buster/compiler", fn),
            )
    for fn in os.listdir(os.path.join(src_dir, "tools/wavefront")):
        shutil.copy2(
            os.path.join(src_dir, "tools/wavefront", fn),
            os.path.join(dst_dir, "tools/wavefront", fn),
        )


def patch_tree(src_dir, dst_dir, mode):
    """mode in ('base', 'arm1_mono', 'head')."""
    copy_tree(src_dir, dst_dir)
    lp = os.path.join(dst_dir, "src/buster/compiler/c_wavefront_lower.c")
    s = open(lp).read()

    anchor = "static inline __attribute__((always_inline)) void wf_bind_push("
    assert anchor in s, f"{mode}: missing anchor"
    s = s.replace(anchor, COUNTER_DECL + "\n" + anchor, 1)

    if mode == "base":
        old_a = (
            "                const bool promote_reg = !is_arr && !is_st && !is_i128 && !is_ld && decl_bd == 1u && pdepths[old_p] == 0u && next_callee < used_callee &&\n"
            "                                         (next_callee < 4u || (var_ty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
            "                                         !wf_is_addr_taken_fast(eng, vid);"
        )
        assert old_a in s, "base: missing Site A"
        new_a = old_a + (
            "\n                if (!is_arr && !is_st && !is_i128 && !is_ld)\n"
            "                {\n"
            "                    if (promote_reg)\n"
            "                    {\n"
            "                        wf_obs_loc_reg_cold += 1u;\n"
            "                        if (pdepths[old_p] != 0u) { wf_obs_loc_reg_for += 1u; }\n"
            "                        else if (decl_bd > 1u) { wf_obs_loc_reg_nested += 1u; }\n"
            "                        else { wf_obs_loc_reg_top += 1u; }\n"
            "                    }\n"
            "                    else\n"
            "                    {\n"
            "                        wf_obs_loc_stack_other += 1u;\n"
            "                    }\n"
            "                }"
        )
        s = s.replace(old_a, new_a, 1)

        old_b = (
            "                const uint32_t ur = (uint32_t)(decl_bd == 1u) & (uint32_t)(nc < eng->fn_used_callee) &\n"
            "                                    ((uint32_t)(nc < 4u) | (uint32_t)((ty & BUSTER_WF_TY_PTR_MASK) == 0u)) &\n"
            "                                    (uint32_t)(!wf_is_addr_taken_fast(eng, vid));"
        )
        assert old_b in s, "base: missing Site B"
        new_b = old_b + (
            "\n                if (ur != 0u)\n"
            "                {\n"
            "                    wf_obs_loc_reg_warm += 1u;\n"
            "                    if (decl_bd > 1u) { wf_obs_loc_reg_nested += 1u; }\n"
            "                    else { wf_obs_loc_reg_top += 1u; }\n"
            "                }\n"
            "                else\n"
            "                {\n"
            "                    wf_obs_loc_stack_other += 1u;\n"
            "                }"
        )
        s = s.replace(old_b, new_b, 1)

        old_ep = "    const uint32_t ep_used_callee = eng->fn_used_callee;"
        assert old_ep in s, "base: missing epilogue"
        new_ep = (
            "    wf_obs_fns += 1u;\n"
            "    wf_obs_saved_used += eng->fn_next_callee;\n"
            "    const uint32_t ep_used_callee = eng->fn_used_callee;"
        )
        s = s.replace(old_ep, new_ep, 1)
    else:
        # Both arm1_mono and head start from head_src
        if mode == "arm1_mono":
            old_pop = "        eng->fn_next_callee = (eng->fn_pad0 & 2u) == 0u ? undo[mark].prev_next_callee : eng->fn_next_callee;"
            assert old_pop in s, "arm1_mono: missing pop line"
            s = s.replace(old_pop, "        /* arm1_mono: no block-exit register reuse */", 1)
        else:
            old_pop = "        eng->fn_next_callee = (eng->fn_pad0 & 2u) == 0u ? undo[mark].prev_next_callee : eng->fn_next_callee;"
            assert old_pop in s, "head: missing pop line"
            new_pop = (
                "        if ((eng->fn_pad0 & 2u) == 0u && eng->fn_next_callee > undo[mark].prev_next_callee)\n"
                "        {\n"
                "            wf_obs_reuse_pops += (uint64_t)(eng->fn_next_callee - undo[mark].prev_next_callee);\n"
                "        }\n"
                "        " + old_pop.strip()
            )
            s = s.replace(old_pop, new_pop, 1)

        old_a = (
            "                const bool promote_reg = !is_arr && !is_st && !is_i128 && !is_ld && !top_v && !has_brace_init && nc < used_callee &&\n"
            "                                         (nc < 4u || (var_ty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
            "                                         !wf_is_addr_taken_fast(eng, vid);"
        )
        assert old_a in s, f"{mode}: missing Site A"
        new_a = old_a + (
            "\n                if (!is_arr && !is_st && !is_i128 && !is_ld)\n"
            "                {\n"
            "                    if (promote_reg)\n"
            "                    {\n"
            "                        wf_obs_loc_reg_cold += 1u;\n"
            "                        if (pdepths[old_p] != 0u) { wf_obs_loc_reg_for += 1u; }\n"
            "                        else if (decl_bd > 1u) { wf_obs_loc_reg_nested += 1u; }\n"
            "                        else { wf_obs_loc_reg_top += 1u; }\n"
            "                    }\n"
            "                    else if (top_v)\n"
            "                    {\n"
            "                        wf_obs_loc_stack_vol += 1u;\n"
            "                    }\n"
            "                    else\n"
            "                    {\n"
            "                        wf_obs_loc_stack_other += 1u;\n"
            "                    }\n"
            "                }"
        )
        s = s.replace(old_a, new_a, 1)

        old_b = (
            "                const uint32_t ur = (uint32_t)(!lv) & (uint32_t)(nc < eng->fn_used_callee) &\n"
            "                                    ((uint32_t)(nc < 4u) | (uint32_t)((ty & BUSTER_WF_TY_PTR_MASK) == 0u)) &\n"
            "                                    (uint32_t)(!wf_is_addr_taken_fast(eng, vid));"
        )
        assert old_b in s, f"{mode}: missing Site B"
        new_b = old_b + (
            "\n                if (ur != 0u)\n"
            "                {\n"
            "                    wf_obs_loc_reg_warm += 1u;\n"
            "                    if (decl_bd > 1u) { wf_obs_loc_reg_nested += 1u; }\n"
            "                    else { wf_obs_loc_reg_top += 1u; }\n"
            "                }\n"
            "                else if (lv)\n"
            "                {\n"
            "                    wf_obs_loc_stack_vol += 1u;\n"
            "                }\n"
            "                else\n"
            "                {\n"
            "                    wf_obs_loc_stack_other += 1u;\n"
            "                }"
        )
        s = s.replace(old_b, new_b, 1)

        old_ep = "    const uint32_t ep_used_callee = eng->fn_used_callee;"
        assert old_ep in s, f"{mode}: missing epilogue"
        new_ep = (
            "    wf_obs_fns += 1u;\n"
            "    wf_obs_saved_used += eng->fn_peak_callee;\n"
            "    const uint32_t ep_used_callee = eng->fn_used_callee;"
        )
        s = s.replace(old_ep, new_ep, 1)

    open(lp, "w").write(s)

    cc_p = os.path.join(dst_dir, "tools/wavefront/wf_cc.c")
    cs = open(cc_p).read()
    old_ret = "                    _exit(0);"
    assert old_ret in cs, f"{mode}: missing _exit(0) in wf_cc.c"
    cs = cs.replace(old_ret, "                    wf_obs_print();\n                    _exit(0);", 1)
    open(cc_p, "w").write(cs)


patch_tree(base_src, os.path.join(obs_root, "base_cnt"), "base")
patch_tree(head_src, os.path.join(obs_root, "arm1_mono_cnt"), "arm1_mono")
patch_tree(head_src, os.path.join(obs_root, "head_cnt"), "head")
print("Patched 3 #5300 observer trees cleanly: base_cnt, arm1_mono_cnt, head_cnt")
