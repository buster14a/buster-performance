#!/usr/bin/env python3
"""Create passive placement/overflow observer copies of base, head, and head_keep_ovf.

Measures exact per-corpus placement counts and cleanly decomposes:
  (base -> head) = (base -> head_keep_ovf [pure pointee marks])
                 + (head_keep_ovf -> head [pure overflow-drop functions]).
"""
import os, shutil, sys

root = sys.argv[1]
base_src = os.path.join(root, "base")
head_src = os.path.join(root, "head")
obs_root = os.path.join(root, "ovf_sep")
os.makedirs(obs_root, exist_ok=True)

COUNTER_DECL = """
static uint64_t wf_obs_fns;
static uint64_t wf_obs_scan_calls;
static uint64_t wf_obs_ovf_fns;
static uint64_t wf_obs_raw_ovf_fns;
static uint64_t wf_obs_params_reg;
static uint64_t wf_obs_params_stack_at;
static uint64_t wf_obs_locals_reg;
static uint64_t wf_obs_locals_stack_at;
static uint64_t wf_obs_saved_used;
static uint64_t wf_obs_scan_marks;
static void wf_obs_print(void)
{
    fprintf(stderr, "WF_OBS fns=%llu scan_calls=%llu ovf_fns=%llu raw_ovf_fns=%llu scan_marks=%llu params_reg=%llu params_stack_at=%llu locals_reg=%llu locals_stack_at=%llu saved_used=%llu\\n",
            (unsigned long long)wf_obs_fns,
            (unsigned long long)wf_obs_scan_calls,
            (unsigned long long)wf_obs_ovf_fns,
            (unsigned long long)wf_obs_raw_ovf_fns,
            (unsigned long long)wf_obs_scan_marks,
            (unsigned long long)wf_obs_params_reg,
            (unsigned long long)wf_obs_params_stack_at,
            (unsigned long long)wf_obs_locals_reg,
            (unsigned long long)wf_obs_locals_stack_at,
            (unsigned long long)wf_obs_saved_used);
}
"""

def patch_tree(src_dir, dst_dir, keep_ovf):
    if os.path.exists(dst_dir):
        shutil.rmtree(dst_dir)
    os.makedirs(os.path.join(dst_dir, "src/buster/compiler"), exist_ok=True)
    os.makedirs(os.path.join(dst_dir, "tools/wavefront"), exist_ok=True)
    for fn in os.listdir(os.path.join(src_dir, "src/buster/compiler")):
        if fn.startswith("c_wavefront") or fn == "host_isa.h":
            shutil.copy2(os.path.join(src_dir, "src/buster/compiler", fn),
                         os.path.join(dst_dir, "src/buster/compiler", fn))
    for fn in os.listdir(os.path.join(src_dir, "tools/wavefront")):
        shutil.copy2(os.path.join(src_dir, "tools/wavefront", fn),
                     os.path.join(dst_dir, "tools/wavefront", fn))

    lp = os.path.join(dst_dir, "src/buster/compiler/c_wavefront_lower.c")
    s = open(lp).read()

    # 1. Insert counter decls right before wf_scan_addr_taken_cold
    anchor = "BUSTER_WF_WARM_OZ\nstatic bool wf_is_addr_taken_slow_cold("
    assert anchor in s, "missing wf_scan_addr_taken_cold anchor"
    s = s.replace(anchor, COUNTER_DECL + "\n" + anchor, 1)

    # 2. Instrument wf_scan_addr_taken_cold
    # Add raw overflow tracking if keep_ovf, plus scan_calls / ovf_fns / scan_marks
    old_scan_start = "    uint32_t nat = 0u;\n    uint64_t bloom = 0u;"
    assert old_scan_start in s
    if keep_ovf:
        new_scan_start = (
            "    wf_obs_scan_calls += 1u;\n"
            "    uint32_t raw_ids[64];\n"
            "    uint32_t raw_nat = 0u;\n"
            "    uint64_t raw_bloom = 0u;\n"
            "    bool raw_ovf = false;\n"
            "    uint32_t nat = 0u;\n"
            "    uint64_t bloom = 0u;"
        )
    else:
        new_scan_start = (
            "    wf_obs_scan_calls += 1u;\n"
            "    uint32_t nat = 0u;\n"
            "    uint64_t bloom = 0u;"
        )
    s = s.replace(old_scan_start, new_scan_start, 1)

    if keep_ovf:
        old_pointee_block = (
            "                        const uint8_t rk = r < body_end ? kinds[r] : WF_TOK_EOF;\n"
            "                        const bool pointee = (rk == WF_TOK_ARROW || rk == WF_TOK_LBRACKET);\n"
            "                        if (!pointee && (lp <= 1u || closed == lp || rk == WF_TOK_DOT))\n"
            "                        {\n"
            "                            aid = datas[q];\n"
            "                        }"
        )
        assert old_pointee_block in s, "missing pointee block for keep_ovf"
        new_pointee_block = (
            "                        const uint8_t rk = r < body_end ? kinds[r] : WF_TOK_EOF;\n"
            "                        const bool pointee = (rk == WF_TOK_ARROW || rk == WF_TOK_LBRACKET);\n"
            "                        if (!pointee && (lp <= 1u || closed == lp || rk == WF_TOK_DOT))\n"
            "                        {\n"
            "                            aid = datas[q];\n"
            "                        }\n"
            "                        // Mirror stock pre-fix scan to detect functions that overflowed in base:\n"
            "                        uint32_t raid = 0u;\n"
            "                        if (lp <= 1u)\n"
            "                        {\n"
            "                            raid = datas[q];\n"
            "                        }\n"
            "                        else\n"
            "                        {\n"
            "                            uint32_t rr = q + 1u;\n"
            "                            while (rr < body_end && kinds[rr] == WF_TOK_RPAREN)\n"
            "                            {\n"
            "                                rr += 1u;\n"
            "                            }\n"
            "                            const bool rcloses = (rr - (q + 1u)) >= lp;\n"
            "                            const bool rpointee = rr < body_end && (kinds[rr] == WF_TOK_ARROW || kinds[rr] == WF_TOK_LBRACKET);\n"
            "                            if (rcloses && !rpointee)\n"
            "                            {\n"
            "                                raid = datas[q];\n"
            "                            }\n"
            "                        }\n"
            "                        if (raid != 0u && !raw_ovf)\n"
            "                        {\n"
            "                            const uint64_t rbit = UINT64_C(1) << (raid & 63u);\n"
            "                            if ((raw_bloom & rbit) == 0u || !wf_is_addr_taken(raw_ids, raw_nat, raid))\n"
            "                            {\n"
            "                                if (raw_nat < 64u)\n"
            "                                {\n"
            "                                    raw_ids[raw_nat++] = raid;\n"
            "                                    raw_bloom |= rbit;\n"
            "                                }\n"
            "                                else\n"
            "                                {\n"
            "                                    raw_ovf = true;\n"
            "                                }\n"
            "                            }\n"
            "                        }"
        )
        s = s.replace(old_pointee_block, new_pointee_block, 1)

    old_ovf = (
        "                                eng->fn_at_bloom = ~UINT64_C(0);\n"
        "                                eng->fn_nat = 255u;\n"
        "                                done = true;\n"
        "                                break;"
    )
    assert old_ovf in s
    s = s.replace(old_ovf,
        "                                wf_obs_ovf_fns += 1u;\n"
        "                                wf_obs_raw_ovf_fns += 1u;\n"
        "                                eng->fn_at_bloom = ~UINT64_C(0);\n"
        "                                eng->fn_nat = 255u;\n"
        "                                done = true;\n"
        "                                break;", 1)

    old_end_scan = (
        "        if (!done)\n"
        "        {\n"
        "            eng->fn_at_bloom = bloom;\n"
        "            eng->fn_nat = (uint8_t)nat;\n"
        "        }"
    )
    assert old_end_scan in s
    if keep_ovf:
        new_end_scan = (
            "        if (!done)\n"
            "        {\n"
            "            if (raw_ovf)\n"
            "            {\n"
            "                wf_obs_raw_ovf_fns += 1u;\n"
            "                wf_obs_ovf_fns += 1u;\n"
            "                eng->fn_at_bloom = ~UINT64_C(0);\n"
            "                eng->fn_nat = 255u;\n"
            "            }\n"
            "            else\n"
            "            {\n"
            "                wf_obs_scan_marks += nat;\n"
            "                eng->fn_at_bloom = bloom;\n"
            "                eng->fn_nat = (uint8_t)nat;\n"
            "            }\n"
            "        }"
        )
    else:
        new_end_scan = (
            "        if (!done)\n"
            "        {\n"
            "            wf_obs_scan_marks += nat;\n"
            "            eng->fn_at_bloom = bloom;\n"
            "            eng->fn_nat = (uint8_t)nat;\n"
            "        }"
        )
    s = s.replace(old_end_scan, new_end_scan, 1)
    # Also handle early break on ai + 1u >= body_end
    old_early_end = (
        "                if (ai + 1u >= body_end)\n"
        "                {\n"
        "                    eng->fn_at_bloom = bloom;\n"
        "                    eng->fn_nat = (uint8_t)nat;\n"
        "                    done = true;\n"
        "                    break;\n"
        "                }"
    )
    assert old_early_end in s
    if keep_ovf:
        new_early_end = (
            "                if (ai + 1u >= body_end)\n"
            "                {\n"
            "                    if (raw_ovf)\n"
            "                    {\n"
            "                        wf_obs_raw_ovf_fns += 1u;\n"
            "                        wf_obs_ovf_fns += 1u;\n"
            "                        eng->fn_at_bloom = ~UINT64_C(0);\n"
            "                        eng->fn_nat = 255u;\n"
            "                    }\n"
            "                    else\n"
            "                    {\n"
            "                        wf_obs_scan_marks += nat;\n"
            "                        eng->fn_at_bloom = bloom;\n"
            "                        eng->fn_nat = (uint8_t)nat;\n"
            "                    }\n"
            "                    done = true;\n"
            "                    break;\n"
            "                }"
        )
    else:
        new_early_end = (
            "                if (ai + 1u >= body_end)\n"
            "                {\n"
            "                    wf_obs_scan_marks += nat;\n"
            "                    eng->fn_at_bloom = bloom;\n"
            "                    eng->fn_nat = (uint8_t)nat;\n"
            "                    done = true;\n"
            "                    break;\n"
            "                }"
        )
    s = s.replace(old_early_end, new_early_end, 1)

    # 3. Instrument the 4 register-allocation sites + fn_next_callee at epilogue:
    # Site A: wf_lower_local_decl_loop_cold
    old_a = (
        "                const bool promote_reg = !is_arr && !is_st && !is_i128 && !is_ld && decl_bd == 1u && pdepths[old_p] == 0u && next_callee < used_callee &&\n"
        "                                         (next_callee < 4u || (var_ty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
        "                                         !wf_is_addr_taken_fast(eng, vid);"
    )
    assert old_a in s, "missing Site A"
    new_a = (
        "                const bool obs_at_a = wf_is_addr_taken_fast(eng, vid);\n"
        "                if (!is_arr && !is_st && !is_i128 && !is_ld && obs_at_a)\n"
        "                {\n"
        "                    wf_obs_locals_stack_at += 1u;\n"
        "                }\n"
        "                const bool promote_reg = !is_arr && !is_st && !is_i128 && !is_ld && decl_bd == 1u && pdepths[old_p] == 0u && next_callee < used_callee &&\n"
        "                                         (next_callee < 4u || (var_ty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
        "                                         !obs_at_a;\n"
        "                if (promote_reg)\n"
        "                {\n"
        "                    wf_obs_locals_reg += 1u;\n"
        "                }"
    )
    s = s.replace(old_a, new_a, 1)

    # Site B: wf_stmt_local_decl_warm
    old_b = (
        "                const uint32_t ur = (uint32_t)(decl_bd == 1u) & (uint32_t)(nc < eng->fn_used_callee) &\n"
        "                                    ((uint32_t)(nc < 4u) | (uint32_t)((ty & BUSTER_WF_TY_PTR_MASK) == 0u)) &\n"
        "                                    (uint32_t)(!wf_is_addr_taken_fast(eng, vid));"
    )
    assert old_b in s, "missing Site B"
    new_b = (
        "                const bool obs_at_b = wf_is_addr_taken_fast(eng, vid);\n"
        "                if (obs_at_b)\n"
        "                {\n"
        "                    wf_obs_locals_stack_at += 1u;\n"
        "                }\n"
        "                const uint32_t ur = (uint32_t)(decl_bd == 1u) & (uint32_t)(nc < eng->fn_used_callee) &\n"
        "                                    ((uint32_t)(nc < 4u) | (uint32_t)((ty & BUSTER_WF_TY_PTR_MASK) == 0u)) &\n"
        "                                    (uint32_t)(!obs_at_b);\n"
        "                wf_obs_locals_reg += ur;"
    )
    s = s.replace(old_b, new_b, 1)

    # Site C: wf_bind_params_slow_cold
    old_c = (
        "                if (next_callee < used_callee &&\n"
        "                    (next_callee < 4u || (pty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
        "                    !wf_is_addr_taken_fast(eng, pid))\n"
        "                {"
    )
    assert old_c in s, "missing Site C"
    new_c = (
        "                const bool obs_at_c = wf_is_addr_taken_fast(eng, pid);\n"
        "                if (obs_at_c)\n"
        "                {\n"
        "                    wf_obs_params_stack_at += 1u;\n"
        "                }\n"
        "                if (next_callee < used_callee &&\n"
        "                    (next_callee < 4u || (pty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
        "                    !obs_at_c)\n"
        "                {\n"
        "                    wf_obs_params_reg += 1u;"
    )
    s = s.replace(old_c, new_c, 1)

    # Site D: wf_lower_function fast params
    old_d = (
        "            if (__builtin_expect(next_callee < used_callee && (next_callee < 4u || (pty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
        "                                 !wf_is_addr_taken_fast(eng, pid),\n"
        "                                 1))\n"
        "            {"
    )
    assert old_d in s, "missing Site D"
    new_d = (
        "            const bool obs_at_d = wf_is_addr_taken_fast(eng, pid);\n"
        "            if (obs_at_d)\n"
        "            {\n"
        "                wf_obs_params_stack_at += 1u;\n"
        "            }\n"
        "            if (__builtin_expect(next_callee < used_callee && (next_callee < 4u || (pty & BUSTER_WF_TY_PTR_MASK) == 0u) &&\n"
        "                                 !obs_at_d,\n"
        "                                 1))\n"
        "            {\n"
        "                wf_obs_params_reg += 1u;"
    )
    s = s.replace(old_d, new_d, 1)

    # Function count & saved_used at epilogue
    old_ep = "    const uint32_t ep_used_callee = eng->fn_used_callee;"
    assert old_ep in s, "missing epilogue anchor"
    new_ep = (
        "    wf_obs_fns += 1u;\n"
        "    wf_obs_saved_used += eng->fn_next_callee;\n"
        "    const uint32_t ep_used_callee = eng->fn_used_callee;"
    )
    s = s.replace(old_ep, new_ep, 1)

    open(lp, "w").write(s)

    # Print counters at end of wf_cc.c main/run before exit
    cc_p = os.path.join(dst_dir, "tools/wavefront/wf_cc.c")
    cs = open(cc_p).read()
    # Find final return / exit in wf_cc.c
    old_ret = "                    _exit(0);"
    assert old_ret in cs, "missing return rc in wf_cc.c"
    cs = cs.replace(old_ret, "                    wf_obs_print();\n                    _exit(0);", 1)
    open(cc_p, "w").write(cs)

patch_tree(base_src, os.path.join(obs_root, "base_cnt"), False)
patch_tree(head_src, os.path.join(obs_root, "head_cnt"), False)
patch_tree(head_src, os.path.join(obs_root, "head_keep_ovf_cnt"), True)
print("Patched 3 observer trees cleanly")
