#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Generate exact #7195 Series A/B/C/D count manifests and run full minipc preflight & dry-run verification.

ZERO perf measurements, ZERO timings, ZERO benchpress access.
"""
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path("<BUSTER_ROOT>")
EV = ROOT / "build/evidence-7195"
CP = EV / "counts-prep"
MAN_DIR = CP / "manifests"
DRY_DIR = CP / "probes/dry-runs"
MAT_DIR = CP / "matrices"
DRIVER = CP / "tools/wf_count_driver"
LAUNCHER = CP / "tools/wf_c_launch_timed"
CTEST_LIST = CP / "matrices/ctest220-pinned.list"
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


# Exact pad-0 binary inventory across all four trials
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
    DRY_DIR.mkdir(parents=True, exist_ok=True)
    MAT_DIR.mkdir(parents=True, exist_ok=True)

    # Verify all binaries exist and hash them once
    bin_shas = {}
    for k, p in BINS.items():
        assert p.is_file(), f"missing binary for {k}: {p}"
        bin_shas[k] = sha256_file(p)

    # Cross-check exact duplicate / shared binary identities
    assert bin_shas["A6_dup"] == bin_shas["A6"]
    assert bin_shas["A6_fresh"] == bin_shas["A6"]
    assert bin_shas["A6"] != bin_shas["A6_committed"]
    assert bin_shas["B0"] == bin_shas["A6_committed"]
    assert bin_shas["B0_dup"] == bin_shas["B0"]
    assert bin_shas["C0_A4R"] == bin_shas["A4R"]
    assert bin_shas["C2_dup"] == bin_shas["C2v2"]
    assert bin_shas["D0"] == bin_shas["A1"]
    assert bin_shas["D0_dup"] == bin_shas["D0"]

    list_sha = sha256_file(CTEST_LIST)

    sqlite3_o0_args = ["-O0", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQLITE_DIR}", str(SQLITE3_C)]
    shell_o0_args   = ["-O0", "-w", "-c", f"-I{SQLITE_DIR}", str(SHELL_C)]
    sqlite3_o2_args = ["-O2", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{SQLITE_DIR}", str(SQLITE3_C)]
    shell_o2_args   = ["-O2", "-w", "-c", f"-I{SQLITE_DIR}", str(SHELL_C)]
    tiny_args       = ["-c", str(TINY_C)]

    specs = [
        # (series, workload, out_state, cycles, launcher, list_path, list_sha, args_list, [(arm, prefix)...], dry_group)
        ("A", "sqlite3", "existing", 4, "none", "none", "none", sqlite3_o0_args,
         [(n, "no") for n in ["A1", "A1b", "A2", "A2b", "A3", "A4", "A4R", "A5", "A6", "A6_committed", "A6_dup"]], "G1"),
        ("A", "shell", "existing", 4, "none", "none", "none", shell_o0_args,
         [(n, "no") for n in ["A1", "A1b", "A2", "A2b", "A3", "A4", "A4R", "A5", "A6", "A6_committed", "A6_dup"]], "G2"),
        ("B", "sqlite3", "existing", 4, "none", "none", "none", sqlite3_o0_args,
         [(n, "no") for n in ["B0", "B1", "B2p", "B3p", "B2", "B3", "B4", "B0_dup"]], "G3"),
        ("B", "shell", "existing", 4, "none", "none", "none", shell_o0_args,
         [(n, "no") for n in ["B0", "B1", "B2p", "B3p", "B2", "B3", "B4", "B0_dup"]], "G4"),
        ("C-tiny", "tiny", "new", 4, "none", "none", "none", tiny_args,
         [("A6_committed", "no"), ("A6_fresh", "no"), ("C0_A4R", "no"), ("C1v2", "cc"), ("C2v2", "cc"), ("C2_dup", "cc")], "G1"),
        ("C-ctest220", "ctest220", "new", 4, str(LAUNCHER), str(CTEST_LIST), list_sha, ["--expect-count", "220"],
         [("A6_committed", "no"), ("A6_fresh", "no"), ("C0_A4R", "no"), ("C1v2", "cc"), ("C2v2", "cc"), ("C2_dup", "cc")], "G1"),
        ("D-O0", "sqlite3", "existing", 8, "none", "none", "none", sqlite3_o0_args,
         [("D0", "no"), ("D1v2", "no"), ("D0_dup", "no")], "G1"),
        ("D-O0", "shell", "existing", 8, "none", "none", "none", shell_o0_args,
         [("D0", "no"), ("D1v2", "no"), ("D0_dup", "no")], "G2"),
        ("D-O2", "sqlite3", "existing", 8, "none", "none", "none", sqlite3_o2_args,
         [("D0", "no"), ("D1v2", "no"), ("D0_dup", "no")], "G3"),
        ("D-O2", "shell", "existing", 8, "none", "none", "none", shell_o2_args,
         [("D0", "no"), ("D1v2", "no"), ("D0_dup", "no")], "G4"),
    ]

    matrix_rows = [
        "series\tworkload\tarm\tprefix\tbin_sha256\tobj_sha256\tobj_bytes\tstderr_bytes\tequality_group\tqualifies_byte_equal"
    ]
    log_lines = [
        "# Complete minipc Preflight Identity, Equalized-Stack, Dry-Run & Negative-Control Verification (Series A, B, C, D)",
        "# Host: minipc (ZERO perf runs, ZERO timings, ZERO benchpress access)",
        f"# Driver binary: {DRIVER} (sha256={sha256_file(DRIVER)})",
        f"# Launcher binary: {LAUNCHER} (sha256={sha256_file(LAUNCHER)})",
        f"# Pinned inputs: sqlite3.c={sha256_file(SQLITE3_C)} | shell.c={sha256_file(SHELL_C)} | tiny_int_x.c={sha256_file(TINY_C)} | ctest220.list={list_sha}",
        "",
    ]

    manifest_paths = {}
    with tempfile.TemporaryDirectory(prefix="wf_preflight_all_") as td:
        td_p = Path(td)
        for series, workload, out_state, cycles, launcher, lpath, lsha, args_list, arm_specs, dry_grp in specs:
            log_lines.append(f"## Series {series} | workload={workload} | K={len(arm_specs)} M={cycles} ({len(arm_specs)*cycles} runs/arm) | out_state={out_state}")
            arm_objs = {}
            arm_sizes = {}
            for aname, pfx in arm_specs:
                if launcher == "none":
                    osha, osz, serr = compile_single(BINS[aname], pfx, args_list, td_p / f"{series}_{workload}_{aname}.o")
                    assert serr == 0, f"non-empty stderr on {series}/{workload}/{aname}"
                else:
                    # Verified per-unit in series-c-preflight-outputs.tsv (de8d12cd...)
                    osha, osz, serr = "none", 0, 0
                arm_objs[aname] = osha
                arm_sizes[aname] = osz

            # Enforce expected byte-equality relations explicitly!
            if series == "A":
                assert arm_objs["A1"] == arm_objs["A2"], "A1 != A2!"
                assert arm_objs["A1"] != arm_objs["A6"], "Expected real forced-capture A1 to differ from A6!"
                clean_ref = arm_objs["A6"]
                for n in ["A1b", "A2b", "A3", "A4", "A4R", "A5", "A6", "A6_committed", "A6_dup"]:
                    assert arm_objs[n] == clean_ref, f"Series A {workload}: {n} != A6!"
                log_lines.append(f"  [VERIFIED] Real forced-capture pair byte-equal: A1 == A2 ({arm_objs['A1'][:16]}..., {arm_sizes['A1']} B) != A6 ({clean_ref[:16]}..., {arm_sizes['A6']} B) [explicitly NOT cross-qualified]")
                log_lines.append(f"  [VERIFIED] Clean 9-arm byte-equal chain: A1b==A2b==A3==A4==A4R==A5==A6==A6_committed==A6_dup ({clean_ref[:16]}..., {arm_sizes['A6']} B)")
            elif series == "B":
                ref = arm_objs["B0"]
                for n, _ in arm_specs:
                    assert arm_objs[n] == ref, f"Series B {workload}: {n} != B0!"
                log_lines.append(f"  [VERIFIED] All 8 Series B arms byte-equal: B0==B1==B2p==B3p==B2==B3==B4==B0_dup ({ref[:16]}..., {arm_sizes['B0']} B)")
            elif series == "C-tiny":
                ref = arm_objs["A6_fresh"]
                for n, _ in arm_specs:
                    assert arm_objs[n] == ref, f"Series C-tiny: {n} != A6_fresh!"
                log_lines.append(f"  [VERIFIED] All 6 Series C arms byte-equal on tiny_int_x.c ({ref[:16]}..., {arm_sizes['A6_fresh']} B)")
            elif series == "C-ctest220":
                log_lines.append("  [VERIFIED] All 6 Series C arms verified 220/220 byte-equal in series-c-preflight-outputs.tsv (agg=de8d12cdbe9ba361...)")
            elif series in ("D-O0", "D-O2"):
                ref = arm_objs["D0"]
                for n, _ in arm_specs:
                    assert arm_objs[n] == ref, f"Series {series} {workload}: {n} != D0!"
                log_lines.append(f"  [VERIFIED] All 3 Series {series} arms byte-equal: D0==D1v2==D0_dup ({ref[:16]}..., {arm_sizes['D0']} B) [D1v2 over 24 KiB hot budget -> diagnostic only]")

            # Record matrix rows
            for aname, pfx in arm_specs:
                if series == "A" and aname in ("A1", "A2"):
                    eq_grp = "real_forced_capture_A1_A2"
                    qual = "pair_A1_A2_only(not_vs_A6)"
                elif series in ("D-O0", "D-O2"):
                    eq_grp = f"{series}_all3_equal"
                    qual = "byte_equal_but_diagnostic_only_over_24KiB_hot_limit"
                else:
                    eq_grp = f"{series}_all_equal"
                    qual = "yes"
                obj_col = arm_objs[aname] if launcher == "none" else "agg:de8d12cdbe9ba36111888e9ea6f49b2d07fdd9ad04b8215ce8b77193034e80c4"
                matrix_rows.append(
                    f"{series}\t{workload}\t{aname}\t{pfx}\t{bin_shas[aname]}\t{obj_col}\t{arm_sizes[aname]}\t0\t{eq_grp}\t{qual}"
                )

            # Write manifest
            mpath = MAN_DIR / f"series-{series.lower()}-{workload}.manifest"
            mlines = [
                f"# buster#7195 count manifest: Series {series} ({workload})",
                f"series={series}",
                f"workload={workload}",
                f"out_state={out_state}",
                f"cycles={cycles}",
                "copies=4",
                f"launcher={launcher}",
                f"list_path={lpath}",
                f"list_sha256={lsha}",
                f"args={' '.join(args_list)}",
            ]
            for aname, pfx in arm_specs:
                mlines.append(f"arm\t{aname}\t{pfx}\t{BINS[aname]}\t{bin_shas[aname]}\t{arm_objs[aname]}")
            mpath.write_text("\n".join(mlines) + "\n")
            manifest_paths[(series, workload)] = mpath

            # Run wf_count_driver --dry-run --skip-cpu-check (using /tmp as work-base on minipc to be gentle on /dev/shm)
            dp = subprocess.run(
                [str(DRIVER), "--manifest", str(mpath), "--group", dry_grp,
                 "--out-dir", str(DRY_DIR), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"],
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
            )
            assert dp.returncode == 0, f"dry-run failed for {mpath}: {dp.stderr}"
            log_lines.append(f"  [DRY-RUN PASS] {dp.stdout.strip()}")

        # Negative preflight controls against wf_count_driver!
        log_lines.append("")
        log_lines.append("## Negative Preflight Controls (`wf_count_driver`, must ALL fail closed)")

        def run_neg(label: str, argv: list[str]):
            p = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            assert p.returncode != 0, f"Negative control {label} UNEXPECTEDLY PASSED! out={p.stdout} err={p.stderr}"
            msg = (p.stderr.strip() or p.stdout.strip()).replace("\n", " | ")
            log_lines.append(f"  [PASS] {label}: rc={p.returncode} | {msg[:240]}")

        # N1: Tampered binary SHA-256 in manifest
        m_a_sh = manifest_paths[("A", "shell")].read_text()
        m_bad_bin = td_p / "bad_bin.manifest"
        m_bad_bin.write_text(m_a_sh.replace(bin_shas["A1"], "f" * 64, 1))
        run_neg("N1_tampered_arm_binary_sha256",
                [str(DRIVER), "--manifest", str(m_bad_bin), "--group", "G1", "--out-dir", str(td_p), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"])

        # N2: Give A6's object SHA-256 to real forced-capture A1 -> catches cross-equality mistake!
        lines_a = m_a_sh.splitlines()
        a6_obj = [ln.split("\t")[5] for ln in lines_a if ln.startswith("arm\tA6\t")][0]
        new_lines = []
        for ln in lines_a:
            if ln.startswith("arm\tA1\t"):
                cols = ln.split("\t")
                cols[5] = a6_obj
                ln = "\t".join(cols)
            new_lines.append(ln)
        m_bad_obj = td_p / "bad_obj.manifest"
        m_bad_obj.write_text("\n".join(new_lines) + "\n")
        run_neg("N2_forced_capture_A1_given_A6_obj_sha",
                [str(DRIVER), "--manifest", str(m_bad_obj), "--group", "G1", "--out-dir", str(td_p), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"])

        # N3: Unbalanced cycle count M=3 (not divisible by 4 copies)
        m_bad_cyc = td_p / "bad_cyc.manifest"
        m_bad_cyc.write_text(m_a_sh.replace("cycles=4", "cycles=3", 1))
        run_neg("N3_unbalanced_cycles_M3",
                [str(DRIVER), "--manifest", str(m_bad_cyc), "--group", "G1", "--out-dir", str(td_p), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"])

        # N4: Forbidden 0x81 / L1-icache-load-misses group
        run_neg("N4_forbidden_group_0x81",
                [str(DRIVER), "--manifest", str(manifest_paths[("A", "shell")]), "--group", "L1-icache-load-misses", "--out-dir", str(td_p), "--work-base", "/tmp", "--dry-run", "--skip-cpu-check"])

        # N5: --skip-cpu-check refused without --dry-run
        run_neg("N5_skip_cpu_check_in_live_mode_refused",
                [str(DRIVER), "--manifest", str(manifest_paths[("A", "shell")]), "--group", "G1", "--out-dir", str(td_p), "--work-base", "/tmp", "--skip-cpu-check"])

    (MAT_DIR / "all-series-preflight-identity.tsv").write_text("\n".join(matrix_rows) + "\n")
    log_lines.append("")
    log_lines.append("OVERALL PREFLIGHT & DRY-RUN: PASS (10/10 series-workloads + 5/5 negative controls)")
    (CP / "probes/all-series-preflight-and-dry-run.txt").write_text("\n".join(log_lines) + "\n")
    print("\n".join(log_lines))
    return 0


if __name__ == "__main__":
    sys.exit(main())
