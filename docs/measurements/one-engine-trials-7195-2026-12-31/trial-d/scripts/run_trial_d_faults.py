#!/usr/bin/env python3
"""
Astra's three independent Trial D (#7195) fault probes on isolated throwaway copies ONLY:
  Fault (i)  : Substitute unmodified split-loop D0 as candidate buster-opt (using D0's own addresses);
               verify_single_walk.py MUST reject it for two distinct walkers (both structural & GDB runtime).
  Fault (ii) : Break unbraced nested if/else association on the DIRECT path only in a throwaway copy of D1v2
               (leaving IR untouched); prove direct -O0 divergence/rejection on all 4 (a,b) combinations
               vs D0/clang/D1v2, while unaffected IR -O2 still optimizes & verifies (--opt-list --opt-verify)
               and matches D0/clang.
  Fault (iii): Seed tiny standalone assembly fixtures for the renamed walk `wf_lower_function_body_fast`
               outside `.text.wf_opt_b1`: (a) exact 24576B positive control, (b) plain limit+1 (24577B),
               (c) vzeroupper within limit (160B), and (d) vzeroupper + over-limit (24577B). Prove hard fail
               on (b),(c),(d) in strict gate and hard-fail refusal on (c),(d) in diagnostic companion,
               plus pre/post proof of the invalidated old `strncmp("it has ", 7)` bug.
"""
import argparse
import hashlib
import os
import shutil
import subprocess
import sys

EPOCH = "1700000000"

NESTED_IF_ELSE_C = r"""
#include <stdio.h>

__attribute__((noinline))
int nested_if_else(int a, int b)
{
    int r = 0;
    if (a)
        if (b)
            r = 1;
        else
            r = 2;
    return r;
}

int main(void)
{
    printf("%d %d %d %d\n",
           nested_if_else(0, 0), nested_if_else(0, 1),
           nested_if_else(1, 0), nested_if_else(1, 1));
    return 0;
}
"""


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def run_cmd(cmd, cwd=None, env=None):
    e = dict(os.environ if env is None else env)
    e["SOURCE_DATE_EPOCH"] = EPOCH
    return subprocess.run(cmd, cwd=cwd, env=e, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)


def run_fault_i(td, d0, d1v2):
    out = ["## Fault (i): Substitute Unmodified Split-Loop D0 as Candidate `buster-opt` (Own Addresses)\n"]
    fdir = os.path.join(td, "faults/fault-i")
    os.makedirs(fdir, exist_ok=True)
    cand = os.path.join(fdir, "buster-opt")
    shutil.copy2(d0, cand)
    assert sha256_file(cand) == sha256_file(d0)
    out.append(f"  staged_fault_binary: {cand} (exact copy of unmodified D0, sha256={sha256_file(cand)})")

    # Verify genuine output production at -O0 and -O2 first
    probe_c = os.path.join(fdir, "sanity.c")
    with open(probe_c, "w", encoding="utf-8") as f:
        f.write("int f(int x) { return x > 0 ? x + 1 : x - 1; }\n")
    for lvl in ("-O0", "-O2"):
        o_f = os.path.join(fdir, f"fault_{lvl}.o")
        o_d = os.path.join(fdir, f"d0_{lvl}.o")
        p1 = run_cmd([cand, lvl, "-c", probe_c, "-o", o_f])
        p2 = run_cmd([d0, lvl, "-c", probe_c, "-o", o_d])
        assert p1.returncode == 0 and p2.returncode == 0 and sha256_file(o_f) == sha256_file(o_d)
        out.append(f"  genuine_output_check ({lvl}): rc=0, byte_equal_to_D0=True (sha256={sha256_file(o_f)[:16]})")

    verify_py = os.path.join(td, "tools/verify_single_walk.py")
    cmd_fault = ["python3", verify_py, cand]
    pf = run_cmd(cmd_fault)
    out.append(f"  cmd_fault: {' '.join(cmd_fault)}")
    out.append(f"  fault_exit_code={pf.returncode} (expected 1)")
    for ln in pf.stdout.splitlines():
        out.append(f"    | {ln}")

    ok_fault = (
        pf.returncode == 1
        and "split_walker_present:wf_lower_function_body_base" in pf.stdout
        and "split_walker_present:wf_sink_walk_body" in pf.stdout
        and "thin_wrapper_not_shared_walk:wf_lower_function_body_fast_size=35B" in pf.stdout
        and "runtime_two_distinct_walkers:direct_hit_base_ir_hit_sink" in pf.stdout
    )

    # Honest control (D1v2)
    cmd_honest = ["python3", verify_py, d1v2]
    ph = run_cmd(cmd_honest)
    out.append(f"  cmd_honest_control: {' '.join(cmd_honest)}")
    out.append(f"  honest_exit_code={ph.returncode} (expected 0)")
    for ln in ph.stdout.splitlines():
        out.append(f"    | {ln}")
    ok_honest = ph.returncode == 0 and "VERDICT: PASS" in ph.stdout

    ok = ok_fault and ok_honest
    out.append(f"  => Fault (i) RESULT: {'PASS (split-loop D0 rejected for two distinct walkers; D1v2 passes)' if ok else 'FAIL'}\n")
    return ok, out


def run_fault_ii(td, repo, d0, d1v2, clang_bin, llvm_bin):
    out = ["## Fault (ii): Break Unbraced Nested `if`/`else` on DIRECT Path Only (IR Untouched)\n"]
    fdir = os.path.join(td, "faults/fault-ii")
    if os.path.exists(fdir):
        shutil.rmtree(fdir)
    os.makedirs(os.path.join(fdir, "src"), exist_ok=True)

    # Export clean throwaway source from signed trial-d/d1v2
    p_arc = subprocess.run(
        f"git -C '{repo}' archive trial-d/d1v2 | tar -x -C '{fdir}/src'",
        shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
    )
    assert p_arc.returncode == 0, p_arc.stderr

    # Plant fault ONLY in wf_walk_close_single_direct_warm (allow fast pop before WF_TOK_KW_ELSE on direct path)
    lwb = os.path.join(fdir, "src/src/buster/compiler/lower_walk_body.c")
    orig_txt = open(lwb, encoding="utf-8").read()
    old_cond = (
        "    if (BUSTER_LIKELY((top->kind == 1u || top->kind == 2u) &&\n"
        "                      (top->kind == 2u || kinds[p] != WF_TOK_KW_ELSE) &&\n"
        "                      ((top->undo_mark ^ eng->undo_count) | eng->tag_undo_count) == 0u))"
    )
    new_cond = (
        "    // THROWAWAY FAULT (ii): allow direct-only close-single pop even before pending WF_TOK_KW_ELSE\n"
        "    BUSTER_UNUSED(kinds);\n"
        "    if (BUSTER_LIKELY((top->kind == 1u || top->kind == 2u) &&\n"
        "                      ((top->undo_mark ^ eng->undo_count) | eng->tag_undo_count) == 0u))"
    )
    assert orig_txt.count(old_cond) == 1, "expected exact unique match in wf_walk_close_single_direct_warm"
    fault_txt = orig_txt.replace(old_cond, new_cond, 1)
    with open(lwb, "w", encoding="utf-8") as f:
        f.write(fault_txt)

    # Save exact throwaway fault diff
    orig_ref = os.path.join(fdir, "lower_walk_body.d1v2.c")
    with open(orig_ref, "w", encoding="utf-8") as f:
        f.write(orig_txt)
    p_diff = subprocess.run(["diff", "-u", orig_ref, lwb], stdout=subprocess.PIPE, text=True)
    patch_path = os.path.join(fdir, "direct-dangling-else.patch")
    with open(patch_path, "w", encoding="utf-8") as f:
        f.write(p_diff.stdout)
    os.unlink(orig_ref)
    out.append(f"  fault_patch: {patch_path}")
    for ln in p_diff.stdout.splitlines():
        out.append(f"    | {ln}")

    # Build throwaway fault-ii buster-opt (exact same flags as D1v2 pad 0)
    host_flags = "-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
    df = open(os.path.join(fdir, "src/src/buster/app/drivers.flags"), encoding="utf-8").read().splitlines()
    opt_compile = next(ln[len("buster-opt compile "):] for ln in df if ln.startswith("buster-opt compile "))
    opt_link = next(ln[len("buster-opt link "):] for ln in df if ln.startswith("buster-opt link "))

    fault_bin = os.path.join(fdir, "buster-opt")
    build_cmd = (
        f"set -euo pipefail; export PATH='{llvm_bin}':\"$PATH\"; cd '{fdir}/src'; "
        f"'{clang_bin}' -DWF_PAD_BYTES=0 -c src/buster/tools/dev/pad.c -o '{fdir}/pad0.o'; "
        f"'{clang_bin}' {host_flags} {opt_compile} -DBUSTER_WF_HOT_PAD_BYTES=0 -Isrc -c src/buster/app/opt.c -o '{fdir}/opt.o'; "
        f"'{clang_bin}' '{fdir}/pad0.o' '{fdir}/opt.o' -o '{fault_bin}' {opt_link}; "
        f"rm -f '{fdir}/pad0.o' '{fdir}/opt.o'"
    )
    p_bld = subprocess.run(["bash", "-c", build_cmd], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    assert p_bld.returncode == 0, f"fault-ii build failed: {p_bld.stderr}"
    out.append(f"  fault_binary: {fault_bin} (sha256={sha256_file(fault_bin)})")

    # Write nested_if_else.c fixture covering all 4 (a,b) combinations
    src_c = os.path.join(fdir, "nested_if_else.c")
    with open(src_c, "w", encoding="utf-8") as f:
        f.write(NESTED_IF_ELSE_C)

    results = {}
    for label, comp, lvl, extra in (
        ("clang -O0",    clang_bin, "-O0", []),
        ("clang -O2",    clang_bin, "-O2", []),
        ("D0 -O0",       d0,        "-O0", []),
        ("D0 -O2",       d0,        "-O2", ["--opt-list", "--opt-verify"]),
        ("D1v2 -O0",     d1v2,      "-O0", []),
        ("D1v2 -O2",     d1v2,      "-O2", ["--opt-list", "--opt-verify"]),
        ("fault-ii -O0", fault_bin, "-O0", []),
        ("fault-ii -O2", fault_bin, "-O2", ["--opt-list", "--opt-verify"]),
    ):
        tag = label.replace(" ", "_")
        obj = os.path.join(fdir, f"{tag}.o")
        exe = os.path.join(fdir, f"{tag}.exe")
        cmd = [comp, lvl] + extra + ["-c", src_c, "-o", obj]
        pc = run_cmd(cmd)
        obj_sha = sha256_file(obj) if (pc.returncode == 0 and os.path.isfile(obj)) else "NONE"
        run_rc = None
        run_out = ""
        if pc.returncode == 0 and os.path.isfile(obj):
            pl = run_cmd([clang_bin, "-no-pie", obj, "-o", exe])
            if pl.returncode == 0:
                pr = run_cmd([exe])
                run_rc = pr.returncode
                run_out = pr.stdout.strip()
        opt_line = [ln for ln in (pc.stdout + "\n" + pc.stderr).splitlines() if "nested_if_else" in ln]
        results[label] = {
            "rc": pc.returncode,
            "obj_sha": obj_sha,
            "stderr": pc.stderr.strip(),
            "run_rc": run_rc,
            "run_out": run_out,
            "opt_line": opt_line,
        }
        out.append(
            f"  [{label:12s}] compile_rc={pc.returncode} obj_sha={obj_sha[:16]} "
            f"run_rc={run_rc} run_out={run_out!r} opt_list={opt_line}"
        )
        if pc.returncode != 0 and pc.stderr.strip():
            for ln in pc.stderr.strip().splitlines()[:6]:
                out.append(f"    stderr: {ln}")

    # Assertions proving:
    # 1. All honest runs produce expected C17 "0 0 2 1"
    for h in ("clang -O0", "clang -O2", "D0 -O0", "D0 -O2", "D1v2 -O0", "D1v2 -O2"):
        assert results[h]["rc"] == 0 and results[h]["run_rc"] == 0 and results[h]["run_out"] == "0 0 2 1", (h, results[h])
    assert results["D1v2 -O0"]["obj_sha"] == results["D0 -O0"]["obj_sha"]
    assert results["D1v2 -O2"]["obj_sha"] == results["D0 -O2"]["obj_sha"]
    assert any("nested_if_else optimized verified" in ln for ln in results["D1v2 -O2"]["opt_line"])

    # 2. fault-ii at -O0 MUST diverge (either compile rejection OR obj/runtime mismatch vs "0 0 2 1")
    f0 = results["fault-ii -O0"]
    direct_caught = (f0["rc"] != 0) or (f0["obj_sha"] != results["D0 -O0"]["obj_sha"]) or (f0["run_out"] != "0 0 2 1")
    # 3. fault-ii at -O2 MUST remain unaffected, optimized+verified, byte-equal to D0 -O2, and output "0 0 2 1"
    f2 = results["fault-ii -O2"]
    ir_unaffected = (
        f2["rc"] == 0
        and f2["obj_sha"] == results["D0 -O2"]["obj_sha"]
        and f2["run_rc"] == 0
        and f2["run_out"] == "0 0 2 1"
        and any("nested_if_else optimized verified" in ln for ln in f2["opt_line"])
    )

    # Remove throwaway unpacked source tree (keep patch + probe outputs + binary SHA)
    shutil.rmtree(os.path.join(fdir, "src"), ignore_errors=True)
    ok = direct_caught and ir_unaffected
    out.append(f"  direct_fault_caught={direct_caught} (compile_rc={f0['rc']}, run_out={f0['run_out']!r}, obj_eq_D0={f0['obj_sha']==results['D0 -O0']['obj_sha']})")
    out.append(f"  ir_path_unaffected_and_optimized={ir_unaffected} (compile_rc={f2['rc']}, obj_eq_D0={f2['obj_sha']==results['D0 -O2']['obj_sha']}, run_out={f2['run_out']!r})")
    out.append(f"  => Fault (ii) RESULT: {'PASS' if ok else 'FAIL'}\n")
    return ok, out


def run_fault_iii(td):
    out = ["## Fault (iii): Standalone Tiny Assembly Fixtures for Renamed Walk `wf_lower_function_body_fast` Outside `.text.wf_opt_b1`\n"]
    fdir = os.path.join(td, "faults/fault-iii")
    os.makedirs(fdir, exist_ok=True)

    strict_bin = os.path.join(td, "tools/wf_gates_trial_d_strict")
    diag_bin = os.path.join(td, "tools/wf_gates_trial_d_diag")

    fixtures = [
        (
            "exact_limit_24576_ok",
            """
.section .text.wf_opt_b1,"ax",@progbits
.type wf_sink_walk_expr, @function
wf_sink_walk_expr:
    nop
    .skip wf_sink_walk_expr + 16 - ., 0x90
.size wf_sink_walk_expr, 16
.skip 24544 - 16, 0x90

.section .text.wf_hot_be_walk,"ax",@progbits
.type wf_lower_function_body_fast, @function
wf_lower_function_body_fast:
    nop
    .skip wf_lower_function_body_fast + 32 - ., 0x90
.size wf_lower_function_body_fast, 32
""",
            0,  # strict expect rc
            0,  # diag expect rc (0=pass, 1=pure over-limit diag fail, 2=hard fail)
            "24576 of its 24576 bytes and no vzeroupper PASS",
        ),
        (
            "over_limit_24577_outside_walk",
            """
.section .text.wf_opt_b1,"ax",@progbits
.type wf_sink_walk_expr, @function
wf_sink_walk_expr:
    nop
    .skip wf_sink_walk_expr + 16 - ., 0x90
.size wf_sink_walk_expr, 16
.skip 24544 - 16, 0x90

.section .text.wf_hot_be_walk,"ax",@progbits
.type wf_lower_function_body_fast, @function
wf_lower_function_body_fast:
    nop
    .skip wf_lower_function_body_fast + 33 - ., 0x90
.size wf_lower_function_body_fast, 33
""",
            1,  # strict HARD FAIL
            1,  # diag FAIL (pure over-limit bytes, final exit nonzero)
            "it has 24577 bytes",
        ),
        (
            "vzeroupper_within_limit_outside_walk",
            """
.section .text.wf_opt_b1,"ax",@progbits
.type wf_sink_walk_expr, @function
wf_sink_walk_expr:
    nop
    .skip wf_sink_walk_expr + 16 - ., 0x90
.size wf_sink_walk_expr, 16
.skip 128 - 16, 0x90

.section .text.wf_hot_be_walk,"ax",@progbits
.type wf_lower_function_body_fast, @function
wf_lower_function_body_fast:
    vzeroupper
    .skip wf_lower_function_body_fast + 32 - ., 0x90
.size wf_lower_function_body_fast, 32
""",
            1,  # strict HARD FAIL
            2,  # diag HARD FAIL (refuses continuation!)
            "it has a vzeroupper",
        ),
        (
            "vzeroupper_AND_over_limit_outside_walk",
            """
.section .text.wf_opt_b1,"ax",@progbits
.type wf_sink_walk_expr, @function
wf_sink_walk_expr:
    nop
    .skip wf_sink_walk_expr + 16 - ., 0x90
.size wf_sink_walk_expr, 16
.skip 24544 - 16, 0x90

.section .text.wf_hot_be_walk,"ax",@progbits
.type wf_lower_function_body_fast, @function
wf_lower_function_body_fast:
    vzeroupper
    .skip wf_lower_function_body_fast + 33 - ., 0x90
.size wf_lower_function_body_fast, 33
""",
            1,  # strict HARD FAIL
            2,  # diag HARD FAIL (vzeroupper checked BEFORE size -> refuses continuation!)
            "it has a vzeroupper",
        ),
    ]

    all_ok = True
    for name, asm_src, exp_strict, exp_diag, must_say in fixtures:
        s_path = os.path.join(fdir, f"{name}.s")
        o_path = os.path.join(fdir, f"{name}.o")
        with open(s_path, "w", encoding="utf-8") as f:
            f.write(asm_src.lstrip())
        pa = run_cmd(["as", "--64", "-o", o_path, s_path])
        assert pa.returncode == 0, f"as failed on {name}: {pa.stderr}"

        ps = run_cmd([strict_bin, "--check-b1-hot-obj", o_path])
        pd = run_cmd([diag_bin, "--check-b1-hot-obj", o_path])
        s_txt = (ps.stdout + ps.stderr).strip()
        d_txt = (pd.stdout + pd.stderr).strip()
        ok_item = (
            ps.returncode == exp_strict
            and pd.returncode == exp_diag
            and must_say in s_txt
            and (exp_diag == 0 or (exp_diag == 2 and "HARD FAIL" in d_txt and must_say in d_txt) or (exp_diag == 1 and "OVER-LIMIT" in d_txt and must_say in d_txt))
        )
        all_ok = all_ok and ok_item
        out.append(f"  [{'PASS' if ok_item else 'FAIL'}] fixture={name} (obj={o_path}, sha256={sha256_file(o_path)[:16]}):")
        out.append(f"    strict_cmd: {strict_bin} --check-b1-hot-obj {o_path}")
        out.append(f"    strict_rc={ps.returncode} (expect {exp_strict}) | out: {' / '.join(s_txt.splitlines())}")
        out.append(f"    diag_cmd  : {diag_bin} --check-b1-hot-obj {o_path}")
        out.append(f"    diag_rc={pd.returncode} (expect {exp_diag}) | out: {' / '.join(d_txt.splitlines())}")

    # Pre/post proof: demonstrate why the invalidated old runner `strncmp("it has ", 7)` was broken
    sample_vzu = "it has a vzeroupper\n"
    old_bug_would_accept = sample_vzu.startswith("it has ")
    out.append(f"  pre_fix_bug_proof: invalidated old runner `strncmp(bytes, \"it has \", 7) == 0` on {sample_vzu!r} -> {old_bug_would_accept} (FALSE ACCEPT — invalidated!)")
    out.append(f"  post_fix_proof   : strict rc=1 + diag rc=2 HARD FAIL on both within-limit and over-limit vzeroupper fixtures")
    out.append(f"  => Fault (iii) RESULT: {'PASS' if all_ok else 'FAIL'}\n")
    return all_ok, out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--trial-d", required=True)
    ap.add_argument("--repo", required=True)
    ap.add_argument("--d0", required=True)
    ap.add_argument("--d1v2", required=True)
    ap.add_argument("--clang", required=True)
    ap.add_argument("--llvm-bin", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    lines = ["# Astra's Three Independent Trial D (#7195) Throwaway Fault Probes\n"]
    ok1, out1 = run_fault_i(args.trial_d, args.d0, args.d1v2)
    lines.extend(out1)
    ok2, out2 = run_fault_ii(args.trial_d, args.repo, args.d0, args.d1v2, args.clang, args.llvm_bin)
    lines.extend(out2)
    ok3, out3 = run_fault_iii(args.trial_d)
    lines.extend(out3)

    overall = ok1 and ok2 and ok3
    lines.append(f"=== ALL THREE INDEPENDENT TRIAL D FAULT PROBES: {'PASS' if overall else 'FAIL'} ===")
    with open(args.out, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines))
    sys.exit(0 if overall else 1)


if __name__ == "__main__":
    main()
