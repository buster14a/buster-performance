#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Parameterized mandatory non-timed preflight/postflight verifier & fault suite for Trial C minimal timed launcher.

Runs OUTSIDE wf_bench and OUTSIDE perf stat (supports both minipc and benchpress with zero hardcoded paths):
  1. Verifies pinned immutable ctest220 list SHA-256, 220 unique sorted absolute .c files, full 220-file
     content+order SHA-256 (c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948), and tiny_int_x.c SHA-256.
  2. Verifies every Series C arm binary SHA-256 and prefix against the independent signed arm registry.
  3. Compiles all 220 ctest220 files (unbatched, 1 process per file, `-w -c`, NO `-O`) and tiny_int_x.c (`-c`, NO `-O`)
     with SOURCE_DATE_EPOCH=1700000000 across all 6 arms, checking:
     - exit 0, regular ELF64 ET_REL EM_X86_64 object, st_size >= 64, empty stdout & stderr,
     - exact byte-for-byte SHA-256 match across all 6 arms on EVERY single unit (220/220 + 1/1),
     - real summed object bytes (never 0) and aggregate SHA-256 written to separate phase-specific TSV & log.
  4. Verifies representative `--keep-last` launcher output (valid ELF64 object) and optionally runs full 14-fault
     + strace + RUSAGE_SELF/RUSAGE_CHILDREN launcher verification suite.
"""
import argparse
import hashlib
import os
import shutil
import stat
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

EXPECT_INPUTS_SHA = "c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948"
EXPECT_TINY_SHA = "7c725f30854a46033dd94f728ac6b08caf10845993cd3ed48e40079cdb0a76a6"


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        while True:
            b = f.read(65536)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def load_registry(path: Path) -> dict[str, tuple[str, str, str]]:
    reg = {}
    for raw in path.read_text(encoding="utf-8").splitlines():
        ln = raw.strip()
        if not ln or ln.startswith("#"):
            continue
        cols = ln.split("\t")
        assert len(cols) == 4, f"bad registry line: {ln}"
        reg[cols[0]] = (cols[1], cols[2], cols[3])
    assert reg, "empty arm registry"
    return reg


def is_valid_elf64_rel_x86_64(p: Path) -> tuple[bool, str]:
    st = os.lstat(p)
    if not stat.S_ISREG(st.st_mode):
        return False, "not_regular"
    if st.st_size < 64:
        return False, f"too_small({st.st_size})"
    data = p.read_bytes()[:20]
    if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
        return False, "bad_elf_ident"
    e_type, e_machine = struct.unpack("<HH", data[16:20])
    if e_type != 1 or e_machine != 62:
        return False, f"bad_elf_type_machine({e_type},{e_machine})"
    return True, f"ok({st.st_size})"


def verify_inputs(list_path: Path, tiny_path: Path, expect_list_sha: str | None) -> tuple[list[Path], str]:
    list_sha = sha256_file(list_path)
    if expect_list_sha:
        assert list_sha == expect_list_sha, f"list sha mismatch: {list_sha} != {expect_list_sha}"
    lines = [ln.strip() for ln in list_path.read_text(encoding="utf-8").splitlines() if ln.strip()]
    assert len(lines) == 220, f"expected 220 lines, got {len(lines)}"
    assert len(set(lines)) == 220, "duplicate full paths"
    assert len({os.path.basename(x) for x in lines}) == 220, "duplicate basenames"
    assert lines == sorted(lines), "list not sorted"
    h = hashlib.sha256()
    paths = []
    for ln in lines:
        p = Path(ln)
        assert p.is_absolute() and ln.endswith(".c") and p.is_file() and p.stat().st_size > 0, f"invalid input {ln}"
        raw = p.read_bytes()
        h.update(f"{p.name}\t{len(raw)}\n".encode())
        h.update(raw)
        paths.append(p)
    inputs_sha = h.hexdigest()
    assert inputs_sha == EXPECT_INPUTS_SHA, f"inputs content+order sha mismatch: {inputs_sha} != {EXPECT_INPUTS_SHA}"
    tiny_sha = sha256_file(tiny_path)
    assert tiny_sha == EXPECT_TINY_SHA, f"tiny sha mismatch: {tiny_sha} != {EXPECT_TINY_SHA}"
    return paths, list_sha


def run_compile_checks(
    phase: str,
    arms: list[tuple[str, Path, str]],
    reg: dict[str, tuple[str, str, str]],
    paths: list[Path],
    list_path: Path,
    list_sha: str,
    tiny_path: Path,
    launcher: Path,
    out_log: list[str],
    out_tsv: Path,
) -> None:
    env = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "SOURCE_DATE_EPOCH": "1700000000"}
    out_log.append(f"## 1. Mandatory Non-Timed {phase.upper()}: Series C 6 Arms x (220 ctest220 + tiny_int_x.c)")
    out_log.append(f"list_path={list_path} list_sha256={list_sha}")
    out_log.append(f"inputs_count=220 inputs_content_sha256={EXPECT_INPUTS_SHA}")
    out_log.append(f"tiny_path={tiny_path} tiny_sha256={EXPECT_TINY_SHA}")

    arm_bin_shas = {}
    for name, bpath, pfx in arms:
        assert name in reg, f"arm '{name}' missing from independent registry"
        exp_pfx, exp_bsha, _ = reg[name]
        assert pfx == exp_pfx, f"arm '{name}' prefix {pfx} != registry {exp_pfx}"
        assert bpath.is_file(), f"missing binary {bpath}"
        bsha = sha256_file(bpath)
        assert bsha == exp_bsha, f"arm '{name}' binary SHA mismatch vs registry: got={bsha} expected={exp_bsha}"
        arm_bin_shas[name] = bsha
        out_log.append(f"arm={name:12s} prefix={pfx} bin_sha256={bsha} path={bpath}")
    assert arm_bin_shas["C2_dup"] == arm_bin_shas["C2v2"]
    assert len({arm_bin_shas[n] for n, _, _ in arms if n != "C2_dup"}) == 5, "distinct arms collided!"

    ref_objs: dict[str, tuple[str, int]] = {}
    rows = ["arm\tprefix\tbin_sha256\tctest220_ok\tctest220_sum_obj_bytes\tctest220_agg_obj_sha256\ttiny_ok\ttiny_obj_sha256\ttiny_bytes\tstderr_bytes"]
    with tempfile.TemporaryDirectory(prefix=f"wf_c_{phase}_") as td:
        td_p = Path(td)
        for name, bpath, pfx in arms:
            agg = hashlib.sha256()
            stderr_total = 0
            ok_cnt = 0
            sum_obj_bytes = 0
            for idx, src in enumerate(paths):
                obj = td_p / f"{name}_{idx:03d}.o"
                if obj.exists():
                    obj.unlink()
                cmd = [str(bpath)] + (["cc"] if pfx == "cc" else []) + ["-w", "-c", str(src), "-o", str(obj)]
                proc = subprocess.run(cmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
                stderr_total += len(proc.stderr)
                assert proc.returncode == 0, f"{name} failed on {src}: rc={proc.returncode} err={proc.stderr!r}"
                assert proc.stderr == b"" and proc.stdout == b"", f"{name} non-empty output on {src}"
                elf_ok, reason = is_valid_elf64_rel_x86_64(obj)
                assert elf_ok, f"{name} bad ELF on {src}: {reason}"
                osha = sha256_file(obj)
                osz = obj.stat().st_size
                sum_obj_bytes += osz
                agg.update(f"{src.name}\t{osz}\t{osha}\n".encode())
                if src.name not in ref_objs:
                    ref_objs[src.name] = (osha, osz)
                else:
                    assert ref_objs[src.name] == (osha, osz), f"{name} mismatch on {src.name}: {(osha, osz)} != {ref_objs[src.name]}"
                obj.unlink()
                ok_cnt += 1
            agg_hex = agg.hexdigest()

            # tiny_int_x.c (exact command: <bin> [cc] -c <tiny> -o <obj>, NO -O)
            tobj = td_p / f"{name}_tiny.o"
            tcmd = [str(bpath)] + (["cc"] if pfx == "cc" else []) + ["-c", str(tiny_path), "-o", str(tobj)]
            tproc = subprocess.run(tcmd, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            assert tproc.returncode == 0 and tproc.stderr == b"" and tproc.stdout == b""
            elf_ok, reason = is_valid_elf64_rel_x86_64(tobj)
            assert elf_ok, f"{name} tiny bad ELF: {reason}"
            tsha = sha256_file(tobj)
            tsz = tobj.stat().st_size
            if "__TINY__" not in ref_objs:
                ref_objs["__TINY__"] = (tsha, tsz)
            else:
                assert ref_objs["__TINY__"] == (tsha, tsz), f"{name} tiny mismatch: {(tsha, tsz)} != {ref_objs['__TINY__']}"
            tobj.unlink()
            rows.append(f"{name}\t{pfx}\t{arm_bin_shas[name]}\t{ok_cnt}/220\t{sum_obj_bytes}\t{agg_hex}\t1/1\t{tsha}\t{tsz}\t{stderr_total}")
            out_log.append(f"  [PASS] {name:12s}: ctest220={ok_cnt}/220 sum_bytes={sum_obj_bytes} agg_obj_sha256={agg_hex} | tiny=1/1 obj_sha256={tsha} ({tsz} B) stderr=0B")

        # Representative --keep-last check on A6_fresh & C2v2 matching exact 220th object SHA!
        last_name = paths[-1].name
        exp_last_sha, exp_last_sz = ref_objs[last_name]
        for arm_name, bpath, pfx in arms:
            if arm_name not in ("A6_fresh", "C2v2"):
                continue
            kl_obj = td_p / f"kl_{arm_name}.o"
            p_kl = subprocess.run(
                [str(launcher), "--bin", str(bpath), "--list", str(list_path),
                 "--expect-list-sha256", list_sha, "--out", str(kl_obj),
                 "--prefix", pfx, "--expect-count", "220", "--keep-last", "--verify", "--report-rusage"],
                env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            )
            assert p_kl.returncode == 0, f"--keep-last failed on {arm_name}: {p_kl.stderr}"
            elf_ok, reason = is_valid_elf64_rel_x86_64(kl_obj)
            assert elf_ok and kl_obj.stat().st_size == exp_last_sz and sha256_file(kl_obj) == exp_last_sha
            ru_ln = [ln for ln in p_kl.stderr.splitlines() if ln.startswith("RUSAGE ")][0]
            out_log.append(f"  [PASS] --keep-last {arm_name:10s}: final_unit={last_name} exact_sha={exp_last_sha[:16]}... ({exp_last_sz} B, {reason}) | {ru_ln}")
            kl_obj.unlink()

    out_tsv.parent.mkdir(parents=True, exist_ok=True)
    out_tsv.write_text("\n".join(rows) + "\n", encoding="utf-8")


def run_launcher_fault_suite(arms: list[tuple[str, Path, str]], launcher: Path, list_path: Path, list_sha: str, out_log: list[str]) -> None:
    out_log.append("")
    out_log.append("## 2. Minimal Timed Launcher (`wf_c_launch_timed`) Fault Suite, Copy-Dir Parity, Strace & RUSAGE Accounting")
    env = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "SOURCE_DATE_EPOCH": "1700000000"}
    by_name = {n: p for n, p, _ in arms}
    bin_a6 = by_name["A6_fresh"]
    bin_c2 = by_name["C2v2"]

    with tempfile.TemporaryDirectory(prefix="wf_c_launch_faults_") as td:
        td_p = Path(td)
        obj_p = td_p / "out.o"

        def run_case(label: str, argv: list[str], expect_rc_nonzero: bool, env_override=None):
            e = dict(env)
            if env_override:
                e.update(env_override)
            p = subprocess.run(argv, env=e, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            ok = (p.returncode != 0) if expect_rc_nonzero else (p.returncode == 0)
            msg = p.stderr.strip().replace("\n", " | ")
            out_log.append(f"  [{'PASS' if ok else 'FAIL'}] {label}: rc={p.returncode} (expect {'!=0' if expect_rc_nonzero else '0'}) | {msg[:240]}")
            assert ok, f"Fault/control case failed: {label}: rc={p.returncode} stderr={p.stderr}"
            return p

        run_case("F1_wrong_list_sha256",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(list_path), "--expect-list-sha256", "0" * 64, "--out", str(obj_p), "--prefix", "no"], True)

        orig_lines = list_path.read_text(encoding="utf-8").splitlines()
        dup_lines = list(orig_lines); dup_lines[-1] = dup_lines[0]
        dup_list = td_p / "dup.list"; dup_list.write_text("\n".join(dup_lines) + "\n")
        run_case("F2_duplicate_unit_matching_sha",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(dup_list), "--expect-list-sha256", sha256_file(dup_list), "--out", str(obj_p), "--prefix", "no"], True)

        swap_lines = list(orig_lines); swap_lines[0], swap_lines[1] = swap_lines[1], swap_lines[0]
        swap_list = td_p / "swap.list"; swap_list.write_text("\n".join(swap_lines) + "\n")
        run_case("F3_unsorted_list_matching_sha",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(swap_list), "--expect-list-sha256", sha256_file(swap_list), "--out", str(obj_p), "--prefix", "no"], True)

        bad_sfx_lines = list(orig_lines); bad_sfx_lines[-1] = bad_sfx_lines[-1][:-2] + ".txt"
        bad_sfx_list = td_p / "badsfx.list"; bad_sfx_list.write_text("\n".join(bad_sfx_lines) + "\n")
        run_case("F4_non_c_suffix_matching_sha",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(bad_sfx_list), "--expect-list-sha256", sha256_file(bad_sfx_list), "--out", str(obj_p), "--prefix", "no"], True)

        cdir = td_p / "copies"; cdir.mkdir()
        shutil.copy2(bin_a6, cdir / "u00")
        bad_link_99 = td_p / "wf_bench-00001234-99"; os.symlink(launcher, bad_link_99)
        run_case("F5a_copy_dir_bad_unit_99",
                 [str(bad_link_99), "--copy-bin-dir", str(cdir), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "no"], True)
        bad_link_name = td_p / "wrongname-00"; os.symlink(launcher, bad_link_name)
        run_case("F5b_copy_dir_bad_argv0_name",
                 [str(bad_link_name), "--copy-bin-dir", str(cdir), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "no"], True)
        missing_u01 = td_p / "wf_bench-00001234-01"; os.symlink(launcher, missing_u01)
        run_case("F5c_copy_dir_missing_u01_no_fallback",
                 [str(missing_u01), "--copy-bin-dir", str(cdir), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "no"], True)

        run_case("F6a_missing_prefix_flag",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p)], True)
        run_case("F6b_invalid_prefix_value",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "ld"], True)
        run_case("F7a_missing_cc_on_C2v2",
                 [str(launcher), "--bin", str(bin_c2), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "no"], True)
        run_case("F7b_spurious_cc_on_A6_fresh",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "cc"], True)

        stale = td_p / "stale.o"; stale.write_bytes(b"stale")
        run_case("F8_preexisting_stale_output",
                 [str(launcher), "--bin", str(bin_a6), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(stale), "--prefix", "no"], True)
        stale.unlink()

        fake_noobj = td_p / "fake_noobj"; fake_noobj.write_text("#!/bin/sh\nexit 0\n"); fake_noobj.chmod(0o755)
        run_case("F9_fake_exit0_no_object",
                 [str(launcher), "--bin", str(fake_noobj), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "no"], True)

        fake_empty = td_p / "fake_empty"
        fake_empty.write_text('#!/bin/sh\nprev=""\nfor a in "$@"; do\n  if [ "$prev" = "-o" ]; then : > "$a"; fi\n  prev="$a"\ndone\nexit 0\n')
        fake_empty.chmod(0o755)
        run_case("F10_fake_exit0_empty_0byte_object",
                 [str(launcher), "--bin", str(fake_empty), "--list", str(list_path), "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "no"], True)
        assert obj_p.exists() and obj_p.stat().st_size == 0
        obj_p.unlink()

        shutil.copy2(bin_c2, cdir / "u01")
        link_u00 = td_p / "wf_bench-00001234-00"; os.symlink(launcher, link_u00)
        p_a6 = run_case("P1_honest_A6_copy_u00_pad_2_40",
                        [str(link_u00), "--copy-bin-dir", str(cdir), "--list", str(list_path), "--expect-list-sha256", list_sha,
                         "--out", str(obj_p), "--prefix", "no", "--pad-ptrs", "2", "--pad-bytes", "40", "--verify", "--report-rusage"],
                        False, env_override={"BUSTER_SWEEP_PAD_0": "zzzzzzzzzzzzzzzzzzzz"})
        p_c2 = run_case("P2_honest_C2v2_copy_u01_pad_1_37",
                        [str(missing_u01), "--copy-bin-dir", str(cdir), "--list", str(list_path), "--expect-list-sha256", list_sha,
                         "--out", str(obj_p), "--prefix", "cc", "--pad-ptrs", "1", "--pad-bytes", "37", "--verify", "--report-rusage"],
                        False, env_override={"BUSTER_SWEEP_PAD_0": "y"})

        def parse_stack(stderr_txt: str):
            for ln in stderr_txt.splitlines():
                if ln.startswith("VERIFY_START "):
                    kv = dict(tok.split("=", 1) for tok in ln.split()[1:])
                    return int(kv["stack_ptrs"]), int(kv["stack_bytes"])
            raise AssertionError(f"missing VERIFY_START in {stderr_txt}")

        sp_a6, sb_a6 = parse_stack(p_a6.stderr)
        sp_c2, sb_c2 = parse_stack(p_c2.stderr)
        assert (sp_a6, sb_a6) == (sp_c2, sb_c2), f"child stack mismatch: {(sp_a6, sb_a6)} != {(sp_c2, sb_c2)}"
        out_log.append(f"  [PASS] Child stack parity (inherited BUSTER_SWEEP_PAD_* stripped): A6_u00=({sp_a6} ptrs, {sb_a6} B) == C2v2_u01=({sp_c2} ptrs, {sb_c2} B)")

        if shutil.which("strace"):
            strace_out = td_p / "strace.log"
            sp = subprocess.run(
                ["strace", "-f", "-e", "trace=execve,openat", "-o", str(strace_out),
                 str(launcher), "--bin", str(bin_c2), "--list", str(list_path),
                 "--expect-list-sha256", list_sha, "--out", str(obj_p), "--prefix", "cc"],
                env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            )
            assert sp.returncode == 0, f"strace run failed: {sp.stderr}"
            st_lines = strace_out.read_text(encoding="utf-8").splitlines()
            root_pid = st_lines[0].split()[0]
            comp_execves = [ln for ln in st_lines if f'execve("{bin_c2}"' in ln and "= 0" in ln]
            launcher_c_opens = [ln for ln in st_lines if ln.startswith(root_pid + " ") and "openat(" in ln and ".c\"" in ln]
            launcher_o_opens = [ln for ln in st_lines if ln.startswith(root_pid + " ") and "openat(" in ln and "out.o\"" in ln]
            assert len(comp_execves) == 220 and len(launcher_c_opens) == 0 and len(launcher_o_opens) == 0
            out_log.append(f"  [PASS] strace isolation proof: compiler_execves={len(comp_execves)}, launcher_c_opens=0, launcher_o_opens=0")


def main() -> int:
    script_dir = Path(__file__).resolve().parent
    cp_default = script_dir.parent
    ev_default = cp_default.parent

    ap = argparse.ArgumentParser(description="Parameterized Trial C preflight/postflight verifier")
    ap.add_argument("--phase", choices=["preflight", "postflight"], default="preflight")
    ap.add_argument("--arm-registry", type=Path, default=cp_default / "manifests/known-arms-registry.tsv")
    ap.add_argument("--launcher", type=Path, default=cp_default / "tools/wf_c_launch_timed")
    ap.add_argument("--list", dest="list_path", type=Path, default=cp_default / "matrices/ctest220-pinned.list")
    ap.add_argument("--expect-list-sha256", default=None)
    ap.add_argument("--tiny", type=Path, default=ev_default / "trial-c/matrices/tiny_int_x.c")
    ap.add_argument("--bins-dir", type=Path, default=None, help="Directory holding staged <arm_name> binaries (e.g. A6_committed, A6_fresh, C0_A4R, C1v2, C2v2)")
    ap.add_argument("--out-tsv", type=Path, default=None)
    ap.add_argument("--out-log", type=Path, default=None)
    ap.add_argument("--skip-fault-suite", action="store_true", help="Skip 14-fault launcher suite (e.g. during postflight)")
    args = ap.parse_args()

    if args.bins_dir is not None:
        bd = args.bins_dir.resolve()
        arms = [
            ("A6_committed", bd / "A6_committed", "no"),
            ("A6_fresh",     bd / "A6_fresh",     "no"),
            ("C0_A4R",       bd / "C0_A4R",       "no"),
            ("C1v2",         bd / "C1v2",         "cc"),
            ("C2v2",         bd / "C2v2",         "cc"),
            ("C2_dup",       bd / "C2v2",         "cc"),
        ]
    else:
        arms = [
            ("A6_committed", ev_default / "trial-a/bins/a6_committed/buster-cc", "no"),
            ("A6_fresh",     ev_default / "trial-a/bins/a6/buster-cc",           "no"),
            ("C0_A4R",       ev_default / "trial-a/bins/a4r/buster-cc",          "no"),
            ("C1v2",         ev_default / "trial-c/bins/c1/buster",              "cc"),
            ("C2v2",         ev_default / "trial-c/bins/c2/buster",              "cc"),
            ("C2_dup",       ev_default / "trial-c/bins/c2/buster",              "cc"),
        ]

    out_tsv = args.out_tsv or (cp_default / f"matrices/series-c-{args.phase}-outputs.tsv")
    out_log_path = args.out_log or (cp_default / f"probes/wf-c-launch-timed-{args.phase}.txt")

    reg = load_registry(args.arm_registry)
    paths, list_sha = verify_inputs(args.list_path, args.tiny, args.expect_list_sha256)
    out_log = [
        f"# Trial C Minimal Timed Launcher & Mandatory Non-Timed {args.phase.upper()} Verification",
        f"# Launcher binary : {args.launcher} (sha256={sha256_file(args.launcher)})",
        f"# Arm registry    : {args.arm_registry} (sha256={sha256_file(args.arm_registry)})",
        "",
    ]
    run_compile_checks(args.phase, arms, reg, paths, args.list_path, list_sha, args.tiny, args.launcher, out_log, out_tsv)
    if not args.skip_fault_suite:
        run_launcher_fault_suite(arms, args.launcher, args.list_path, list_sha, out_log)
    out_log.append("")
    out_log.append(f"OVERALL ({args.phase.upper()}): PASS")
    out_log_path.parent.mkdir(parents=True, exist_ok=True)
    out_log_path.write_text("\n".join(out_log) + "\n", encoding="utf-8")
    print("\n".join(out_log))
    return 0


if __name__ == "__main__":
    sys.exit(main())
