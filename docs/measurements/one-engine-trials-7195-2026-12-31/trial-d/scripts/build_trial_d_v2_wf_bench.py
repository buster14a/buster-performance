#!/usr/bin/env python3
"""
Builds the tightened Trial D v2 disposable wf_bench glue on top of frozen f52284f6477a
+ approved Trial A glue (wf_bench_trial_a_glue.patch):
  - Known WFS_DRIVER_OPT sides use wfb_hot_set_of_opt() which NEVER falls back to wfb_hot_driver.
  - Supports explicit --optimizer-10 / --optimizer-shared-body-9 in --check-placements AND
    BUSTER_SWEEP_BASE_HOT_SET / BUSTER_SWEEP_HEAD_HOT_SET in wfs_build so D's first sweep
    enforces D0 == optimizer-10 and D1v2 == optimizer-shared-body-9 even if another list
    happens to be valid (e.g. D0 cannot match optimizer-shared-body-9 via its 35B wrapper).
  - Preserves Trial A controls (A4R --wf-opt check, SOURCE_DATE_EPOCH forwarding, WF mode checks,
    common-function offset shift reporting, zero timing/threshold edits).
  - Exports both frozen-vs-head patch (wf_bench_trial_d_v2_glue.patch) and Trial-D-from-A delta
    (wf_bench_trial_d_v2_from_a.patch), verifies single_return and git apply --check.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile


def run(cmd, cwd=None, check=True):
    p = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if check and p.returncode != 0:
        raise RuntimeError(f"cmd failed ({p.returncode}): {cmd}\nSTDOUT:\n{p.stdout}\nSTDERR:\n{p.stderr}")
    return p


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", required=True)
    ap.add_argument("--trial-d", required=True)
    ap.add_argument("--trial-a-patch", required=True)
    ap.add_argument("--clang", required=True)
    ap.add_argument("--single-return", required=True)
    args = ap.parse_args()

    work = tempfile.mkdtemp(prefix="wf_bench_d_v2_")
    try:
        # 1. Export frozen f52284f6477a src/buster into an isolated git index (ZERO temporary git commits; git write-tree snapshots only)
        run(["bash", "-c", f"git -C '{args.root}' archive f52284f6477a5f5e152c898d10e7bf29f80410f1 src/buster | tar -x -C '{work}'"])
        run(["git", "init", "-q"], cwd=work)
        run(["git", "add", "src/buster"], cwd=work)
        base_tree = run(["git", "write-tree"], cwd=work).stdout.strip()

        # 2. Apply approved Trial A glue patch and snapshot tree (no commit)
        run(["git", "apply", "--check", args.trial_a_patch], cwd=work)
        run(["git", "apply", args.trial_a_patch], cwd=work)
        run(["git", "add", "src/buster"], cwd=work)
        a_tree = run(["git", "write-tree"], cwd=work).stdout.strip()

        # 3. Edit hot_functions.h
        hf_path = os.path.join(work, "src/buster/tools/dev/hot_functions.h")
        hf = open(hf_path, encoding="utf-8").read()
        old_hf = "#define BUSTER_WF_HOT_OPTIMIZER"
        new_hf = (
            "// Trial D (#7195): unified-statement-walk buster-opt head replaces {wf_lower_function_body_base, wf_sink_walk_body}\n"
            "// with the single shared walk wf_lower_function_body_fast (9 genuine active symbols; zero fictional symbols).\n"
            "#define BUSTER_WF_HOT_OPTIMIZER_SHARED_BODY                                                                                    \\\n"
            "    \"wf_eval_expr_base\", \"wf_lower_function_body_fast\", \"wf_lex_tile_core\", \"wf_pp_expand_raw_to_tile\", \"wf_encode_flush\",     \\\n"
            "        \"wf_handle_directive\", \"wf_warp_inactive_if\", \"wf_sink_walk_expr\", \"wf_opt_ssa_finalize\"\n"
            "\n"
            "#define BUSTER_WF_HOT_OPTIMIZER"
        )
        assert hf.count(old_hf) == 1
        hf = hf.replace(old_hf, new_hf, 1)
        open(hf_path, "w", encoding="utf-8").write(hf)

        # 4. Edit bench.c
        bc_path = os.path.join(work, "src/buster/tools/dev/bench.c")
        bc = open(bc_path, encoding="utf-8").read()

        old_sets = 'static const WfbHotSet wfb_hot_optimizer = { { BUSTER_WF_HOT_OPTIMIZER }, BUSTER_WFB_HOT_SYM_COUNT, "" };'
        new_sets = (
            'static const WfbHotSet wfb_hot_optimizer = { { BUSTER_WF_HOT_OPTIMIZER }, BUSTER_WFB_HOT_SYM_COUNT, "" };\n'
            'static const WfbHotSet wfb_hot_optimizer_shared_body = { { BUSTER_WF_HOT_OPTIMIZER_SHARED_BODY, NULL }, 9u, "" };'
        )
        assert bc.count(old_sets) == 1
        bc = bc.replace(old_sets, new_sets, 1)

        old_hot_fn = """static const WfbHotSet* wfb_hot_set_of(const char* const* args, uint32_t arg_count)
{
    const WfbHotSet* set = &wfb_hot_driver;
    for (uint32_t i = 0u; i < arg_count; i += 1u)
    {
        uint64_t addrs[BUSTER_WFB_HOT_SYM_COUNT] = { 0 };
        char err[256];
        if (strcmp(args[i], ":::") != 0)
        {
            // What it lacks doesn't matter here, nor whether it can be read: the check itself says so.
            (void)wfb_read_elf_hot_addrs(args[i], &wfb_hot_optimizer, addrs, err, sizeof(err));
        }
        for (uint32_t k = 0u; k < wfb_hot_count(&wfb_hot_optimizer); k += 1u)
        {
            bool shared = false;
            for (uint32_t n = 0u; n < wfb_hot_count(&wfb_hot_driver); n += 1u)
            {
                shared = shared || strcmp(wfb_hot_optimizer.names[k], wfb_hot_driver.names[n]) == 0;
            }
            set = addrs[k] != 0u && !shared ? &wfb_hot_optimizer : set;
        }
    }
    return set;
}"""
        new_hot_fn = """// Strict hot-set selection for a known WFS_DRIVER_OPT side: NEVER falls back to wfb_hot_driver.
// Returns &wfb_hot_optimizer_shared_body (9 syms) ONLY when every ELF has all 9 shared-body symbols AND lacks
// both legacy body-walk symbols (wf_lower_function_body_base, wf_sink_walk_body); otherwise returns
// &wfb_hot_optimizer (10 syms) so missing optimizer-only symbols always fail closed.
static const WfbHotSet* wfb_hot_set_of_opt(const char* const* args, uint32_t arg_count)
{
    const WfbHotSet* set = &wfb_hot_optimizer;
    uint32_t files = 0u;
    bool all_shared_body = true;
    for (uint32_t i = 0u; i < arg_count; i += 1u)
    {
        if (strcmp(args[i], ":::") != 0)
        {
            uint64_t opt_addrs[BUSTER_WFB_HOT_SYM_COUNT] = { 0 };
            uint64_t sh_addrs[BUSTER_WFB_HOT_SYM_COUNT] = { 0 };
            char err[256];
            files += 1u;
            (void)wfb_read_elf_hot_addrs(args[i], &wfb_hot_optimizer, opt_addrs, err, sizeof(err));
            const bool has_shared_set = wfb_read_elf_hot_addrs(args[i], &wfb_hot_optimizer_shared_body, sh_addrs, err, sizeof(err));
            const bool has_old_body = opt_addrs[1] != 0u || opt_addrs[8] != 0u;
            all_shared_body = all_shared_body && has_shared_set && !has_old_body;
        }
    }
    if (files > 0u && all_shared_body)
    {
        set = &wfb_hot_optimizer_shared_body;
    }
    return set;
}

static const WfbHotSet* wfb_hot_set_of(const char* const* args, uint32_t arg_count)
{
    const WfbHotSet* set = &wfb_hot_driver;
    uint32_t files = 0u;
    bool all_shared_body = true;
    for (uint32_t i = 0u; i < arg_count; i += 1u)
    {
        uint64_t addrs[BUSTER_WFB_HOT_SYM_COUNT] = { 0 };
        uint64_t sh_addrs[BUSTER_WFB_HOT_SYM_COUNT] = { 0 };
        char err[256];
        if (strcmp(args[i], ":::") != 0)
        {
            files += 1u;
            // What it lacks doesn't matter here, nor whether it can be read: the check itself says so.
            (void)wfb_read_elf_hot_addrs(args[i], &wfb_hot_optimizer, addrs, err, sizeof(err));
            const bool has_shared_set = wfb_read_elf_hot_addrs(args[i], &wfb_hot_optimizer_shared_body, sh_addrs, err, sizeof(err));
            const bool has_old_body = addrs[1] != 0u || addrs[8] != 0u;
            all_shared_body = all_shared_body && has_shared_set && !has_old_body;
        }
        for (uint32_t k = 0u; k < wfb_hot_count(&wfb_hot_optimizer); k += 1u)
        {
            bool shared = false;
            for (uint32_t n = 0u; n < wfb_hot_count(&wfb_hot_driver); n += 1u)
            {
                shared = shared || strcmp(wfb_hot_optimizer.names[k], wfb_hot_driver.names[n]) == 0;
            }
            set = addrs[k] != 0u && !shared ? &wfb_hot_optimizer : set;
        }
    }
    if (files > 0u && all_shared_body)
    {
        set = &wfb_hot_optimizer_shared_body;
    }
    return set;
}"""
        assert bc.count(old_hot_fn) == 1
        bc = bc.replace(old_hot_fn, new_hot_fn, 1)

        # Add unit self-tests for wfb_hot_set_of_opt inside wfb_self_test_placement_sets
        old_st_tail = """    for (uint32_t i = 0u; i < named; i += 1u)
    {
        (void)unlink(paths[i]);
    }"""
        new_st_tail = """    // Trial D strict optimizer hot-set tests:
    // (1) Known optimizer side NEVER falls back to wfb_hot_driver when optimizer-only symbols vanish (cc0/cc1 rejected).
    // (2) Genuine 10-sym opt0/opt1 selects wfb_hot_optimizer (PASS); genuine 9-sym sh0/sh1 selects wfb_hot_optimizer_shared_body (PASS).
    char sh_paths[2][64];
    bool sh_made = false;
    if (ok)
    {
        snprintf(sh_paths[0], sizeof(sh_paths[0]), "%s/sh0", room);
        snprintf(sh_paths[1], sizeof(sh_paths[1]), "%s/sh1", room);
        sh_made = wfb_write_test_elf(sh_paths[0], &wfb_hot_optimizer_shared_body, a0) &&
                  wfb_write_test_elf(sh_paths[1], &wfb_hot_optimizer_shared_body, a1);
        ok = sh_made;
        const char* const cc_pair[2] = { paths[0], paths[1] };
        const char* const opt_pair[2] = { paths[2], paths[3] };
        const char* const sh_pair[2] = { sh_paths[0], sh_paths[1] };
        const char* const mix_pair[2] = { paths[2], sh_paths[1] };
        const WfbHotSet* const s_cc = wfb_hot_set_of_opt(cc_pair, 2u);
        const WfbHotSet* const s_opt = wfb_hot_set_of_opt(opt_pair, 2u);
        const WfbHotSet* const s_sh = wfb_hot_set_of_opt(sh_pair, 2u);
        const WfbHotSet* const s_mix = wfb_hot_set_of_opt(mix_pair, 2u);
        ok = ok && s_cc == &wfb_hot_optimizer && s_opt == &wfb_hot_optimizer &&
             s_sh == &wfb_hot_optimizer_shared_body && s_mix == &wfb_hot_optimizer;
        static const struct { const char* const* p; const WfbHotSet* s; int rc; } opt_cases[4] = {
            { NULL, &wfb_hot_optimizer, 1 },
            { NULL, &wfb_hot_optimizer, 0 },
            { NULL, &wfb_hot_optimizer_shared_body, 0 },
            { NULL, &wfb_hot_optimizer, 1 },
        };
        const char* const* opt_pairs[4] = { cc_pair, opt_pair, sh_pair, mix_pair };
        for (uint32_t c = 0u; ok && c < 4u; c += 1u)
        {
            fflush(NULL);
            const pid_t child = fork();
            if (child == 0)
            {
                (void)wfb_silence_stderr();
                (void)dup2(2, 1);
                const int found = wfb_check_placements_cmd(opt_pairs[c], 2u, opt_cases[c].s, 0u);
                fflush(NULL);
                _exit(found);
            }
            int status = 0;
            ok = child > 0 && waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == opt_cases[c].rc;
        }
    }
    if (sh_made)
    {
        (void)unlink(sh_paths[0]);
        (void)unlink(sh_paths[1]);
    }
    for (uint32_t i = 0u; i < named; i += 1u)
    {
        (void)unlink(paths[i]);
    }"""
        assert bc.count(old_st_tail) == 1
        bc = bc.replace(old_st_tail, new_st_tail, 1)

        # CLI --check-placements explicit hot-set selector flags (--optimizer-10 / --optimizer-shared-body-9)
        old_cli = """            if (check_idx < argc && strcmp(argv[check_idx], "--linker") == 0)
            {
                check_set = &wfb_hot_linker;
                check_idx += 1;
            }"""
        new_cli = """            if (check_idx < argc && strcmp(argv[check_idx], "--linker") == 0)
            {
                check_set = &wfb_hot_linker;
                check_idx += 1;
            }
            else if (check_idx < argc && strcmp(argv[check_idx], "--optimizer-10") == 0)
            {
                check_set = &wfb_hot_optimizer;
                check_idx += 1;
            }
            else if (check_idx < argc && strcmp(argv[check_idx], "--optimizer-shared-body-9") == 0)
            {
                check_set = &wfb_hot_optimizer_shared_body;
                check_idx += 1;
            }"""
        assert bc.count(old_cli) == 1
        bc = bc.replace(old_cli, new_cli, 1)

        old_cli_exec = """            else if (check_placements)
            {
                result = wfb_check_placements_cmd((const char* const*)(argv + check_idx), (uint32_t)(argc - check_idx), check_set != NULL ? check_set : wfb_hot_set_of((const char* const*)(argv + check_idx), (uint32_t)(argc - check_idx)), check_line_places);
            }"""
        new_cli_exec = """            else if (check_placements)
            {
                const char* const* const p_args = (const char* const*)(argv + check_idx);
                const uint32_t p_cnt = (uint32_t)(argc - check_idx);
                const WfbHotSet* const p_set = check_set != NULL ? check_set : wfb_hot_set_of(p_args, p_cnt);
                if (check_set == &wfb_hot_optimizer || check_set == &wfb_hot_optimizer_shared_body)
                {
                    const WfbHotSet* const detected = wfb_hot_set_of_opt(p_args, p_cnt);
                    if (detected != check_set)
                    {
                        fprintf(stderr, "wf_bench: --check-placements: required %s (%u syms), but binaries match %s (%u syms)\\n",
                                check_set == &wfb_hot_optimizer_shared_body ? "--optimizer-shared-body-9" : "--optimizer-10",
                                wfb_hot_count(check_set),
                                detected == &wfb_hot_optimizer_shared_body ? "optimizer-shared-body-9" : "optimizer-10",
                                wfb_hot_count(detected));
                        result = 1;
                    }
                    else
                    {
                        result = wfb_check_placements_cmd(p_args, p_cnt, p_set, check_line_places);
                    }
                }
                else
                {
                    result = wfb_check_placements_cmd(p_args, p_cnt, p_set, check_line_places);
                }
            }"""
        assert bc.count(old_cli_exec) == 1
        bc = bc.replace(old_cli_exec, new_cli_exec, 1)
        open(bc_path, "w", encoding="utf-8").write(bc)

        # 5. Edit bench_sweep.c
        bs_path = os.path.join(work, "src/buster/tools/dev/bench_sweep.c")
        bs = open(bs_path, encoding="utf-8").read()

        old_wfs_sel = """    const WfbHotSet* const base_hot = sides[0].driver == WFS_DRIVER_CC ? wfb_hot_set_of(side_bins[0], BUSTER_WFS_PADS) : wfs_side_hot(&sides[0]);
    const WfbHotSet* const head_hot = sides[1].driver == WFS_DRIVER_CC ? wfb_hot_set_of(side_bins[1], BUSTER_WFS_PADS) : wfs_side_hot(&sides[1]);"""
        new_wfs_sel = """    const WfbHotSet* const base_hot = sides[0].driver == WFS_DRIVER_OPT ? wfs_opt_hot_set("base", "BUSTER_SWEEP_BASE_HOT_SET", side_bins[0], BUSTER_WFS_PADS)
                                    : sides[0].driver == WFS_DRIVER_CC  ? wfb_hot_set_of(side_bins[0], BUSTER_WFS_PADS)
                                                                        : wfs_side_hot(&sides[0]);
    const WfbHotSet* const head_hot = sides[1].driver == WFS_DRIVER_OPT ? wfs_opt_hot_set("head", "BUSTER_SWEEP_HEAD_HOT_SET", side_bins[1], BUSTER_WFS_PADS)
                                    : sides[1].driver == WFS_DRIVER_CC  ? wfb_hot_set_of(side_bins[1], BUSTER_WFS_PADS)
                                                                        : wfs_side_hot(&sides[1]);"""
        assert bs.count(old_wfs_sel) == 1
        bs = bs.replace(old_wfs_sel, new_wfs_sel, 1)

        old_wfs_places = "static void wfs_report_common_shifts("
        new_wfs_helper = """// Strict hot-set selection for a known WFS_DRIVER_OPT side. Never falls back to wfb_hot_driver.
// When ENV_NAME (BUSTER_SWEEP_BASE_HOT_SET / BUSTER_SWEEP_HEAD_HOT_SET) is set to "optimizer-10" or
// "optimizer-shared-body-9", requires the exact detected optimizer set to match (failing closed even if
// another list happens to be valid, e.g. D0 cannot match optimizer-shared-body-9 via its 35B wrapper).
static const WfbHotSet* wfs_opt_hot_set(const char* side_name, const char* env_name, const char* const* bins, uint32_t count)
{
    const WfbHotSet* const detected = wfb_hot_set_of_opt(bins, count);
    const char* const want = getenv(env_name);
    if (want != NULL && want[0] != '\\0')
    {
        const WfbHotSet* expected = NULL;
        if (strcmp(want, "optimizer-10") == 0)
        {
            expected = &wfb_hot_optimizer;
        }
        else if (strcmp(want, "optimizer-shared-body-9") == 0)
        {
            expected = &wfb_hot_optimizer_shared_body;
        }
        else
        {
            wfb_corpora_die("%s: %s must be 'optimizer-10' or 'optimizer-shared-body-9', not '%s'", side_name, env_name, want);
        }
        if (detected != expected)
        {
            wfb_corpora_die("%s: %s requires %s (%u syms), but binaries match %s (%u syms)",
                            side_name, env_name, want, wfb_hot_count(expected),
                            detected == &wfb_hot_optimizer_shared_body ? "optimizer-shared-body-9" : "optimizer-10",
                            wfb_hot_count(detected));
        }
    }
    return detected;
}

static void wfs_report_common_shifts("""
        assert bs.count(old_wfs_places) == 1
        bs = bs.replace(old_wfs_places, new_wfs_helper, 1)
        open(bs_path, "w", encoding="utf-8").write(bs)

        # 6. Verify single_return and git diff --check
        sr = subprocess.run(
            [args.single_return, "check"],
            input=f"{hf_path}\0{bc_path}\0{bs_path}\0".encode(),
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        )
        assert sr.returncode == 0, sr.stdout.decode() + sr.stderr.decode()
        print(sr.stdout.decode().strip())

        run(["git", "add", "src/buster"], cwd=work)
        d_tree = run(["git", "write-tree"], cwd=work).stdout.strip()

        full_patch = os.path.join(args.trial_d, "patches/wf_bench_trial_d_v2_glue.patch")
        from_a_patch = os.path.join(args.trial_d, "patches/wf_bench_trial_d_v2_from_a.patch")
        open(full_patch, "w", encoding="utf-8").write(run(["git", "diff", base_tree, d_tree], cwd=work).stdout)
        open(from_a_patch, "w", encoding="utf-8").write(run(["git", "diff", a_tree, d_tree], cwd=work).stdout)
        run(["git", "diff", "--check", base_tree, d_tree], cwd=work)
        run(["git", "diff", "--check", a_tree, d_tree], cwd=work)

        # 7. Compile wf_bench_trial_d_v2 cleanly with pinned Clang 23.1.4
        out_bin = os.path.join(args.trial_d, "tools/wf_bench_trial_d_v2")
        run([
            args.clang, "-O2", "-Wall", "-Wextra", "-Werror",
            f"-I{work}/src", os.path.join(work, "src/buster/tools/dev/bench.c"),
            "-o", out_bin, "-lm",
        ])
        print(f"Built {out_bin} cleanly; exported {full_patch} and {from_a_patch}")
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
