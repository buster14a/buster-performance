#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Host-independent benchpress preflight & 12-manifest generator for buster#7195 pad-0 counts.

Runs on benchpress inside ONE short exclusive.sh hold BEFORE any counts:
  1. Verifies every staged pad-0 binary against independent `known-arms-registry.tsv` (exact SHA-256).
  2. Verifies pinned inputs under --inputs-root (sqlite3.c, shell.c, 220 ctest220 files with content+order
     SHA-256 == c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948, and tiny_int_x.c).
  3. Writes benchpress's exact immutable sorted ctest220 list (chmod 0444) and records its list SHA-256.
  4. Runs wf_c_verify_ctest220.py --phase preflight (writing SEPARATE preflight TSV & log) and consumes
     its verified 6-arm 220/220 table with real summed object bytes.
  5. Compiles every arm directly on benchpress (SOURCE_DATE_EPOCH=1700000000) across all 12 series-workloads,
     verifying exact cross-arm byte equality on benchpress itself (reporting whether host glibc headers produce
     identical or distinct object SHAs vs minipc — NEVER assuming minipc SHAs blindly!), and emits all 12
     exact benchpress manifests.
"""
import argparse
import hashlib
import os
import stat
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

EXPECT_CTEST_CONTENT_SHA = "c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948"
EXPECT_TINY_SHA = "7c725f30854a46033dd94f728ac6b08caf10845993cd3ed48e40079cdb0a76a6"
ENV_CLEAN = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "SOURCE_DATE_EPOCH": "1700000000"}

# Recorded minipc object SHAs for explicit cross-host comparison reporting only (NEVER assumed on benchpress!)
MINIPC_REF_OBJS = {
    ("A", "sqlite3", "clean"): "b5298ec59befc1e5",
    ("A", "sqlite3", "real"):  "a65191f2b088ead8",
    ("A", "shell", "clean"):   "79e77a6bd9ab2179",
    ("A", "shell", "real"):    "12f3626091be0cc1",
    ("D-O2", "sqlite3", "all"): "3e1be46848805052",
    ("D-O2", "shell", "all"):   "bf1036eee7813e81",
    ("C-tiny", "tiny", "all"):  "1321aaf3caad1bd1",
}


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
        assert len(cols) == 4
        reg[cols[0]] = (cols[1], cols[2], cols[3])
    return reg


def is_valid_elf64(p: Path) -> bool:
    st = os.lstat(p)
    if not stat.S_ISREG(st.st_mode) or st.st_size < 64:
        return False
    d = p.read_bytes()[:20]
    if d[:4] != b"\x7fELF" or d[4] != 2 or d[5] != 1:
        return False
    et, em = struct.unpack("<HH", d[16:20])
    return et == 1 and em == 62


def compile_single(bin_path: Path, prefix: str, args: list[str], out_obj: Path) -> tuple[str, int]:
    if out_obj.exists():
        out_obj.unlink()
    cmd = [str(bin_path)] + (["cc"] if prefix == "cc" else []) + args + ["-o", str(out_obj)]
    p = subprocess.run(cmd, env=ENV_CLEAN, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    assert p.returncode == 0, f"compile failed: {cmd} rc={p.returncode} err={p.stderr!r}"
    assert p.stdout == b"" and p.stderr == b"", f"unexpected output: {cmd}"
    assert is_valid_elf64(out_obj), f"invalid ELF64 output from {cmd}"
    return sha256_file(out_obj), out_obj.stat().st_size


def main() -> int:
    ap = argparse.ArgumentParser(description="Benchpress preflight & 12-manifest generator")
    ap.add_argument("--stage-dir", type=Path, required=True, help="Owned benchpress staging root (e.g. ~/buster-fast-bench/7195-neon)")
    ap.add_argument("--inputs-root", type=Path, required=True, help="Verified benchpress wavefront inputs root")
    ap.add_argument("--run-dir", type=Path, required=True, help="Unique run output directory for preflight logs/TSVs")
    args = ap.parse_args()

    stage = args.stage_dir.resolve()
    inputs = args.inputs_root.resolve()
    run_dir = args.run_dir.resolve()
    bins_dir = stage / "bins"
    tools_dir = stage / "tools"
    man_dir = stage / "manifests"
    reg_path = man_dir / "known-arms-registry.tsv"
    launcher = tools_dir / "wf_c_launch_timed"
    ctest_ver = tools_dir / "wf_c_verify_ctest220.py"
    tiny_c = stage / "inputs/tiny_int_x.c"

    sqlite_dir = inputs / "corpus/sqlite"
    sqlite3_c = sqlite_dir / "sqlite3.c"
    shell_c = sqlite_dir / "shell.c"
    ctest_dir = inputs / "c-testsuite/tests/single-exec"
    assert sqlite3_c.is_file() and shell_c.is_file() and ctest_dir.is_dir() and tiny_c.is_file()

    reg = load_registry(reg_path)
    # Map logical arm names to staged binary filenames in bins_dir (duplicates point to their exact canonical binary)
    arm_file = {
        "A1": "A1", "A1b": "A1b", "A2": "A2", "A2b": "A2b", "A3": "A3", "A4": "A4", "A4R": "A4R",
        "A5": "A5", "A6": "A6", "A6_committed": "A6_committed", "A6_dup": "A6",
        "B0": "A6_committed", "B1": "B1", "B2p": "B2p", "B3p": "B3p", "B2": "B2", "B3": "B3", "B4": "B4", "B0_dup": "A6_committed",
        "A6_fresh": "A6", "C0_A4R": "A4R", "C1v2": "C1v2", "C2v2": "C2v2", "C2_dup": "C2v2",
        "D0": "A1", "D1v2": "D1v2", "D0_dup": "A1",
    }
    arm_paths: dict[str, Path] = {}
    arm_shas: dict[str, str] = {}
    for aname, fname in arm_file.items():
        bp = bins_dir / fname
        assert bp.is_file(), f"missing staged binary {bp}"
        exp_pfx, exp_sha, _ = reg[aname]
        got = sha256_file(bp)
        assert got == exp_sha, f"arm '{aname}' SHA mismatch vs registry: got={got} expected={exp_sha}"
        arm_paths[aname] = bp
        arm_shas[aname] = got

    # Build immutable sorted ctest220 pinned list for benchpress's exact inputs path & verify content+order SHA!
    cfiles = sorted(ctest_dir.glob("*.c"), key=lambda p: p.name)
    assert len(cfiles) == 220, f"expected 220 ctest files in {ctest_dir}, found {len(cfiles)}"
    h_in = hashlib.sha256()
    for cf in cfiles:
        raw = cf.read_bytes()
        h_in.update(f"{cf.name}\t{len(raw)}\n".encode())
        h_in.update(raw)
    assert h_in.hexdigest() == EXPECT_CTEST_CONTENT_SHA, f"benchpress ctest220 content SHA mismatch: {h_in.hexdigest()}"
    assert sha256_file(tiny_c) == EXPECT_TINY_SHA

    list_path = man_dir / "ctest220-benchpress-pinned.list"
    if list_path.exists():
        os.chmod(list_path, 0o644)
    list_path.write_text("\n".join(str(p.resolve()) for p in cfiles) + "\n", encoding="utf-8")
    os.chmod(list_path, 0o444)
    list_sha = sha256_file(list_path)
    launcher_sha = sha256_file(launcher)
    sqlite3_sha = sha256_file(sqlite3_c)
    shell_sha = sha256_file(shell_c)
    tiny_sha = sha256_file(tiny_c)

    # Create alias symlinks/paths expected by wf_c_verify_ctest220.py --bins-dir
    c_bins_dir = stage / "bins_c"
    c_bins_dir.mkdir(exist_ok=True)
    for cname, target_name in [("A6_committed", "A6_committed"), ("A6_fresh", "A6"), ("C0_A4R", "A4R"), ("C1v2", "C1v2"), ("C2v2", "C2v2")]:
        link = c_bins_dir / cname
        if link.is_symlink() or link.exists():
            link.unlink()
        os.symlink(bins_dir / target_name, link)

    # Run mandatory Series C preflight into SEPARATE preflight TSV & log!
    pref_dir = run_dir / "preflight"
    pref_dir.mkdir(parents=True, exist_ok=True)
    c_pre_tsv = pref_dir / "series-c-preflight.tsv"
    c_pre_log = pref_dir / "series-c-preflight.log"
    c_res = subprocess.run([
        sys.executable, str(ctest_ver),
        "--phase", "preflight",
        "--arm-registry", str(reg_path),
        "--launcher", str(launcher),
        "--list", str(list_path),
        "--expect-list-sha256", list_sha,
        "--tiny", str(tiny_c),
        "--bins-dir", str(c_bins_dir),
        "--out-tsv", str(c_pre_tsv),
        "--out-log", str(c_pre_log),
        "--skip-fault-suite",
    ], capture_output=True, text=True)
    assert c_res.returncode == 0, f"benchpress Series C preflight failed:\n{c_res.stdout}\n{c_res.stderr}"

    # Read verified Series C preflight TSV
    c_lines = c_pre_tsv.read_text(encoding="utf-8").splitlines()
    assert len(c_lines) == 7
    c_aggs = {ln.split("\t")[5] for ln in c_lines[1:]}
    c_sums = {int(ln.split("\t")[4]) for ln in c_lines[1:]}
    assert len(c_aggs) == 1 and len(c_sums) == 1
    ctest_agg_sha = next(iter(c_aggs))
    ctest_sum_bytes = next(iter(c_sums))

    sqlite3_o0_sweep = ["-O0", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sqlite_dir}", str(sqlite3_c)]
    sqlite3_o0_plain = ["-O0", "-w", "-c", f"-I{sqlite_dir}", str(sqlite3_c)]
    shell_o0_sweep   = ["-O0", "-w", "-c", f"-I{sqlite_dir}", str(shell_c)]
    sqlite3_o2_sweep = ["-O2", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sqlite_dir}", str(sqlite3_c)]
    shell_o2_sweep   = ["-O2", "-w", "-c", f"-I{sqlite_dir}", str(shell_c)]
    tiny_args        = ["-c", str(tiny_c)]

    a_arms = [(n, "no") for n in ["A1", "A1b", "A2", "A2b", "A3", "A4", "A4R", "A5", "A6", "A6_committed", "A6_dup"]]
    b_arms = [(n, "no") for n in ["B0", "B1", "B2p", "B3p", "B2", "B3", "B4", "B0_dup"]]
    c_arms = [("A6_committed", "no"), ("A6_fresh", "no"), ("C0_A4R", "no"), ("C1v2", "cc"), ("C2v2", "cc"), ("C2_dup", "cc")]
    d_arms = [("D0", "no"), ("D1v2", "no"), ("D0_dup", "no")]

    specs = [
        ("A", "sqlite3", "existing", 4, str(sqlite3_c), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_sweep, a_arms),
        ("A", "shell",   "existing", 4, str(shell_c),   shell_sha,   "none", "none", "none", "none", shell_o0_sweep,   a_arms),
        ("B", "sqlite3", "existing", 4, str(sqlite3_c), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_sweep, b_arms),
        ("B", "shell",   "existing", 4, str(shell_c),   shell_sha,   "none", "none", "none", "none", shell_o0_sweep,   b_arms),
        ("C-tiny", "tiny", "new", 4, str(tiny_c), tiny_sha, "none", "none", "none", "none", tiny_args, c_arms),
        ("C-ctest220", "ctest220", "new", 4, str(list_path), list_sha, str(launcher), launcher_sha, str(list_path), list_sha, ["--expect-count", "220"], c_arms),
        ("D-O0", "sqlite3", "existing", 8, str(sqlite3_c), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_sweep, d_arms),
        ("D-O0", "shell",   "existing", 8, str(shell_c),   shell_sha,   "none", "none", "none", "none", shell_o0_sweep,   d_arms),
        ("D-O2", "sqlite3", "existing", 8, str(sqlite3_c), sqlite3_sha, "none", "none", "none", "none", sqlite3_o2_sweep, d_arms),
        ("D-O2", "shell",   "existing", 8, str(shell_c),   shell_sha,   "none", "none", "none", "none", shell_o2_sweep,   d_arms),
        ("A-supp-plain", "sqlite3-plain", "existing", 4, str(sqlite3_c), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_plain, a_arms),
        ("B-supp-plain", "sqlite3-plain", "existing", 4, str(sqlite3_c), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_plain, b_arms),
    ]

    log_lines = [
        "# Benchpress Independent Preflight Verification & 12-Manifest Generation",
        f"# stage_dir={stage} inputs_root={inputs}",
        f"# sqlite3.c={sqlite3_sha} shell.c={shell_sha} tiny_int_x.c={tiny_sha}",
        f"# ctest220_content_sha256={EXPECT_CTEST_CONTENT_SHA} benchpress_list_sha256={list_sha}",
        f"# Series C preflight TSV ({c_pre_tsv}): 6/6 arms 220/220 exact, sum_bytes={ctest_sum_bytes}, agg_sha256={ctest_agg_sha}",
        "",
    ]
    tsv_rows = ["series\tworkload\tarm\tprefix\tbin_sha256\tobj_sha256\tobj_bytes\tequality_status"]

    with tempfile.TemporaryDirectory(prefix="bp_preflight_") as td:
        td_p = Path(td)
        for series, wl, out_state, cycles, spath, ssha, lbin, lbin_sha, lpath, lsha, args_list, arm_specs in specs:
            arm_objs = {}
            arm_sizes = {}
            for aname, pfx in arm_specs:
                if lbin == "none":
                    osha, osz = compile_single(arm_paths[aname], pfx, args_list, td_p / f"{series}_{wl}_{aname}.o")
                else:
                    osha, osz = "none", ctest_sum_bytes
                arm_objs[aname] = osha
                arm_sizes[aname] = osz

            if series in ("A", "A-supp-plain"):
                assert arm_objs["A1"] == arm_objs["A2"] and arm_objs["A1"] != arm_objs["A6"]
                for n in ["A1b", "A2b", "A3", "A4", "A4R", "A5", "A6", "A6_committed", "A6_dup"]:
                    assert arm_objs[n] == arm_objs["A6"]
                cmp_note = ""
                if (series, wl, "clean") in MINIPC_REF_OBJS:
                    same_minipc = arm_objs["A6"].startswith(MINIPC_REF_OBJS[(series, wl, "clean")])
                    cmp_note = f" | vs_minipc_clean={'SAME' if same_minipc else 'DIFFERS_HOST_HEADERS'}"
                log_lines.append(f"[PASS] {series:12s} {wl:13s}: A1==A2 ({arm_objs['A1'][:16]}..., {arm_sizes['A1']}B) != A1b..A6_dup ({arm_objs['A6'][:16]}..., {arm_sizes['A6']}B){cmp_note}")
            elif series in ("B", "B-supp-plain"):
                for n, _ in arm_specs:
                    assert arm_objs[n] == arm_objs["B0"]
                log_lines.append(f"[PASS] {series:12s} {wl:13s}: 8/8 byte-equal ({arm_objs['B0'][:16]}..., {arm_sizes['B0']}B)")
            elif series == "C-tiny":
                for n, _ in arm_specs:
                    assert arm_objs[n] == arm_objs["A6_fresh"]
                same_minipc = arm_objs["A6_fresh"].startswith(MINIPC_REF_OBJS[("C-tiny", "tiny", "all")])
                log_lines.append(f"[PASS] {series:12s} {wl:13s}: 6/6 byte-equal ({arm_objs['A6_fresh'][:16]}..., {arm_sizes['A6_fresh']}B) | vs_minipc={'SAME' if same_minipc else 'DIFFERS'}")
            elif series == "C-ctest220":
                log_lines.append(f"[PASS] {series:12s} {wl:13s}: 6/6 verified 220/220 exact (agg={ctest_agg_sha[:16]}..., sum_bytes={ctest_sum_bytes})")
            else:
                for n, _ in arm_specs:
                    assert arm_objs[n] == arm_objs["D0"]
                log_lines.append(f"[PASS] {series:12s} {wl:13s}: 3/3 byte-equal ({arm_objs['D0'][:16]}..., {arm_sizes['D0']}B) [diagnostic_only_over_24KiB]")

            mpath = man_dir / f"series-{series.lower()}-{wl}.manifest"
            mlines = [
                f"# benchpress manifest: Series {series} ({wl})",
                f"series={series}",
                f"workload={wl}",
                f"out_state={out_state}",
                f"cycles={cycles}",
                "copies=4",
                f"source_path={spath}",
                f"source_sha256={ssha}",
                f"launcher={lbin}",
                f"launcher_sha256={lbin_sha}",
                f"list_path={lpath}",
                f"list_sha256={lsha}",
                f"args={' '.join(args_list)}",
            ]
            for aname, pfx in arm_specs:
                mlines.append(f"arm\t{aname}\t{pfx}\t{arm_paths[aname]}\t{arm_shas[aname]}\t{arm_objs[aname]}")
                eq_s = "real_forced_capture_pair" if (series in ("A", "A-supp-plain") and aname in ("A1", "A2")) else "all_equal"
                tsv_rows.append(f"{series}\t{wl}\t{aname}\t{pfx}\t{arm_shas[aname]}\t{arm_objs[aname] if lbin=='none' else 'agg:'+ctest_agg_sha}\t{arm_sizes[aname]}\t{eq_s}")
            mpath.write_text("\n".join(mlines) + "\n", encoding="utf-8")

    (pref_dir / "benchpress-preflight-identity.tsv").write_text("\n".join(tsv_rows) + "\n", encoding="utf-8")
    (pref_dir / "benchpress-preflight-summary.txt").write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print("\n".join(log_lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
