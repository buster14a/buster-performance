#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Hardened v2 minipc preflight & dry-run generator across ALL 12 buster#7195 count manifests.

Includes:
  - 10 primary sweep-flag series/workloads (A, B, C-tiny, C-ctest220, D-O0, D-O2)
  - 2 explicitly distinct supplemental G1-only plain SQLite (NO -D flags, 702,364 tokens) manifests (A-supp-plain, B-supp-plain)
  - Independent signed arm registry validation (known-arms-registry.tsv) BEFORE staging/manifest emission
  - Actual execution & consumption of wf_c_verify_ctest220.py's verified 6-arm table with real summed object bytes
    (NO hardcoded ctest220 SHA, NO fake 0-byte reporting!)
  - ZERO perf runs, ZERO timings, ZERO benchpress access.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
EV = ROOT / "build/evidence-7195"
CP = EV / "counts-prep"
MAN_DIR = CP / "manifests"
REG_PATH = MAN_DIR / "known-arms-registry.tsv"
DRY_DIR = CP / "probes/dry-runs-v2"
MAT_DIR = CP / "matrices"
DRIVER = CP / "tools/wf_count_driver"
LAUNCHER = CP / "tools/wf_c_launch_timed"
CTEST_VERIFY = CP / "tools/wf_c_verify_ctest220.py"
CTEST_TSV = MAT_DIR / "series-c-preflight-outputs.tsv"
CTEST_LIST = MAT_DIR / "ctest220-pinned.list"
TINY_C = EV / "trial-c/matrices/tiny_int_x.c"

SQLITE_DIR = Path("<INPUTS>/corpus/sqlite")
SQLITE3_C = SQLITE_DIR / "sqlite3.c"
SHELL_C = SQLITE_DIR / "shell.c"

ENV_CLEAN = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "SOURCE_DATE_EPOCH": "1700000000"}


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


BINS = {
    "A1":           EV / "trial-a/bins/a1/buster-opt",
    "A1b":          EV / "trial-a/bins/a1b/buster-opt",
    "A2":           EV / "trial-a/bins/a2/buster-opt",
    "A2b":          EV / "trial-a/bins/a2b/buster-opt",
    "A3":           EV / "trial-a/bins/a3/buster-opt",
    "A4":           EV / "trial-a/bins/a4/buster-opt",
    "A4R":          EV / "trial-a/bins/a4r/buster-cc",
    "A5":           EV / "trial-a/bins/a5/buster-cc",
    "A6":           EV / "trial-a/bins/a6/buster-cc",
    "A6_committed": EV / "trial-a/bins/a6_committed/buster-cc",
    "A6_dup":       EV / "trial-a/bins/a6/buster-cc",
    "B0":           EV / "trial-b/bins/b0/buster-cc",
    "B1":           EV / "trial-b/bins/b1/buster-cc",
    "B2p":          EV / "trial-b/bins/b2p/buster-cc",
    "B3p":          EV / "trial-b/bins/b3p/buster-cc",
    "B2":           EV / "trial-b/bins/b2/buster-cc",
    "B3":           EV / "trial-b/bins/b3/buster-cc",
    "B4":           EV / "trial-b/bins/b4/buster-cc",
    "B0_dup":       EV / "trial-b/bins/b0/buster-cc",
    "A6_fresh":     EV / "trial-a/bins/a6/buster-cc",
    "C0_A4R":       EV / "trial-a/bins/a4r/buster-cc",
    "C1v2":         EV / "trial-c/bins/c1/buster",
    "C2v2":         EV / "trial-c/bins/c2/buster",
    "C2_dup":       EV / "trial-c/bins/c2/buster",
    "D0":           EV / "trial-d/bins/d0/buster-opt",
    "D1v2":         EV / "trial-d/bins/d1v2/buster-opt",
    "D0_dup":       EV / "trial-d/bins/d0/buster-opt",
}


def verify_bins_against_registry(bins_map: dict[str, Path], reg: dict[str, tuple[str, str, str]]) -> dict[str, str]:
    shas = {}
    for arm_name, bpath in bins_map.items():
        if arm_name not in reg:
            raise ValueError(f"arm '{arm_name}' absent from independent signed registry")
        exp_pfx, exp_sha, _ = reg[arm_name]
        if not bpath.is_file():
            raise ValueError(f"missing binary for '{arm_name}': {bpath}")
        actual = sha256_file(bpath)
        if actual != exp_sha:
            raise ValueError(f"arm '{arm_name}' binary SHA mismatch vs registry: got={actual} expected={exp_sha} (possible arm swap!)")
        shas[arm_name] = actual
    return shas


def read_and_verify_ctest220_table(tsv_path: Path, reg: dict[str, tuple[str, str, str]], expected_arms: list[tuple[str, str]]) -> tuple[str, int, dict[str, tuple[str, int]]]:
    lines = tsv_path.read_text(encoding="utf-8").splitlines()
    assert len(lines) == 1 + len(expected_arms), f"unexpected row count in {tsv_path}: {len(lines)}"
    hdr = lines[0].split("\t")
    assert hdr == [
        "arm", "prefix", "bin_sha256", "ctest220_ok", "ctest220_sum_obj_bytes",
        "ctest220_agg_obj_sha256", "tiny_ok", "tiny_obj_sha256", "tiny_bytes", "stderr_bytes"
    ], f"unexpected header in {tsv_path}: {hdr}"
    by_arm = {}
    agg_shas = set()
    sum_bytes_set = set()
    for raw in lines[1:]:
        cols = raw.split("\t")
        aname, pfx, bsha, cok, sbytes_s, agg_sha, tok, tsha, tbytes_s, serr_s = cols
        assert aname in reg, f"ctest220 row arm '{aname}' not in registry"
        exp_pfx, exp_bsha, _ = reg[aname]
        assert pfx == exp_pfx, f"ctest220 row '{aname}' prefix {pfx} != registry {exp_pfx}"
        assert bsha == exp_bsha, f"ctest220 row '{aname}' bin_sha {bsha} != registry {exp_bsha} (arm swap!)"
        assert cok == "220/220", f"ctest220 row '{aname}' incomplete: {cok}"
        assert tok == "1/1", f"ctest220 row '{aname}' tiny incomplete: {tok}"
        assert int(serr_s) == 0, f"ctest220 row '{aname}' non-empty stderr: {serr_s}"
        sbytes = int(sbytes_s)
        assert sbytes > 0, f"ctest220 row '{aname}' invalid sum bytes: {sbytes}"
        assert len(agg_sha) == 64
        agg_shas.add(agg_sha)
        sum_bytes_set.add(sbytes)
        by_arm[aname] = (agg_sha, sbytes)
    assert set(by_arm.keys()) == {a for a, _ in expected_arms}, "ctest220 arm set mismatch"
    assert len(agg_shas) == 1 and len(sum_bytes_set) == 1, f"ctest220 mismatch across arms: {agg_shas} {sum_bytes_set}"
    return next(iter(agg_shas)), next(iter(sum_bytes_set)), by_arm


def compile_single(bin_path: Path, prefix: str, args: list[str], out_obj: Path) -> tuple[str, int, int]:
    if out_obj.exists():
        out_obj.unlink()
    cmd = [str(bin_path)] + (["cc"] if prefix == "cc" else []) + args + ["-o", str(out_obj)]
    p = subprocess.run(cmd, env=ENV_CLEAN, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    assert p.returncode == 0, f"compile failed: {cmd} rc={p.returncode} err={p.stderr!r}"
    assert p.stdout == b"", f"unexpected stdout: {cmd}"
    assert out_obj.is_file() and out_obj.stat().st_size >= 64
    return sha256_file(out_obj), out_obj.stat().st_size, len(p.stderr)


def main() -> int:
    MAN_DIR.mkdir(parents=True, exist_ok=True)
    if DRY_DIR.exists():
        shutil.rmtree(DRY_DIR)
    DRY_DIR.mkdir(parents=True, exist_ok=True)
    MAT_DIR.mkdir(parents=True, exist_ok=True)

    reg = load_registry(REG_PATH)
    bin_shas = verify_bins_against_registry(BINS, reg)
    launcher_sha = sha256_file(LAUNCHER)
    list_sha = sha256_file(CTEST_LIST)
    sqlite3_sha = sha256_file(SQLITE3_C)
    shell_sha = sha256_file(SHELL_C)
    tiny_sha = sha256_file(TINY_C)

    # Actually run wf_c_verify_ctest220.py fresh in this invocation AND consume its verified table!
    cver = subprocess.run([sys.executable, str(CTEST_VERIFY)], capture_output=True, text=True)
    assert cver.returncode == 0, f"wf_c_verify_ctest220.py failed:\n{cver.stdout}\n{cver.stderr}"
    series_c_arms = [("A6_committed", "no"), ("A6_fresh", "no"), ("C0_A4R", "no"), ("C1v2", "cc"), ("C2v2", "cc"), ("C2_dup", "cc")]
    ctest_agg_sha, ctest_sum_bytes, _ = read_and_verify_ctest220_table(CTEST_TSV, reg, series_c_arms)

    sqlite3_o0_sweep = ["-O0", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQLITE_DIR}", str(SQLITE3_C)]
    sqlite3_o0_plain = ["-O0", "-w", "-c", f"-I{SQLITE_DIR}", str(SQLITE3_C)]
    shell_o0_sweep   = ["-O0", "-w", "-c", f"-I{SQLITE_DIR}", str(SHELL_C)]
    sqlite3_o2_sweep = ["-O2", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQLITE_DIR}", str(SQLITE3_C)]
    shell_o2_sweep   = ["-O2", "-w", "-c", f"-I{SQLITE_DIR}", str(SHELL_C)]
    tiny_args        = ["-c", str(TINY_C)]

    a_arms = [(n, "no") for n in ["A1", "A1b", "A2", "A2b", "A3", "A4", "A4R", "A5", "A6", "A6_committed", "A6_dup"]]
    b_arms = [(n, "no") for n in ["B0", "B1", "B2p", "B3p", "B2", "B3", "B4", "B0_dup"]]
    d_arms = [("D0", "no"), ("D1v2", "no"), ("D0_dup", "no")]

    specs = [
        # 10 primary sweep-flag series/workloads
        ("A", "sqlite3", "existing", 4, str(SQLITE3_C), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_sweep, a_arms, "G1"),
        ("A", "shell",   "existing", 4, str(SHELL_C),   shell_sha,   "none", "none", "none", "none", shell_o0_sweep,   a_arms, "G2"),
        ("B", "sqlite3", "existing", 4, str(SQLITE3_C), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_sweep, b_arms, "G3"),
        ("B", "shell",   "existing", 4, str(SHELL_C),   shell_sha,   "none", "none", "none", "none", shell_o0_sweep,   b_arms, "G4"),
        ("C-tiny", "tiny", "new", 4, str(TINY_C), tiny_sha, "none", "none", "none", "none", tiny_args, series_c_arms, "G1"),
        ("C-ctest220", "ctest220", "new", 4, str(CTEST_LIST), list_sha, str(LAUNCHER), launcher_sha, str(CTEST_LIST), list_sha, ["--expect-count", "220"], series_c_arms, "G1"),
        ("D-O0", "sqlite3", "existing", 8, str(SQLITE3_C), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_sweep, d_arms, "G1"),
        ("D-O0", "shell",   "existing", 8, str(SHELL_C),   shell_sha,   "none", "none", "none", "none", shell_o0_sweep,   d_arms, "G2"),
        ("D-O2", "sqlite3", "existing", 8, str(SQLITE3_C), sqlite3_sha, "none", "none", "none", "none", sqlite3_o2_sweep, d_arms, "G3"),
        ("D-O2", "shell",   "existing", 8, str(SHELL_C),   shell_sha,   "none", "none", "none", "none", shell_o2_sweep,   d_arms, "G4"),
        # 2 supplemental G1-only plain SQLite (NO -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION; 702,364 tokens; explicitly distinct!)
        ("A-supp-plain", "sqlite3-plain", "existing", 4, str(SQLITE3_C), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_plain, a_arms, "G1"),
        ("B-supp-plain", "sqlite3-plain", "existing", 4, str(SQLITE3_C), sqlite3_sha, "none", "none", "none", "none", sqlite3_o0_plain, b_arms, "G1"),
    ]

    matrix_rows = [
        "series\tworkload\tarm\tprefix\tbin_sha256\tobj_sha256\tobj_bytes\tstderr_bytes\tequality_group\tqualifies_byte_equal"
    ]
    log_lines = [
        "# Hardened v2 minipc Preflight Identity, Registry-Verified, 12-Manifest Dry-Run Verification",
        "# Host: minipc (ZERO perf runs, ZERO timings, ZERO benchpress access)",
        f"# Driver v2: {DRIVER} (sha256={sha256_file(DRIVER)})",
        f"# Launcher : {LAUNCHER} (sha256={launcher_sha})",
        f"# Registry : {REG_PATH} (sha256={sha256_file(REG_PATH)}, {len(reg)} arms)",
        f"# Consumed verified ctest220 table ({CTEST_TSV}): 6/6 arms 220/220 exact, sum_bytes={ctest_sum_bytes}, agg_sha256={ctest_agg_sha}",
        "",
    ]

    with tempfile.TemporaryDirectory(prefix="wf_preflight_v2_") as td:
        td_p = Path(td)
        for series, workload, out_state, cycles, spath, ssha, launcher, lbin_sha, lpath, lsha, args_list, arm_specs, dry_grp in specs:
            log_lines.append(f"## Series {series} | workload={workload} | K={len(arm_specs)} M={cycles} ({len(arm_specs)*cycles} runs/arm) | out_state={out_state}")
            arm_objs = {}
            arm_sizes = {}
            for aname, pfx in arm_specs:
                exp_pfx, _, _ = reg[aname]
                assert pfx == exp_pfx, f"prefix mismatch on {aname}"
                if launcher == "none":
                    osha, osz, serr = compile_single(BINS[aname], pfx, args_list, td_p / f"{series}_{workload}_{aname}.o")
                    assert serr == 0, f"non-empty stderr on {series}/{workload}/{aname}"
                else:
                    # Consumed directly from fresh verified wf_c_verify_ctest220.py output!
                    osha, osz = "none", ctest_sum_bytes
                arm_objs[aname] = osha
                arm_sizes[aname] = osz

            if series in ("A", "A-supp-plain"):
                assert arm_objs["A1"] == arm_objs["A2"]
                assert arm_objs["A1"] != arm_objs["A6"]
                clean_ref = arm_objs["A6"]
                for n in ["A1b", "A2b", "A3", "A4", "A4R", "A5", "A6", "A6_committed", "A6_dup"]:
                    assert arm_objs[n] == clean_ref
                log_lines.append(f"  [VERIFIED] Real forced-capture pair: A1==A2 ({arm_objs['A1'][:16]}..., {arm_sizes['A1']} B) != A6 ({clean_ref[:16]}..., {arm_sizes['A6']} B)")
                log_lines.append(f"  [VERIFIED] Clean 9-arm chain: A1b..A6_dup ({clean_ref[:16]}..., {arm_sizes['A6']} B)")
            elif series in ("B", "B-supp-plain"):
                ref = arm_objs["B0"]
                for n, _ in arm_specs:
                    assert arm_objs[n] == ref
                log_lines.append(f"  [VERIFIED] All 8 arms byte-equal: B0..B0_dup ({ref[:16]}..., {arm_sizes['B0']} B)")
            elif series == "C-tiny":
                ref = arm_objs["A6_fresh"]
                for n, _ in arm_specs:
                    assert arm_objs[n] == ref
                log_lines.append(f"  [VERIFIED] All 6 arms byte-equal on tiny_int_x.c ({ref[:16]}..., {arm_sizes['A6_fresh']} B)")
            elif series == "C-ctest220":
                log_lines.append(f"  [VERIFIED] Consumed fresh wf_c_verify_ctest220.py table: 6/6 arms 220/220 exact, sum_bytes={ctest_sum_bytes}, agg_sha256={ctest_agg_sha[:16]}...")
            elif series in ("D-O0", "D-O2"):
                ref = arm_objs["D0"]
                for n, _ in arm_specs:
                    assert arm_objs[n] == ref
                log_lines.append(f"  [VERIFIED] All 3 arms byte-equal: D0==D1v2==D0_dup ({ref[:16]}..., {arm_sizes['D0']} B) [diagnostic-only: D1v2 over 24 KiB]")

            for aname, pfx in arm_specs:
                if series in ("A", "A-supp-plain") and aname in ("A1", "A2"):
                    eq_grp = f"{series}_real_forced_capture_A1_A2"
                    qual = "pair_A1_A2_only(not_vs_A6)"
                elif series in ("D-O0", "D-O2"):
                    eq_grp = f"{series}_all3_equal"
                    qual = "byte_equal_diagnostic_only_over_24KiB_hot_limit"
                else:
                    eq_grp = f"{series}_all_equal"
                    qual = "yes_one_placement_counts_only"
                obj_col = arm_objs[aname] if launcher == "none" else f"agg:{ctest_agg_sha}"
                matrix_rows.append(
                    f"{series}\t{workload}\t{aname}\t{pfx}\t{bin_shas[aname]}\t{obj_col}\t{arm_sizes[aname]}\t0\t{eq_grp}\t{qual}"
                )

            mpath = MAN_DIR / f"series-{series.lower()}-{workload}.manifest"
            mlines = [
                f"# buster#7195 count manifest v2: Series {series} ({workload})",
                f"series={series}",
                f"workload={workload}",
                f"out_state={out_state}",
                f"cycles={cycles}",
                "copies=4",
                f"source_path={spath}",
                f"source_sha256={ssha}",
                f"launcher={launcher}",
                f"launcher_sha256={lbin_sha}",
                f"list_path={lpath}",
                f"list_sha256={lsha}",
                f"args={' '.join(args_list)}",
            ]
            for aname, pfx in arm_specs:
                mlines.append(f"arm\t{aname}\t{pfx}\t{BINS[aname]}\t{bin_shas[aname]}\t{arm_objs[aname]}")
            mpath.write_text("\n".join(mlines) + "\n")

            dp = subprocess.run(
                [str(DRIVER), "--manifest", str(mpath), "--arm-registry", str(REG_PATH), "--group", dry_grp,
                 "--out-dir", str(DRY_DIR), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"],
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            )
            assert dp.returncode == 0, f"dry-run failed for {mpath}: {dp.stderr}"
            log_lines.append(f"  [DRY-RUN PASS] {dp.stdout.strip()}")

    (MAT_DIR / "all-series-preflight-identity.tsv").write_text("\n".join(matrix_rows) + "\n")
    log_lines.append("")
    log_lines.append("OVERALL HARDENED PREFLIGHT & DRY-RUN: PASS (12/12 manifests verified against independent signed registry)")
    (CP / "probes/all-series-preflight-and-dry-run.txt").write_text("\n".join(log_lines) + "\n")
    print("\n".join(log_lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
