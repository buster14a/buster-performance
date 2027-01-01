#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""#7187 two-order controller using #7195's immutable schedule and exact retest rule."""

import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import wf_c_analyze as wca
from preflight_trial_c import OPTIONS, PADDING

PADS = ["0", "528", "1056", "1584", "2112", "2640", "3168", "3696"]
LIST_SHA = None
WF_BENCH_SHA = "8a7c1c2c85c445280475680663be4d954fb9e31c71c664ae260855b6edeeb774"
LAUNCHER_SHA = "535421224a277e3fd221536ab3bd5c060d37c400b6582df1be707cf4812b9e62"
EPOCH = "1700000000"
OWNER = "codex-7187-lexer"
LINK = "https://github.com/buster14a/buster/issues/7187"




def load_manifest(mpath: Path, bins_root: Path) -> dict[tuple[str, str], dict]:
    out = {}
    for ln in mpath.read_text(encoding="utf-8").splitlines():
        if not ln.strip() or ln.startswith("#"):
            continue
        arm, pad, pfx, sz, sha, rel = ln.split("\t")
        bp = bins_root / rel
        assert bp.is_file(), f"missing {bp}"
        out[(arm, pad)] = {"arm": arm, "pad": pad, "prefix": pfx, "bytes": int(sz), "sha256": sha, "path": bp}
    assert len(out) == 16
    return out


def copy_o_excl(src: Path, dst: Path) -> None:
    data = src.read_bytes()
    fd = os.open(str(dst), os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o755)
    try:
        mv = memoryview(data)
        off = 0
        while off < len(data):
            n = os.write(fd, mv[off:])
            if n <= 0:
                raise OSError(f"short write to {dst}")
            off += n
    finally:
        os.close(fd)


def build_arm_cmd(workload: str, arm_info: dict, tiny_c: Path, launcher: Path, u_dir: Path | None, ctest_list: Path) -> list[str]:
    pfx = arm_info["prefix"]
    if workload == "tiny":
        cmd = [str(arm_info["path"])]
        cmd.extend(OPTIONS[pfx])
        cmd.extend(["-c", str(tiny_c), "-o", "{out}"])
        return cmd
    assert workload == "ctest220" and u_dir is not None
    pp, pb = PADDING[pfx]
    return [
        str(launcher),
        "--copy-bin-dir", str(u_dir),
        "--list", str(ctest_list),
        "--expect-list-sha256", LIST_SHA,
        "--expect-count", "220",
        "--out", "{out}",
        "--keep-last",
        "--prefix", pfx,
        "--pad-ptrs", pp,
        "--pad-bytes", pb,
    ]


def run_one_attempt(
    pair_key: str,
    workload: str,
    pad: str,
    attempt_no: int,
    sets: int,
    info_a: dict,
    info_b: dict,
    root: Path,
    sc: Path,
    ledger_path: Path,
) -> dict:
    wf_bench = root / "tools/stock"
    launcher = root / "tools/tiny"
    tiny_c = root / "int.c"
    ctest_list = root / "small/list"


    att_dir = sc / "runs" / pair_key / workload / f"p{pad}" / f"attempt-{attempt_no}-n{sets}"
    att_dir.mkdir(parents=True, exist_ok=True)
    raw_file = att_dir / "raw.txt"
    stdout_file = att_dir / "wf_bench.stdout.txt"
    stderr_file = att_dir / "wf_bench.stderr.txt"
    meta_file = att_dir / "meta.json"

    if raw_file.exists():
        meta = json.loads(meta_file.read_text())
        assert meta["status"] == "OK" and meta["raw_sha256"] == wca.sha256_file(raw_file)
        assert meta["sha_a"] == info_a["sha256"] and meta["sha_b"] == info_b["sha256"]
        return meta

    shm_tmp = Path(tempfile.mkdtemp(prefix=f"tc_{pair_key[:4]}_{workload[0]}_p{pad}_n{sets}_", dir="/dev/shm"))
    cp_dir = shm_tmp / "cp"
    cp_dir.mkdir(mode=0o755)
    u_dir = None
    copy_rows = []
    try:
        # Verify source binaries on disk BEFORE staging / locking
        assert wca.sha256_file(info_a["path"]) == info_a["sha256"], f"A binary mutated: {info_a['path']}"
        assert wca.sha256_file(info_b["path"]) == info_b["sha256"], f"B binary mutated: {info_b['path']}"

        if workload == "ctest220":
            u_dir = shm_tmp / "u"
            u_dir.mkdir(mode=0o755)
            for u in range(4 * sets):
                src = info_a["path"] if (u % 4 in (0, 3)) else info_b["path"]
                copy_o_excl(src, u_dir / f"u{u:02d}")
            copy_rows = wca.verify_copy_dir_identities(
                u_dir, sets, info_a["sha256"], info_b["sha256"], info_a["arm"], info_b["arm"]
            )
            (att_dir / "copy-inodes.json").write_text(json.dumps(copy_rows, indent=2) + "\n", encoding="utf-8")

        cmd_a = build_arm_cmd(workload, info_a, tiny_c, launcher, u_dir, ctest_list)
        cmd_b = build_arm_cmd(workload, info_b, tiny_c, launcher, u_dir, ctest_list)
        wb_cmd = [
            str(wf_bench),
            "--pair", "--both-orders", "--equalize-stack", "--core-cycles",
            "--out-state", "new", "--repeat", "2", "--reps", "25",
            "--copies", str(sets), "--cpu", "2",
            "--copy-dir", str(cp_dir), "--raw", str(raw_file), "--",
            "A1", *cmd_a, ":::",
            "B1", *cmd_b, ":::",
            "B2", *cmd_b, ":::",
            "A2", *cmd_a,
        ]

        env = os.environ.copy()
        env["SOURCE_DATE_EPOCH"] = EPOCH
        env["EXCLUSIVE_OWNER"] = OWNER
        env["EXCLUSIVE_TITLE"] = f"buster #7187 lexer {pair_key} {workload} p{pad} n{sets}"
        env["EXCLUSIVE_LINK"] = LINK

        t_utc_start = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())

        # Obtain timestamps and the host load inside the grant. Queue wait is never a duration.
        key = f"small-{pair_key}-{workload}-{pad}-{sets}"
        cp = subprocess.run(["bash", "tools/hold", key, *wb_cmd], cwd=root, env=env, capture_output=True, text=True)
        hold = (root / "holds" / (key + ".log")).read_text()
        cp.stdout = hold
        cp.stderr += hold if cp.returncode else ""
        times = [s for s in hold.splitlines() if s.startswith("20") and s.endswith("+00:00") and "," in s and " " not in s]
        if len(times) != 2 or not hold.endswith("exit=0\n"):
            raise RuntimeError(f"incomplete hold {key}: {hold[-1500:]}")
        from datetime import datetime
        t_utc_start, t_utc_end = times
        dur_s = (datetime.fromisoformat(t_utc_end) - datetime.fromisoformat(t_utc_start)).total_seconds()
        t_utc_end = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())

        stdout_file.write_text("\n".join(x for x in cp.stdout.splitlines() if x.startswith("both-orders")) + "\n", encoding="utf-8")
        stderr_file.write_text(cp.stderr, encoding="utf-8")

        if cp.returncode != 0:
            meta = {
                "pair": pair_key, "workload": workload, "pad": pad, "attempt": attempt_no, "sets": sets,
                "utc_start": t_utc_start, "utc_end": t_utc_end, "dur_s": round(dur_s, 3), "rc": cp.returncode,
                "cmd": wb_cmd, "status": "FAILED",
            }
            meta_file.write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
            with ledger_path.open("a", encoding="utf-8") as lf:
                lf.write(f"{t_utc_start}\t{t_utc_end}\t{dur_s:.3f}\t{pair_key}\t{workload}\tp{pad}\tattempt-{attempt_no}-n{sets}\trc={cp.returncode}\tFAILED\t-\t-\n")
            raise RuntimeError(f"HOLD FAILED on {pair_key} {workload} p{pad} n{sets} rc={cp.returncode}:\n{cp.stderr}")

        # Validate raw stream OUTSIDE lock (independent Python + stock wf_bench --read-raw!)
        parsed = wca.parse_and_validate_both_orders_raw(
            raw_file, want_sets=sets, want_rounds=25, require_cycles=True, stock_wf_bench=wf_bench
        )
        raw_sha = wca.sha256_file(raw_file)
        meta = {
            "pair": pair_key, "arm_a": info_a["arm"], "arm_b": info_b["arm"],
            "sha_a": info_a["sha256"], "sha_b": info_b["sha256"],
            "prefix_a": info_a["prefix"], "prefix_b": info_b["prefix"],
            "workload": workload, "pad": pad, "attempt": attempt_no, "sets": sets, "rounds": 25,
            "utc_start": t_utc_start, "utc_end": t_utc_end, "dur_s": round(dur_s, 3), "rc": 0,
            "source_date_epoch": EPOCH, "wf_bench_sha256": WF_BENCH_SHA, "launcher_sha256": LAUNCHER_SHA,
            "raw_sha256": raw_sha, "cmd": wb_cmd,
            "exact_over_1pct": parsed["exact_over_1pct"],
            "exact_eq_1pct": parsed["exact_eq_1pct"],
            "geom_wall_ratio": parsed["geom_wall_ratio"],
            "pa_digits": len(str(parsed["pa"])), "pb_digits": len(str(parsed["pb"])),
            "wall_ci": parsed["wall_ci"], "cycles_ci": parsed["cycles_ci"],
            "mean_med_wall_ns_a": parsed["mean_med_wall_ns_a"], "mean_med_wall_ns_b": parsed["mean_med_wall_ns_b"],
            "mean_med_cyc_a": parsed["mean_med_cyc_a"], "mean_med_cyc_b": parsed["mean_med_cyc_b"],
            "mean_med_cu_a": parsed["mean_med_cu_a"], "mean_med_cu_b": parsed["mean_med_cu_b"],
            "mean_med_ck_a": parsed["mean_med_ck_a"], "mean_med_ck_b": parsed["mean_med_ck_b"],
            "mean_med_faults_a": parsed["mean_med_faults_a"], "mean_med_faults_b": parsed["mean_med_faults_b"],
            "faults_delta": parsed["faults_delta"],
            "status": "OK",
        }
        meta_file.write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
        with ledger_path.open("a", encoding="utf-8") as lf:
            lf.write(
                f"{t_utc_start}\t{t_utc_end}\t{dur_s:.3f}\t{pair_key}\t{workload}\tp{pad}\t"
                f"attempt-{attempt_no}-n{sets}\trc=0\t{'OVER' if parsed['exact_over_1pct'] else 'WITHIN'}\t"
                f"{parsed['geom_wall_ratio']:.12f}\t{parsed['faults_delta']:+.4f}\n"
            )
        print(
            f"  [OK] {pair_key} {workload:8s} p{pad:4s} n={sets} dur={dur_s:5.1f}s | "
            f"wall_files={parsed['geom_wall_ratio']:.6f} ({'OVER' if parsed['exact_over_1pct'] else 'WITHIN'}) "
            f"wall_rnds={parsed['wall_ci']['rounds']['ratio']:.6f} "
            f"cyc_files={parsed['cycles_ci']['files']['ratio']:.6f} "
            f"dflt={parsed['faults_delta']:+.2f}",
            flush=True,
        )
        if dur_s > 110.0:
            raise RuntimeError(f"HOLD_DURATION_RISK: {pair_key} {workload} p{pad} n={sets} took {dur_s:.1f}s (>110s) — stopping for review!")
        return meta
    finally:
        shutil.rmtree(shm_tmp, ignore_errors=True)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--pairs", required=True, help="Comma-separated pair keys to execute in exact order")
    ap.add_argument("--workloads", default="tiny,ctest220")
    ap.add_argument("--root", type=Path, default=Path.cwd())
    args = ap.parse_args()

    root = args.root
    sc = root / "small"
    global LIST_SHA
    LIST_SHA = (sc / "list.sha256").read_text().split()[0]
    assert LIST_SHA == wca.sha256_file(sc / "list")
    assert wca.sha256_file(root / "tools/stock") == WF_BENCH_SHA
    assert wca.sha256_file(root / "tools/tiny") == LAUNCHER_SHA
    assert Path("/sys/devices/system/cpu/cpu10/online").read_text().strip() == "0", "SMT sibling CPU 10 is NOT offline!"


    ledger_path = sc / "runs/locks-ledger.tsv"
    ledger_path.parent.mkdir(parents=True, exist_ok=True)
    if not ledger_path.exists():
        ledger_path.write_text("utc_start\tutc_end\tdur_s\tpair\tworkload\tpad\tattempt\trc\tverdict\tgeom_wall_ratio\tfaults_delta\n", encoding="utf-8")

    want_pairs = [x.strip() for x in args.pairs.split(",") if x.strip()]
    want_wls = [x.strip() for x in args.workloads.split(",") if x.strip()]


    for pk in want_pairs:
        manifest = load_manifest(sc / f"{pk}.tsv", root / "bins")
        arm_a, arm_b = list(dict.fromkeys(x[0] for x in manifest))
        desc = "unbatched"
        assert "PREFLIGHT_PASS" in (sc / f"{pk}.preflight").read_text()
        print(f"=== PAIR {pk}: {arm_b} / {arm_a} ({desc}) ===", flush=True)
        for wl in want_wls:
            for pad in PADS:
                dec_file = sc / "runs" / pk / wl / f"p{pad}" / "decision.json"
                if dec_file.exists():
                    print(f"  [SKIP-DONE] {pk} {wl} p{pad}", flush=True)
                    continue
                info_a = manifest[(arm_a, pad)]
                info_b = manifest[(arm_b, pad)]
                m1 = run_one_attempt(pk, wl, pad, 1, 2, info_a, info_b, root, sc, ledger_path)
                m2 = None
                if m1["exact_over_1pct"]:
                    m2 = run_one_attempt(pk, wl, pad, 2, 4, info_a, info_b, root, sc, ledger_path)
                deciding = m2 if m2 is not None else m1
                dec = {
                    "pair": pk, "workload": wl, "pad": pad,
                    "arm_a": arm_a, "arm_b": arm_b,
                    "retested": m2 is not None,
                    "first_ratio": m1["geom_wall_ratio"],
                    "first_over_1pct": m1["exact_over_1pct"],
                    "retest_ratio": m2["geom_wall_ratio"] if m2 else None,
                    "deciding_sets": deciding["sets"],
                    "deciding_ratio": deciding["geom_wall_ratio"],
                    "deciding_over_1pct": deciding["exact_over_1pct"],
                    "deciding_faults_delta": deciding["faults_delta"],
                }
                dec_file.write_text(json.dumps(dec, indent=2) + "\n", encoding="utf-8")
    print("BATCH COMPLETE", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
