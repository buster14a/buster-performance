#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Offline full-precision verifier and summary generator for Trial C (#7195).

Independently verifies EVERY retrieved --both-orders raw file on disk via:
  1. wf_c_analyze.parse_and_validate_both_orders_raw (complete first/warmup/sample
     schedule/predecessor/footer validation + exact integer boundary PB*100^(4N) > PA*101^(4N)
     on wall time between-files ONLY),
  2. Stock unmodified frozen wf_bench_stock --pair --both-orders --copies N --reps 25 --core-cycles --read-raw
     checking ALL 12 printed 6-decimal numbers (6 time + 6 cycles) within half-ULP (<= 5e-7),
  3. Live benchpress wf_bench.stdout.txt exact 12-number half-ULP check AND verbatim CI-line equality
     against --read-raw, plus 'core-cycles=on | no SMT sibling online' verification,
  4. Per-attempt copy-inodes.json (4*N distinct inodes and exact arm SHA-256 binding against bins32-manifest.tsv),
  5. Strict mandatory retest enforcement (N=2 exact wall-files integer > 1.01 <=> attempt-2-n4 exists and decides),
  6. Exhaustive 98-row locks-ledger.tsv uniqueness, provenance, and rounding cross-check against untouched meta.json
     and recomputed raw values (explicitly separating 97 DIRECT_HOLD records from 1 RECOVERED_RAW_NO_HOLD_TIMER).

Writes (local review copy only; never modifies runs/*):
  - all-attempts.tsv
  - all-comparisons.tsv
  - INDEX.md
"""
import argparse
import json
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import wf_c_analyze as wca

PADS = ["0", "528", "1056", "1584", "2112", "2640", "3168", "3696"]
WORKLOADS = ["tiny", "ctest220"]
PAIRS = [
    ("1-c2v2-vs-c2v2", "C2v2", "C2v2", "identical duplicate control (fresh copies both sides)"),
    ("2-c2v2-vs-a6",   "A6_fresh", "C2v2", "overall: full unified cc+opt+ld vs fresh cc"),
    ("3-c0-vs-a6",     "A6_fresh", "C0",   "step 1: dormant in-process opt linked in (A4R vs A6_fresh)"),
    ("4-c1v2-vs-c0",   "C0",       "C1v2", "step 2: zero-copy cc subcommand dispatch (C1v2 vs C0)"),
    ("5-c2v2-vs-c1v2", "C1v2",     "C2v2", "step 3: #7014 buster-ld linked in behind ld (C2v2 vs C1v2)"),
]
WF_BENCH_SHA = "174b9379312800bc0e9eb108a789a111a81bb9955f56cc96a30772477b2e4cbe"
LAUNCHER_SHA = "2d8bc674714602d06c5b33c3e02144196d1683b4aa11404e7aa077b85424e2a6"
LIST_BP_SHA = "6a2956e5921051eb114e920db5c45f8a2a6caf866508629cd0ce70933337d583"
CONTENT_SHA = "c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948"
TINY_SRC_SHA = "7c725f30854a46033dd94f728ac6b08caf10845993cd3ed48e40079cdb0a76a6"
TINY_OBJ_SHA = "1321aaf3caad1bd13acde410f0a8aeea3b3dbe4b13aa1d5a0891d909544fef38"
CTEST_AGG_SHA = "de8d12cdbe9ba36111888e9ea6f49b2d07fdd9ad04b8215ce8b77193034e80c4"
CTEST_LAST_SHA = "35ad35d02d8c9f953e1d6e0b4908a5e242bb4fa9d8832000847e85c35c6769b4"
EPOCH = "1700000000"


def load_manifest(mpath: Path) -> dict[tuple[str, str], dict]:
    out = {}
    for ln in mpath.read_text(encoding="utf-8").splitlines():
        if not ln.strip() or ln.startswith("#"):
            continue
        arm, pad, pfx, sz, sha, rel = ln.split("\t")
        if not re.fullmatch(r"[0-9a-f]{64}", sha):
            raise ValueError(f"invalid sha in manifest: {ln}")
        out[(arm, pad)] = {"arm": arm, "pad": pad, "prefix": pfx, "bytes": int(sz), "sha256": sha, "rel": rel}
    if len(out) != 32:
        raise ValueError(f"expected 32 manifest entries, got {len(out)}")
    return out


def max_12num_diff(text: str, wall_ci: dict, cyc_ci: dict) -> float:
    mt = wca.RE_CI_TIME_LINE.search(text)
    mc = wca.RE_CI_CYC_LINE.search(text)
    assert mt is not None and mc is not None
    pairs = [
        (mt.group(1), wall_ci["files"]["ratio"]),
        (mt.group(2), wall_ci["files"]["low"]),
        (mt.group(3), wall_ci["files"]["high"]),
        (mt.group(4), wall_ci["rounds"]["ratio"]),
        (mt.group(5), wall_ci["rounds"]["low"]),
        (mt.group(6), wall_ci["rounds"]["high"]),
        (mc.group(1), cyc_ci["files"]["ratio"]),
        (mc.group(2), cyc_ci["files"]["low"]),
        (mc.group(3), cyc_ci["files"]["high"]),
        (mc.group(4), cyc_ci["rounds"]["ratio"]),
        (mc.group(5), cyc_ci["rounds"]["low"]),
        (mc.group(6), cyc_ci["rounds"]["high"]),
    ]
    return max(abs(float(s) - v) for s, v in pairs)


def verify_copy_inodes_json(path: Path, sets: int, arm_a: str, arm_b: str, sha_a: str, sha_b: str) -> int:
    rows = json.loads(path.read_text(encoding="utf-8"))
    want_n = 4 * sets
    if len(rows) != want_n:
        raise ValueError(f"{path}: expected {want_n} copy entries, got {len(rows)}")
    if arm_a != arm_b and sha_a == sha_b:
        raise ValueError(f"{path}: distinct arms {arm_a} vs {arm_b} share SHA {sha_a}")
    seen_inos = set()
    for u, r in enumerate(rows):
        arm_idx = u % 4
        side = "A" if arm_idx in (0, 3) else "B"
        exp_sha = sha_a if side == "A" else sha_b
        if (
            r.get("unit") != f"u{u:02d}"
            or r.get("set") != u // 4
            or r.get("arm") != wca.BOTH_ARMS[arm_idx]
            or r.get("side") != side
            or r.get("sha256") != exp_sha
        ):
            raise ValueError(f"{path}: corrupted entry at u={u}: {r}")
        ino = r.get("ino")
        if not isinstance(ino, int) or ino in seen_inos:
            raise ValueError(f"{path}: invalid/duplicate inode at u={u}: {ino}")
        seen_inos.add(ino)
    return len(seen_inos)


def verify_attempt(
    base: Path,
    att_dir: Path,
    pair_key: str,
    workload: str,
    pad: str,
    attempt_no: int,
    sets: int,
    info_a: dict,
    info_b: dict,
    stock_wf_bench: Path,
) -> dict:
    raw_path = att_dir / "raw.txt"
    stdout_path = att_dir / "wf_bench.stdout.txt"
    stderr_path = att_dir / "wf_bench.stderr.txt"
    meta_path = att_dir / "meta.json"
    for p in (raw_path, stdout_path, stderr_path, meta_path):
        if not p.is_file():
            raise ValueError(f"missing required artifact: {p}")

    meta = json.loads(meta_path.read_text(encoding="utf-8"))
    resumed = bool(meta.get("resumed_from_existing_raw", False))
    if meta.get("rc") != 0 or meta.get("status") != "OK":
        raise ValueError(f"{meta_path}: non-OK status/rc: {meta.get('rc')} {meta.get('status')}")
    if meta.get("sets") != sets or meta.get("rounds") != 25:
        raise ValueError(f"{meta_path}: sets/rounds mismatch")
    if meta.get("source_date_epoch") != EPOCH:
        raise ValueError(f"{meta_path}: bad SOURCE_DATE_EPOCH {meta.get('source_date_epoch')}")
    if meta.get("wf_bench_sha256") != WF_BENCH_SHA or meta.get("launcher_sha256") != LAUNCHER_SHA:
        raise ValueError(f"{meta_path}: tool SHA mismatch")
    if meta.get("sha_a") != info_a["sha256"] or meta.get("sha_b") != info_b["sha256"]:
        raise ValueError(f"{meta_path}: arm SHA mismatch vs bins32-manifest.tsv")
    if meta.get("prefix_a") != info_a["prefix"] or meta.get("prefix_b") != info_b["prefix"]:
        raise ValueError(f"{meta_path}: prefix mismatch vs bins32-manifest.tsv")
    if stderr_path.stat().st_size != 0:
        raise ValueError(f"{stderr_path}: non-empty stderr ({stderr_path.stat().st_size} B)")

    raw_sha = wca.sha256_file(raw_path)
    if meta.get("raw_sha256") != raw_sha:
        raise ValueError(f"{meta_path}: raw_sha256 mismatch ({meta.get('raw_sha256')} != {raw_sha})")

    # 1 + 2. Full raw stream + integer boundary + local stock wf_bench --read-raw (ALL 12 numbers within half-ULP <= 5e-7)
    parsed = wca.parse_and_validate_both_orders_raw(
        raw_path, want_sets=sets, want_rounds=25, require_cycles=True, stock_wf_bench=stock_wf_bench
    )
    if parsed["exact_over_1pct"] != meta.get("exact_over_1pct"):
        raise ValueError(f"{meta_path}: exact_over_1pct mismatch")
    if parsed["exact_eq_1pct"] != meta.get("exact_eq_1pct"):
        raise ValueError(f"{meta_path}: exact_eq_1pct mismatch")

    # 3. Live benchpress stdout: independent 12-number half-ULP check + verbatim match vs --read-raw + SMT-offline proof
    live_stdout = stdout_path.read_text(encoding="utf-8")
    if "core-cycles=on | no SMT sibling online" not in live_stdout:
        raise ValueError(f"{stdout_path}: missing 'core-cycles=on | no SMT sibling online' line")
    live_t, live_c = wca.verify_printed_ci_text(live_stdout, parsed["wall_ci"], parsed["cycles_ci"], f"live({stdout_path})")
    read_t, read_c = wca.verify_printed_ci_text(parsed["stock_read_raw"], parsed["wall_ci"], parsed["cycles_ci"], f"read-raw({raw_path})")
    if live_t != read_t or live_c != read_c:
        raise ValueError(f"{stdout_path}: live stdout CI lines differ from --read-raw!\n  live: {live_t} | {live_c}\n  read: {read_t} | {read_c}")
    worst_12_diff = max_12num_diff(live_stdout, parsed["wall_ci"], parsed["cycles_ci"])

    # 4a. Exact recorded command line invariants on all DIRECT_HOLD attempts
    if not resumed:
        if float(meta["dur_s"]) <= 0.0:
            raise ValueError(f"{meta_path}: non-positive dur_s={meta['dur_s']} on DIRECT_HOLD")
        cmd = meta.get("cmd")
        if not isinstance(cmd, list) or "--" not in cmd:
            raise ValueError(f"{meta_path}: missing or malformed cmd list")
        dash = cmd.index("--")
        flags = cmd[1:dash]
        for req_f in ("--pair", "--both-orders", "--equalize-stack", "--core-cycles"):
            if req_f not in flags:
                raise ValueError(f"{meta_path}: missing required flag {req_f}")
        for f_k, f_v in (("--out-state", "new"), ("--repeat", "2"), ("--reps", "25"), ("--copies", str(sets)), ("--cpu", "2")):
            fi = flags.index(f_k)
            if flags[fi + 1] != f_v:
                raise ValueError(f"{meta_path}: flag {f_k} expected {f_v}, got {flags[fi + 1]}")
        arms_toks = cmd[dash + 1:]
        parts, cur = [], []
        for t in arms_toks:
            if t == ":::":
                parts.append(cur)
                cur = []
            else:
                cur.append(t)
        parts.append(cur)
        if len(parts) != 4 or [p[0] for p in parts] != ["A1", "B1", "B2", "A2"]:
            raise ValueError(f"{meta_path}: bad arm labels {[p[0] for p in parts]}")
        if parts[0][1:] != parts[3][1:] or parts[1][1:] != parts[2][1:]:
            raise ValueError(f"{meta_path}: A1!=A2 or B1!=B2 command mismatch")
        for p in parts:
            for tok in p[1:]:
                if tok in ("--verify", "--report-rusage") or re.fullmatch(r"-O[0-3s]", tok):
                    raise ValueError(f"{meta_path}: forbidden timed token '{tok}'")

    # 4b. Copy inodes check for ctest220
    n_inodes = 0
    if workload == "ctest220":
        ci_path = att_dir / "copy-inodes.json"
        if not ci_path.is_file():
            raise ValueError(f"missing copy-inodes.json: {ci_path}")
        n_inodes = verify_copy_inodes_json(ci_path, sets, info_a["arm"], info_b["arm"], info_a["sha256"], info_b["sha256"])

    divisor = 220.0 if workload == "ctest220" else 1.0
    raw_rel = str(raw_path.relative_to(base))
    return {
        "pair": pair_key,
        "arm_a": info_a["arm"],
        "arm_b": info_b["arm"],
        "workload": workload,
        "pad": pad,
        "attempt": attempt_no,
        "attempt_name": f"attempt-{attempt_no}-n{sets}",
        "sets": sets,
        "rounds": 25,
        "after_self_samples": parsed["after_self_count"],
        "resumed_raw": resumed,
        "hold_provenance": "RECOVERED_RAW_NO_HOLD_TIMER" if resumed else "DIRECT_HOLD",
        "rc_provenance": "INFERRED_0" if resumed else "DIRECT_0",
        "provenance_note": f"raw_mtime={meta['utc_end']};meta_dur_placeholder_0.0" if resumed else "recorded_hold",
        "meta_utc_start": meta["utc_start"],
        "meta_utc_end": meta["utc_end"],
        "meta_dur_s": float(meta["dur_s"]),
        "n_copy_inodes": n_inodes,
        "raw_rel_path": raw_rel,
        "raw_sha256": raw_sha,
        "max_12num_diff": worst_12_diff,
        "exact_over_1pct": parsed["exact_over_1pct"],
        "exact_eq_1pct": parsed["exact_eq_1pct"],
        "geom_wall_ratio": parsed["geom_wall_ratio"],
        "wall_files_ratio": parsed["wall_ci"]["files"]["ratio"],
        "wall_files_lo": parsed["wall_ci"]["files"]["low"],
        "wall_files_hi": parsed["wall_ci"]["files"]["high"],
        "wall_rounds_ratio": parsed["wall_ci"]["rounds"]["ratio"],
        "wall_rounds_lo": parsed["wall_ci"]["rounds"]["low"],
        "wall_rounds_hi": parsed["wall_ci"]["rounds"]["high"],
        "cyc_files_ratio": parsed["cycles_ci"]["files"]["ratio"],
        "cyc_files_lo": parsed["cycles_ci"]["files"]["low"],
        "cyc_files_hi": parsed["cycles_ci"]["files"]["high"],
        "cyc_rounds_ratio": parsed["cycles_ci"]["rounds"]["ratio"],
        "cyc_rounds_lo": parsed["cycles_ci"]["rounds"]["low"],
        "cyc_rounds_hi": parsed["cycles_ci"]["rounds"]["high"],
        "wall_us_a": parsed["mean_med_wall_ns_a"] / 1000.0,
        "wall_us_b": parsed["mean_med_wall_ns_b"] / 1000.0,
        "wall_us_pf_a": (parsed["mean_med_wall_ns_a"] / 1000.0) / divisor,
        "wall_us_pf_b": (parsed["mean_med_wall_ns_b"] / 1000.0) / divisor,
        "cyc_a": parsed["mean_med_cyc_a"],
        "cyc_b": parsed["mean_med_cyc_b"],
        "cyc_pf_a": parsed["mean_med_cyc_a"] / divisor,
        "cyc_pf_b": parsed["mean_med_cyc_b"] / divisor,
        "cu_a": parsed["mean_med_cu_a"],
        "cu_b": parsed["mean_med_cu_b"],
        "cu_pf_a": parsed["mean_med_cu_a"] / divisor,
        "cu_pf_b": parsed["mean_med_cu_b"] / divisor,
        "ck_a": parsed["mean_med_ck_a"],
        "ck_b": parsed["mean_med_ck_b"],
        "ck_pf_a": parsed["mean_med_ck_a"] / divisor,
        "ck_pf_b": parsed["mean_med_ck_b"] / divisor,
        "faults_a": parsed["mean_med_faults_a"],
        "faults_b": parsed["mean_med_faults_b"],
        "faults_delta": parsed["faults_delta"],
        "faults_pf_a": parsed["mean_med_faults_a"] / divisor,
        "faults_pf_b": parsed["mean_med_faults_b"] / divisor,
        "faults_pf_delta": parsed["faults_delta"] / divisor,
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--base-dir", type=Path, default=HERE)
    ap.add_argument("--stock-wf-bench", type=Path, default=HERE.parent / "trial-d/tools/wf_bench_stock")
    args = ap.parse_args()

    base = args.base_dir
    runs = base / "runs"
    stock = args.stock_wf_bench
    if wca.sha256_file(stock) != WF_BENCH_SHA:
        raise ValueError(f"local wf_bench_stock SHA mismatch: {stock}")

    manifest = load_manifest(base / "bins32-manifest.tsv")

    all_attempts = []
    attempt_by_coord = {}
    all_cells = []
    recovered_list = []

    for pair_key, arm_a, arm_b, desc in PAIRS:
        for wl in WORKLOADS:
            for pad in PADS:
                pdir = runs / pair_key / wl / f"p{pad}"
                if not pdir.is_dir():
                    raise ValueError(f"missing pad directory: {pdir}")
                att_dirs = sorted(d.name for d in pdir.iterdir() if d.is_dir())
                info_a = manifest[(arm_a, pad)]
                info_b = manifest[(arm_b, pad)]

                a1 = verify_attempt(base, pdir / "attempt-1-n2", pair_key, wl, pad, 1, 2, info_a, info_b, stock)
                all_attempts.append(a1)
                attempt_by_coord[(pair_key, wl, f"p{pad}", a1["attempt_name"])] = a1
                if a1["resumed_raw"]:
                    recovered_list.append(a1)

                a2 = None
                if a1["exact_over_1pct"]:
                    if att_dirs != ["attempt-1-n2", "attempt-2-n4"]:
                        raise ValueError(f"{pdir}: N=2 OVER requires exact ['attempt-1-n2', 'attempt-2-n4'], got {att_dirs}")
                    a2 = verify_attempt(base, pdir / "attempt-2-n4", pair_key, wl, pad, 2, 4, info_a, info_b, stock)
                    all_attempts.append(a2)
                    attempt_by_coord[(pair_key, wl, f"p{pad}", a2["attempt_name"])] = a2
                    if a2["resumed_raw"]:
                        recovered_list.append(a2)
                else:
                    if att_dirs != ["attempt-1-n2"]:
                        raise ValueError(f"{pdir}: N=2 WITHIN forbids retest, got {att_dirs}")

                dec = a2 if a2 is not None else a1
                dec_path = pdir / "decision.json"
                dec_json = json.loads(dec_path.read_text(encoding="utf-8"))
                if (
                    dec_json.get("retested") != (a2 is not None)
                    or dec_json.get("deciding_sets") != dec["sets"]
                    or dec_json.get("deciding_over_1pct") != dec["exact_over_1pct"]
                ):
                    raise ValueError(f"{dec_path}: decision.json mismatch vs verified raw")

                all_cells.append({
                    "pair": pair_key,
                    "arm_a": arm_a,
                    "arm_b": arm_b,
                    "desc": desc,
                    "workload": wl,
                    "pad": pad,
                    "first": a1,
                    "retest": a2,
                    "dec": dec,
                })

    # Exhaustive 98-row locks-ledger.tsv verification: uniqueness, exact coordinate set, rounding, meta provenance
    ledger_path = runs / "locks-ledger.tsv"
    ledger_lines = [ln for ln in ledger_path.read_text(encoding="utf-8").splitlines() if ln.strip()]
    ledger_rows = ledger_lines[1:]
    if len(ledger_rows) != len(all_attempts):
        raise ValueError(f"locks-ledger.tsv has {len(ledger_rows)} rows != {len(all_attempts)} verified attempts")
    seen_ledger_coords = set()
    for idx_l, lr in enumerate(ledger_rows, start=2):
        cols = lr.split("\t")
        if len(cols) != 11:
            raise ValueError(f"locks-ledger.tsv:{idx_l}: expected 11 columns, got {len(cols)}")
        l_start, l_end, l_dur, l_pair, l_wl, l_pad, l_att, l_rc, l_verd, l_ratio, l_flt = cols
        coord = (l_pair, l_wl, l_pad, l_att)
        if coord in seen_ledger_coords:
            raise ValueError(f"locks-ledger.tsv:{idx_l}: duplicate coordinate {coord}")
        if coord not in attempt_by_coord:
            raise ValueError(f"locks-ledger.tsv:{idx_l}: unknown coordinate {coord}")
        seen_ledger_coords.add(coord)
        a = attempt_by_coord[coord]
        exp_verd = "OVER" if a["exact_over_1pct"] else "WITHIN"
        exp_ratio = f"{a['geom_wall_ratio']:.12f}"
        exp_flt = f"{a['faults_delta']:+.4f}"
        if l_rc != "rc=0" or l_verd != exp_verd:
            raise ValueError(f"locks-ledger.tsv:{idx_l}: rc/verdict mismatch ({l_rc},{l_verd}) vs (rc=0,{exp_verd})")
        if l_ratio != exp_ratio:
            raise ValueError(f"locks-ledger.tsv:{idx_l}: ratio rounding mismatch {l_ratio} != {exp_ratio}")
        if l_flt != exp_flt:
            raise ValueError(f"locks-ledger.tsv:{idx_l}: faults_delta mismatch {l_flt} != {exp_flt}")
        if l_start != a["meta_utc_start"] or l_end != a["meta_utc_end"] or l_dur != f"{a['meta_dur_s']:.3f}":
            raise ValueError(f"locks-ledger.tsv:{idx_l}: timestamp/duration mismatch vs meta.json")
    if seen_ledger_coords != set(attempt_by_coord.keys()):
        raise ValueError("locks-ledger.tsv coordinate set != verified attempt directory set")

    direct_holds = [a for a in all_attempts if not a["resumed_raw"]]
    assert len(direct_holds) == 97 and len(recovered_list) == 1
    assert recovered_list[0]["raw_rel_path"] == "runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/raw.txt"
    worst_12num_all = max(a["max_12num_diff"] for a in all_attempts)

    # Write all-attempts.tsv (explicitly marks UNKNOWN for recovered hold duration/start/end; never repeats placeholder 0.000)
    att_hdr = [
        "pair", "arm_a", "arm_b", "workload", "pad", "attempt", "sets", "rounds", "after_self_samples",
        "hold_provenance", "rc_provenance", "utc_start", "utc_end", "dur_s", "provenance_note", "n_copy_inodes",
        "exact_over_1pct", "exact_eq_1pct", "geom_wall_ratio",
        "wall_files_ratio", "wall_files_lo", "wall_files_hi",
        "wall_rounds_ratio", "wall_rounds_lo", "wall_rounds_hi",
        "cyc_files_ratio", "cyc_files_lo", "cyc_files_hi",
        "cyc_rounds_ratio", "cyc_rounds_lo", "cyc_rounds_hi",
        "wall_us_a", "wall_us_b", "wall_us_pf_a", "wall_us_pf_b",
        "cyc_a", "cyc_b", "cu_a", "cu_b", "ck_a", "ck_b",
        "cyc_pf_a", "cyc_pf_b", "cu_pf_a", "cu_pf_b", "ck_pf_a", "ck_pf_b",
        "faults_a", "faults_b", "faults_delta",
        "faults_pf_a", "faults_pf_b", "faults_pf_delta",
        "max_12num_diff_vs_stock", "raw_rel_path", "raw_sha256",
    ]
    att_lines = ["\t".join(att_hdr)]
    for a in all_attempts:
        u_start = "UNKNOWN" if a["resumed_raw"] else a["meta_utc_start"]
        u_end = "UNKNOWN" if a["resumed_raw"] else a["meta_utc_end"]
        u_dur = "UNKNOWN" if a["resumed_raw"] else f"{a['meta_dur_s']:.3f}"
        att_lines.append("\t".join([
            a["pair"], a["arm_a"], a["arm_b"], a["workload"], f"p{a['pad']}",
            str(a["attempt"]), str(a["sets"]), str(a["rounds"]), str(a["after_self_samples"]),
            a["hold_provenance"], a["rc_provenance"], u_start, u_end, u_dur, a["provenance_note"], str(a["n_copy_inodes"]),
            str(a["exact_over_1pct"]), str(a["exact_eq_1pct"]), f"{a['geom_wall_ratio']:.15f}",
            f"{a['wall_files_ratio']:.15f}", f"{a['wall_files_lo']:.15f}", f"{a['wall_files_hi']:.15f}",
            f"{a['wall_rounds_ratio']:.15f}", f"{a['wall_rounds_lo']:.15f}", f"{a['wall_rounds_hi']:.15f}",
            f"{a['cyc_files_ratio']:.15f}", f"{a['cyc_files_lo']:.15f}", f"{a['cyc_files_hi']:.15f}",
            f"{a['cyc_rounds_ratio']:.15f}", f"{a['cyc_rounds_lo']:.15f}", f"{a['cyc_rounds_hi']:.15f}",
            f"{a['wall_us_a']:.3f}", f"{a['wall_us_b']:.3f}", f"{a['wall_us_pf_a']:.4f}", f"{a['wall_us_pf_b']:.4f}",
            f"{a['cyc_a']:.1f}", f"{a['cyc_b']:.1f}", f"{a['cu_a']:.1f}", f"{a['cu_b']:.1f}", f"{a['ck_a']:.1f}", f"{a['ck_b']:.1f}",
            f"{a['cyc_pf_a']:.2f}", f"{a['cyc_pf_b']:.2f}", f"{a['cu_pf_a']:.2f}", f"{a['cu_pf_b']:.2f}", f"{a['ck_pf_a']:.2f}", f"{a['ck_pf_b']:.2f}",
            f"{a['faults_a']:.4f}", f"{a['faults_b']:.4f}", f"{a['faults_delta']:+.4f}",
            f"{a['faults_pf_a']:.6f}", f"{a['faults_pf_b']:.6f}", f"{a['faults_pf_delta']:+.6f}",
            f"{a['max_12num_diff']:.3e}", a["raw_rel_path"], a["raw_sha256"],
        ]))
    (base / "all-attempts.tsv").write_text("\n".join(att_lines) + "\n", encoding="utf-8")

    # Write all-comparisons.tsv (80 deciding cells)
    cmp_hdr = [
        "pair", "arm_a", "arm_b", "workload", "pad",
        "first_sets", "first_wall_files", "first_over", "retested", "deciding_sets", "deciding_hold_provenance",
        "deciding_wall_files", "wall_files_lo", "wall_files_hi",
        "wall_rounds", "wall_rounds_lo", "wall_rounds_hi",
        "cyc_files", "cyc_files_lo", "cyc_files_hi",
        "cyc_rounds", "cyc_rounds_lo", "cyc_rounds_hi",
        "wall_us_pf_a", "wall_us_pf_b",
        "cyc_pf_a", "cyc_pf_b", "cu_pf_a", "cu_pf_b", "ck_pf_a", "ck_pf_b",
        "faults_a", "faults_b", "faults_delta",
        "faults_pf_a", "faults_pf_b", "faults_pf_delta",
        "decision", "exact_eq_1pct", "first_raw_rel_path", "deciding_raw_rel_path", "deciding_raw_sha256",
    ]
    cmp_lines = ["\t".join(cmp_hdr)]
    for c in all_cells:
        f1, dec = c["first"], c["dec"]
        cmp_lines.append("\t".join([
            c["pair"], c["arm_a"], c["arm_b"], c["workload"], f"p{c['pad']}",
            "2", f"{f1['geom_wall_ratio']:.15f}", str(f1["exact_over_1pct"]),
            str(c["retest"] is not None), str(dec["sets"]), dec["hold_provenance"],
            f"{dec['geom_wall_ratio']:.15f}", f"{dec['wall_files_lo']:.15f}", f"{dec['wall_files_hi']:.15f}",
            f"{dec['wall_rounds_ratio']:.15f}", f"{dec['wall_rounds_lo']:.15f}", f"{dec['wall_rounds_hi']:.15f}",
            f"{dec['cyc_files_ratio']:.15f}", f"{dec['cyc_files_lo']:.15f}", f"{dec['cyc_files_hi']:.15f}",
            f"{dec['cyc_rounds_ratio']:.15f}", f"{dec['cyc_rounds_lo']:.15f}", f"{dec['cyc_rounds_hi']:.15f}",
            f"{dec['wall_us_pf_a']:.4f}", f"{dec['wall_us_pf_b']:.4f}",
            f"{dec['cyc_pf_a']:.2f}", f"{dec['cyc_pf_b']:.2f}",
            f"{dec['cu_pf_a']:.2f}", f"{dec['cu_pf_b']:.2f}",
            f"{dec['ck_pf_a']:.2f}", f"{dec['ck_pf_b']:.2f}",
            f"{dec['faults_a']:.4f}", f"{dec['faults_b']:.4f}", f"{dec['faults_delta']:+.4f}",
            f"{dec['faults_pf_a']:.6f}", f"{dec['faults_pf_b']:.6f}", f"{dec['faults_pf_delta']:+.6f}",
            "OVER" if dec["exact_over_1pct"] else "WITHIN",
            str(dec["exact_eq_1pct"]),
            f1["raw_rel_path"], dec["raw_rel_path"], dec["raw_sha256"],
        ]))
    (base / "all-comparisons.tsv").write_text("\n".join(cmp_lines) + "\n", encoding="utf-8")

    # Compute hold duration stats STRICTLY over the 97 directly recorded holds (never including placeholder 0.0)
    durs_tiny_n2 = [a["meta_dur_s"] for a in direct_holds if a["workload"] == "tiny" and a["sets"] == 2]
    durs_tiny_n4 = [a["meta_dur_s"] for a in direct_holds if a["workload"] == "tiny" and a["sets"] == 4]
    durs_ct_n2 = [a["meta_dur_s"] for a in direct_holds if a["workload"] == "ctest220" and a["sets"] == 2]
    durs_ct_n4 = [a["meta_dur_s"] for a in direct_holds if a["workload"] == "ctest220" and a["sets"] == 4]
    max_hold = max(a["meta_dur_s"] for a in direct_holds)
    total_retests = sum(1 for c in all_cells if c["retest"] is not None)

    # Read postflight RUSAGE summary if present
    post_ok = (base / "postflight-benchpress-all32.txt").is_file()
    post_line = ""
    post_rusage = []
    if post_ok:
        cur_arm = ""
        for ln in (base / "postflight-benchpress-all32.txt").read_text(encoding="utf-8").splitlines():
            if ln.startswith("TRIAL_C_32BIN_"):
                post_line = ln
            elif ln.startswith("### "):
                cur_arm = ln.split()[1].split("@")[0]
            elif ln.strip().startswith("RUSAGE ") and cur_arm:
                kv = dict(tok.split("=", 1) for tok in ln.strip().split()[1:])
                post_rusage.append(f"`{cur_arm}`: `self_minflt={kv['self_minflt']} child_minflt={kv['child_minflt']} total_minflt={kv['total_minflt']} majflt={kv['total_majflt']}`")

    # Build clean standalone published INDEX.md
    md = [
        "# Trial C (`#7195`) — Unbatched One-Process Paired Timing Results",
        "",
        "> **Scope & status:** Completed pre-declared **research paired experiment** for `buster14a/buster#7195` (Step 1 of `#7187`), "
        "**distinct from `wf_bench --sweep`'s batched corpora and independent of PR speed qualification**. "
        "Frozen buster revision `f52284f6477a5f5e152c898d10e7bf29f80410f1`; **zero shipping edits, zero `-g` tested, "
        "zero `lower_walk_expr.c` edits, zero batched/unbatched mixing**. All `98` immutable `runs/**/raw.txt` files are preserved in Git history and indexed in `../ARCHIVED.tsv`.",
        "",
        "## 1. Pre-Declared Statistic, Estimator Formulas, Provenance & Execution Boundary",
        "",
        "- **Host & isolation:** Ryzen 7 9700X (`benchpress`), CPU 2 pinned, SMT sibling CPU 10 offline (`cpu10/online=0`, `nmi_watchdog=1`, `core-cycles=on | no SMT sibling online` verified in **all 98/98** live `wf_bench.stdout.txt` files), `SOURCE_DATE_EPOCH=1700000000`.",
        "- **Execution & lock boundary (`run_trial_c_benchpress.py`):**",
        "  1. *Before acquiring `exclusive.sh` (benchpress):* verify source binary SHA-256s; for `ctest220`, copy `4*N` non-aliased `O_EXCL` binaries (`u00..u{4N-1}`) into `/dev/shm` and verify every SHA-256 and distinct inode (`copy-inodes.json`).",
        "  2. *Inside `exclusive.sh` (benchpress, one short hold per single `(pair, workload, pad, attempt)`, never across a series, CI first):* execute ONLY stock unmodified `wf_bench_stock` (`--pair --both-orders --equalize-stack --core-cycles --out-state new --repeat 2 --reps 25 --copies N --cpu 2`).",
        "  3. *After releasing `exclusive.sh` (benchpress):* post-run validation of `raw.txt` via `wf_c_analyze.py` and `wf_bench_stock --read-raw`.",
        "  4. *Completely offline (minipc):* re-validate all `98/98` retrieved `raw.txt` files, all `98/98` live `wf_bench.stdout.txt` files, all `98/98` `locks-ledger.tsv` rows, all `ctest220` `copy-inodes.json` files, and all `97` recorded `meta.json` `cmd` arrays via `build_trial_c_report.py` + local `wf_bench_stock --read-raw`.",
        f"- **Hold accounting (`97` directly recorded holds + `1` recovered stream = `98` verified sample streams):**",
        f"  - **`97` `DIRECT_HOLD` live holds** (directly recorded `utc_start`, `utc_end`, `dur_s`, `rc=0`, exact `cmd`; `0` failed holds; max recorded hold `{max_hold:.3f}s` vs 120s cap: "
        f"`tiny` N=2 (`39` holds) `{min(durs_tiny_n2):.3f}–{max(durs_tiny_n2):.3f}s`, N=4 (`2` holds) `{min(durs_tiny_n4):.3f}–{max(durs_tiny_n4):.3f}s`; "
        f"`ctest220` N=2 (`40` holds) `{min(durs_ct_n2):.3f}–{max(durs_ct_n2):.3f}s`, N=4 (`16` holds) `{min(durs_ct_n4):.3f}–{max(durs_ct_n4):.3f}s`).",
        "  - **`1` `RECOVERED_RAW_NO_HOLD_TIMER` stream** (`runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/raw.txt`, never counted as a new run or a measured hold duration): initial `N=2` duplicate-control raw stream completed on `benchpress`, then hit the pre-fix `wf_c_analyze.py` rounds-SE validation error before `meta.json`/`locks-ledger.tsv` were written; `dur_s` and `utc_start`/`utc_end` are **UNKNOWN** (the `0.0`/`0.000` in untouched `meta.json`/`locks-ledger.tsv` is a placeholder, NOT a measured zero or claimed `0.6s`), `rc` is `INFERRED_0`, and `cmd` was not persisted. That stream gave `q = 1.013332225093378 > 1.01` and triggered the healthy directly recorded `N=4` retest (`attempt-2-n4`, `dur_s=0.682`, `0.998165081468271` `WITHIN`). Full provenance and verbatim pre-fix error output: [`AUDIT-NOTE-RECOVERED-P0-TINY.md`](AUDIT-NOTE-RECOVERED-P0-TINY.md).",
        "- **Exact tools (frozen unmodified):**",
        f"  - `wf_bench_stock`: `sha256={WF_BENCH_SHA}`",
        f"  - `wf_c_launch_timed` (reviewed C launcher, unbatched `ctest220` only): `sha256={LAUNCHER_SHA}` (`--expect-count 220 --expect-list-sha256 {LIST_BP_SHA} --out '{{out}}' --keep-last --prefix no/cc --pad-ptrs 2/1 --pad-bytes 40/37`, zero `--verify`/`--report-rusage` during timing, launcher overhead kept raw with zero `/bin/true` subtraction).",
        "- **Exact estimator & variance formulas (`wf_c_analyze.py`, matching frozen `src/buster/tools/dev/bench.c`):**",
        "  - *Between-files (wall & cycles):* for each file (`A1, B1, B2, A2`) in each order (`F, R`) and set `s in 0..N-1`, take the odd-`R` (`R=25`) after-self median (`4N` medians per side). Per-set log contrast `z_s = 0.5 * (c_{F,s} + c_{R,s})` where `c = 0.5 * (log(B1) + log(B2) - log(A1) - log(A2))`. Mean `zbar = sum(z_s)/N`, SE `sqrt(sum((z_s - zbar)^2) / (N*(N-1)))`, two-sided 95% Student-t (`df = N - 1`, `t_{0.975,1}` or `t_{0.975,3}`), exponentiated endpoints.",
        "  - *Between-rounds (wall & cycles):* for each counted round `r = 1..25`, average the half-log contrasts across both orders and all `N` sets (`d_r`). Sort the `n = 25` round contrasts in ascending order `d_(1) <= ... <= d_(25)` (1-indexed order statistics). Apply a two-sided 20% trim (`k = 5`, retained count `m = 15`, `df = 14`): the **lowest retained value is the 6th order statistic `d_(6)`** (0-indexed `s[5]`) and the **highest retained value is the 20th order statistic `d_(20)`** (0-indexed `s[19]`). Winsorize the 5 lowest (`d_(1)..d_(5)`) to `d_(6)` and the 5 highest (`d_(21)..d_(25)`) to `d_(20)`, compute `ssw = sum((w_i - wmean)^2)` across all `n = 25` Winsorized values, and Tukey-McLaughlin SE `sqrt(ssw / (n - 1)) * sqrt(n) / m` (exact match to `src/buster/tools/dev/bench.c:1361-1393`, `wfb_trimmed_log_ci`), two-sided 95% Student-t (`df = 14`), exponentiated endpoints.",
        "  - *Retest & `#7187` wall criterion (wall time between-files ONLY):* let `PA` and `PB` be the exact integer products of the `4N` per-side odd-`R` after-self wall medians. Retest with wholly fresh `N=4` sets × 25 rounds **if and only if** `PB * 100^8 > PA * 101^8` at `N=2` (exact equality passes without retest; no tolerance; cycles and between-rounds never gate retests). Final wall criterion: worst (max) across all 8 placements of the deciding unrounded between-files wall ratio vs `1.01` (`exact equality passes`).",
        "  - *12-number cross-check precision:* all `98 × 12 = 1,176` printed 6-decimal numbers (`6` time + `6` cycles, both live `wf_bench.stdout.txt` and stock `wf_bench_stock --read-raw`, matching each other verbatim) agree with `wf_c_analyze.py` within half-ULP (`<= 5e-7`; observed worst `|diff| = " + f"{worst_12num_all:.3e}" + "`).",
        "- **Page-fault definition & `#7187` no-additional-page-faults criterion:**",
        "  - Frozen `wf_bench` (`src/buster/tools/dev/bench.c:655`) records `faults = ru.ru_minflt + ru.ru_majflt` (total page faults; **not** separated into minor vs major inside timed `raw.txt`). Individual `minflt` vs `majflt` counts exist ONLY in the separate non-timed launcher `RUSAGE_SELF`/`RUSAGE_CHILDREN` controls (`preflight-benchpress-all32.txt` and `postflight-benchpress-all32.txt`, all `majflt=0`).",
        "  - On the same decided sample, per-side page faults are the mean of the `4N` per-side after-self medians (for `ctest220`, reported both as 220-file total and `/ 220` per-file). Per-cell delta (`B - A`), 8-pad mean delta, and 8-pad worst (`max`) delta are reported separately against `#7187`'s **no additional page faults** criterion (zero invented fault tolerance).",
        "- **Row & path conventions:** `all-attempts.tsv` has `98` rows (`1` per attempt, including `after_self_samples`, `hold_provenance`, `rc_provenance`, `max_12num_diff_vs_stock`, and `raw_rel_path`); `all-comparisons.tsv` has `80` rows (`1` per `(pair, workload, pad)` deciding cell, including `first_raw_rel_path` and `deciding_raw_rel_path`). Raw job artifacts live at `runs/<pair>/<workload>/p<pad>/attempt-<k>-n<N>/{raw.txt,wf_bench.stdout.txt,wf_bench.stderr.txt,meta.json}` (plus `copy-inodes.json` for `ctest220`). 15-decimal values are computed from exact integer raw medians before display rounding.",
        "",
        "## 2. Executive Summary — `tiny_int_x.c` (Direct, Zero Wrapper, 1 Process)",
        "",
        "| Pair (B / A) | Role | Retests | Wall Over 1% | Worst 8-pad Wall Files (unrounded) | Wall Files [min..max] | Wall Rounds [min..max] | Cycles Files [min..max] | Cycles Rounds [min..max] | Page Faults Δ Mean | Page Faults Δ Worst | Wall Gate (`<=1.01`) |",
        "|---|---|---:|---:|---:|---|---|---|---|---:|---:|---|",
    ]

    def add_exec_rows(wl: str) -> None:
        is_ct = wl == "ctest220"
        for pair_key, arm_a, arm_b, desc in PAIRS:
            cells = [c for c in all_cells if c["pair"] == pair_key and c["workload"] == wl]
            retests = sum(1 for c in cells if c["retest"] is not None)
            overs = sum(1 for c in cells if c["dec"]["exact_over_1pct"])
            w_f = [c["dec"]["geom_wall_ratio"] for c in cells]
            w_r = [c["dec"]["wall_rounds_ratio"] for c in cells]
            c_f = [c["dec"]["cyc_files_ratio"] for c in cells]
            c_r = [c["dec"]["cyc_rounds_ratio"] for c in cells]
            df_tot = [c["dec"]["faults_delta"] for c in cells]
            df_pf = [c["dec"]["faults_pf_delta"] for c in cells]
            max_w = max(w_f)
            worst_pad = cells[w_f.index(max_w)]["pad"]
            wall_verdict = f"FAIL ({overs}/8 OVER)" if overs > 0 else "PASS (0/8 OVER)"
            if is_ct:
                flt_mean_s = f"{sum(df_tot)/8:+.2f} ({sum(df_pf)/8:+.3f}/f)"
                flt_worst_s = f"{max(df_tot):+.2f} ({max(df_pf):+.3f}/f)"
            else:
                flt_mean_s = f"{sum(df_tot)/8:+.3f}"
                flt_worst_s = f"{max(df_tot):+.3f}"
            md.append(
                f"| `{pair_key}` (`{arm_b}/{arm_a}`) | {desc} | {retests}/8 | {overs}/8 | "
                f"`{max_w:.9f}` (`p{worst_pad}`) | `{min(w_f):.6f}..{max(w_f):.6f}` | "
                f"`{min(w_r):.6f}..{max(w_r):.6f}` | `{min(c_f):.6f}..{max(c_f):.6f}` | "
                f"`{min(c_r):.6f}..{max(c_r):.6f}` | `{flt_mean_s}` | `{flt_worst_s}` | **{wall_verdict}** |"
            )

    add_exec_rows("tiny")
    md.extend([
        "",
        "## 3. Executive Summary — Unbatched `ctest220` (220 Fresh Processes via `wf_c_launch_timed`, Launcher Included)",
        "",
        "> **Never mixed with batched `wf_bench --sweep` `ctest220`.** Launcher overhead (`wf_c_launch_timed`) is kept raw in both arms (no `/bin/true` subtraction). Page faults are `ru_minflt + ru_majflt` (`220-file total (per-file = total/220)`).",
        "",
        "| Pair (B / A) | Role | Retests | Wall Over 1% | Worst 8-pad Wall Files (unrounded) | Wall Files [min..max] | Wall Rounds [min..max] | Cycles Files [min..max] | Cycles Rounds [min..max] | Page Faults Δ Mean | Page Faults Δ Worst | Wall Gate (`<=1.01`) |",
        "|---|---|---:|---:|---:|---|---|---|---|---:|---:|---|",
    ])
    add_exec_rows("ctest220")
    md.extend([
        "",
        "### Key Attribution Observations (Measured Only; No Extrapolation to Batched `--sweep`, `-g`, or Cross-Binary Copy Variance Bounds)",
        "",
        "- **Identical duplicate control (`1-c2v2-vs-c2v2`):** Observed reference on `C2v2` against its own fresh copies (note: does **not** establish an upper bound on copy-to-copy variance across different binaries). On `tiny`, `p0` had `N=2` `1.013332` (`RECOVERED_RAW_NO_HOLD_TIMER`), which resolved to `0.998165` on its mandatory `DIRECT_HOLD` `N=4` retest (`0/8` OVER; page-fault Δ `+0.00..+0.12`). On unbatched `ctest220`, `0/8` retests and `0/8` OVER (`0.996500..1.000706`; page-fault Δ `-1.00..+1.25` = `-0.005..+0.006`/file).",
        "- **`tiny_int_x.c` (1 process, direct):** All 5 pairs satisfy the worst-placement `<= 1.01` wall criterion (`0/8` OVER; `5-c2v2-vs-c1v2 p2640` retested `1.011930 -> 0.997285`). Total page faults (`ru_minflt + ru_majflt`) stay at `44.00` (`2-c2v2-vs-a6`: `+0.000` across all 8 pads; worst across all non-control pairs `+0.250` on `5-c2v2-vs-c1v2 p0`, `43.75 -> 44.00`).",
        "- **Unbatched `ctest220` wall & `#7187` page-fault attribution:**",
        "  - **Overall (`2-c2v2-vs-a6`):** **FAILS `#7187` worst-placement wall criterion on 8/8 pads** (`1.019848..1.033203` after `N=4` retest; cycles `1.019879..1.033232`) AND **violates `#7187`'s no-additional-page-faults criterion** with `+446.05` mean / `+488.62` worst page faults per 220 files (`+2.027` mean / `+2.221` worst per file).",
        "  - **Step 1 (`3-c0-vs-a6`, dormant optimizer linked in):** **FAILS `#7187` worst-placement wall criterion on 8/8 pads** (`1.014163..1.029962` after `N=4` retest) AND **violates no-additional-page-faults** with `+383.42` mean / `+423.50` worst page faults (`+1.743` mean / `+1.925` worst per file), accounting for most of both the wall slowdown and extra page faults of `C2v2`.",
        "  - **Step 2 (`4-c1v2-vs-c0`, zero-copy `'cc'` dispatch):** **PASSES worst-placement wall criterion on 8/8 pads** (`0.995077..1.006248`, `0/8` retests); observed page-fault Δ is `-2.05` mean, ranging `-14.00` (`p3168`) to `+1.25` (`p1584`, `+0.006`/file).",
        "  - **Step 3 (`5-c2v2-vs-c1v2`, `#7014 buster-ld` linked in behind `ld`):** **PASSES worst-placement wall criterion (`<= 1.01` between-files) on 8/8 pads** (`1.002625..1.009136`, `0/8` retests; note `p0` shows an honest estimator divergence: `between-files 1.009136 [1.0082, 1.0101]` vs `between-rounds 1.010444 [1.0091, 1.0118]`), **BUT violates `#7187`'s no-additional-page-faults criterion across all 8/8 pads** (`+64.22` mean / `+66.88` worst = `+0.292` mean / `+0.304` worst page faults per file; min `+62.00`).",
        "  - **Stepwise fault additivity:** Step 1 (`+383.42`) + Step 2 (`-2.05`) + Step 3 (`+64.22`) = `+445.59` page faults/220f, matching directly measured overall `2-c2v2-vs-a6` (`+446.05`) within `0.46` faults (and consistent with the separate non-timed `p0` `RUSAGE` controls where `majflt=0`: preflight `+383 - 10 + 76 = +449`, postflight `+398 - 2 + 63 = +459`).",
        "",
        "## 4. Per-Pair Detailed 8-Pad Tables (Deciding Sample; Both Between-Files and Between-Rounds 95% Log CIs)",
        "",
    ])

    for pair_key, arm_a, arm_b, desc in PAIRS:
        md.append(f"### `{pair_key}` — `{arm_b} / {arm_a}` ({desc})")
        md.append("")
        for wl in WORKLOADS:
            cells = [c for c in all_cells if c["pair"] == pair_key and c["workload"] == wl]
            wl_lbl = "`tiny_int_x.c` (1 process, direct)" if wl == "tiny" else "unbatched `ctest220` (220 processes via `wf_c_launch_timed`; per-file = total/220)"
            md.append(f"#### {wl_lbl}")
            md.append("")
            if wl == "tiny":
                md.append("| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us (A / B) | Cycles (A / B) | User / Kern Cyc (A → B) | Page Faults (A / B, Δ) | Wall Verdict |")
                md.append("|---|---:|---:|---|---|---|---|---|---|---|---|---|")
            else:
                md.append("| Pad | N1 (`N=2`) | Dec N | Wall Files [95% CI] | Wall Rounds [95% CI] | Cycles Files [95% CI] | Cycles Rounds [95% CI] | Wall us/f (A / B) | Cyc/f (A / B) | User/f → Kern/f (A → B) | Page Faults tot (Δ, Δ/f) | Wall Verdict |")
                md.append("|---|---:|---:|---|---|---|---|---|---|---|---|---|")
            for c in cells:
                f1, dec = c["first"], c["dec"]
                verdict = "**OVER**" if dec["exact_over_1pct"] else "WITHIN"
                wf_s = f"`{dec['geom_wall_ratio']:.6f}` [`{dec['wall_files_lo']:.4f}`, `{dec['wall_files_hi']:.4f}`]"
                wr_s = f"`{dec['wall_rounds_ratio']:.6f}` [`{dec['wall_rounds_lo']:.4f}`, `{dec['wall_rounds_hi']:.4f}`]"
                cf_s = f"`{dec['cyc_files_ratio']:.6f}` [`{dec['cyc_files_lo']:.4f}`, `{dec['cyc_files_hi']:.4f}`]"
                cr_s = f"`{dec['cyc_rounds_ratio']:.6f}` [`{dec['cyc_rounds_lo']:.4f}`, `{dec['cyc_rounds_hi']:.4f}`]"
                n1_tag = f"`{f1['geom_wall_ratio']:.6f}`*" if f1["resumed_raw"] else f"`{f1['geom_wall_ratio']:.6f}`"
                if wl == "tiny":
                    w_us = f"`{dec['wall_us_a']:.1f}` / `{dec['wall_us_b']:.1f}`"
                    cyc_s = f"`{dec['cyc_a']/1e3:.1f}k` / `{dec['cyc_b']/1e3:.1f}k`"
                    uk_s = f"u `{dec['cu_a']/1e3:.1f}k→{dec['cu_b']/1e3:.1f}k`; k `{dec['ck_a']/1e3:.1f}k→{dec['ck_b']/1e3:.1f}k`"
                    flt_s = f"`{dec['faults_a']:.2f}` / `{dec['faults_b']:.2f}` (`{dec['faults_delta']:+.2f}`)"
                else:
                    w_us = f"`{dec['wall_us_pf_a']:.2f}` / `{dec['wall_us_pf_b']:.2f}`"
                    cyc_s = f"`{dec['cyc_pf_a']/1e3:.1f}k` / `{dec['cyc_pf_b']/1e3:.1f}k`"
                    uk_s = f"u `{dec['cu_pf_a']/1e3:.1f}k→{dec['cu_pf_b']/1e3:.1f}k`; k `{dec['ck_pf_a']/1e3:.1f}k→{dec['ck_pf_b']/1e3:.1f}k`"
                    flt_s = f"`{dec['faults_a']:.1f}`/`{dec['faults_b']:.1f}` (`{dec['faults_delta']:+.2f}`, `{dec['faults_pf_delta']:+.3f}/f`)"
                md.append(
                    f"| `p{c['pad']}` | {n1_tag} | `{dec['sets']}` | {wf_s} | {wr_s} | {cf_s} | {cr_s} | {w_us} | {cyc_s} | {uk_s} | {flt_s} | {verdict} |"
                )
            if pair_key == "1-c2v2-vs-c2v2" and wl == "tiny":
                md.append("")
                md.append("\\* `1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2` is the `RECOVERED_RAW_NO_HOLD_TIMER` initial stream (decided by healthy `DIRECT_HOLD` `attempt-2-n4`); see `AUDIT-NOTE-RECOVERED-P0-TINY.md`.")
            md.append("")

    md.extend([
        "## 5. Verification, Preflight, Postflight, Placement & Offline Fault Controls",
        "",
        "- **32-binary immutable manifest:** `bins32-manifest.tsv` (verified bit-for-bit against published `sweeps-a/1-a4r-vs-a6/bins16-sha256.txt`, `trial-c/bins-sha256sums.txt`, and `known-arms-registry.tsv`; zero-copy `wf_cc_main` `sub $0xd8,%rsp` confirmed on all 16 `C1v2`/`C2v2` binaries; old `stack_argv[256]` absent).",
        "- **8-pad placement checks (`placements-all32.txt`):** ALL 5/5 PASS (`A6_fresh` 7/7 direct via stock `wf_bench_stock`; `C0`, `C1v2`, `C2v2` 10/10 opt+direct via `wf_bench_trial_a`; `C2v2` 8/8 linker via stock `wf_bench_stock --linker`).",
        "- **Offline fault & regression controls (`test_trial_c_faults.py` -> `fault-controls-proof.txt`):** ALL PASS (strictly synthetic/throwaway, never mixed into measurements):",
        "  - `F1`: equal-output `u00`/`u01` swap (`A6_fresh` vs `C0`) refused on SHA-256 identity.",
        "  - `F2a`/`F2b`: 4-set-for-2-set substitution and single dropped `state=self` sample (with intact or forged footer) refused by both `wf_c_analyze.py` and stock `wf_bench_stock --read-raw`.",
        "  - `F3a`/`F3b`: all-constant `N=2` `R=25` boundary fixtures — `101000040/100000000 = 1.0100004` (prints `1.010000`) -> `PB*100^8 > PA*101^8` OVER / retest required; exact `101000000/100000000 = 1.0100000` -> `PB*100^8 == PA*101^8` WITHIN / no retest.",
        "  - `F4a`/`F4b`/`F4c` (Astra nonconstant `N=2` `R=25` oracle): reproduces pre-fix wrong rounds bounds (`time [0.968752, 1.050972]`, `cycles [0.994325, 1.035409]`) and proves both are caught (`|diff|=5.517e-4`, `2.818e-4 > 5e-7`); proves the old 2-point cycles-only check would have missed a cycles-CI-only error while the tightened 12-number half-ULP check catches it; proves BOTH post-fix `wf_c_analyze.py` AND stock `wf_bench_stock --read-raw` match all 12 oracle numbers verbatim at 6 decimals (`time files 1.009950 [0.890558, 1.145349]`, `rounds 1.009025 [0.969304, 1.050374]`; `cycles files 1.014889 [0.841129, 1.224545]`, `rounds 1.014659 [0.994607, 1.035116]`; `exact_over_1pct=False`, NO wall retest).",
        "- **Inputs & object digests (identical across `minipc` preflight, `benchpress` preflight, `benchpress` postflight, and `counts-live`):**",
        f"  - `tiny_int_x.c` (7 B): `{TINY_SRC_SHA}` → `tiny_int_x.o` (1,024 B): `{TINY_OBJ_SHA}`",
        f"  - `ctest220` content+order (220 units): `{CONTENT_SHA}`; `benchpress` pinned list: `{LIST_BP_SHA}` → aggregate 220 objects (460,808 B): `{CTEST_AGG_SHA}`; `--keep-last` `00220.o` (1,800 B): `{CTEST_LAST_SHA}`",
        "- **Exhaustive 32-binary × 221-compile (`7,072` compiles) preflight & postflight:**",
        "  - `minipc` preflight (`preflight-minipc-all32.txt`): `32/32` binaries, `7,072/7,072` exact ELF objects, exact child stack parity `stack_ptrs=11 stack_bytes=246`, omitted `'cc'` refused on `C1v2`/`C2v2` (`rc=1`, no object).",
        "  - `benchpress` preflight (`preflight-benchpress-all32.txt` + `preflight-benchpress-hold.log`): `32/32` binaries, `7,072/7,072` exact ELF objects, exact child stack parity `stack_ptrs=11 stack_bytes=278`, separate non-timed launcher `RUSAGE_SELF`/`RUSAGE_CHILDREN` controls (`A6_fresh`: `self_minflt=67 child_minflt=11351 total_minflt=11418 majflt=0`; `C0`: `69/11732/11801/0`; `C1v2`: `68/11723/11791/0`; `C2v2`: `70/11797/11867/0`).",
        f"  - `benchpress` postflight (`postflight-benchpress-all32.txt` + `postflight-benchpress-hold.log`): `{post_line if post_line else 'PENDING'}`"
        + (f"; separate non-timed launcher `RUSAGE_SELF`/`RUSAGE_CHILDREN` controls ({'; '.join(post_rusage)})." if post_rusage else "."),
        "- **Path anonymization in published record:** All `98` archived `runs/**/raw.txt` files, all `98` `wf_bench.stdout.txt`/`wf_bench.stderr.txt`, all `56` `copy-inodes.json`, all `80` `decision.json`, `runs/locks-ledger.tsv`, and `runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2/meta.json` contain zero private paths and are published byte-for-byte unmodified. The `97` `DIRECT_HOLD` `runs/**/meta.json` `cmd` arrays and `preflight/postflight-benchpress-hold.log` redact the `benchpress` home staging prefix to `<STAGE>`, and `bins32-manifest.tsv` redacts the local scratch root to `<WORK>` (pre- vs post-anonymization metadata hashes documented in `AUDIT-NOTE-RECOVERED-P0-TINY.md`).",
        "",
        "## 6. Representative Parameterized Execution & Published Offline Replay Recipes",
        "",
        "- **Fixed environment & arm-prefix rules:** Every live hold ran with `SOURCE_DATE_EPOCH=1700000000` exported to the child, `--cpu 2` pinned on the 9700X with SMT sibling CPU 10 offline, `--equalize-stack`, `--core-cycles`, `--out-state new`, `--repeat 2`, `--reps 25`, and NO explicit `-O` flag. Arms `A6_fresh` and `C0` (`A4R`) take NO subcommand prefix (`--prefix no`, `--pad-ptrs 2 --pad-bytes 40` in `wf_c_launch_timed`); arms `C1v2` and `C2v2` take literal `argv[1]=\"cc\"` (`--prefix cc`, `--pad-ptrs 1 --pad-bytes 37` in `wf_c_launch_timed`). For `ctest220`, `wf_c_launch_timed` sits in the command slot of `A1`/`B1`/`B2`/`A2` (not wrapping `wf_bench`), spawning `220` fresh compiler processes from `--copy-bin-dir <SHM_U>` (`u00..u{4N-1}` verified before lock) and writing the 220th object to `{out}` via `--out '{out}' --keep-last`.",
        "",
        "```sh",
        "# 1. Retrieve all 98 immutable sweeps-c raw.txt files from ../ARCHIVED.tsv into a clean working copy:",
        "#    Run from <RECORD>/sweeps-c inside a clone of buster14a/buster-performance:",
        "#    (ARCHIVED.tsv columns: path, bytes, git_blob_sha1, commit)",
        "awk -F'\\t' '!/^#/ && $1 ~ /^sweeps-c\\//' ../ARCHIVED.tsv | while IFS=$'\\t' read -r rel bytes blob commit; do",
        "  out=\"${rel#sweeps-c/}\"",
        "  mkdir -p \"$(dirname \"$out\")\"",
        "  git show \"${commit}:docs/measurements/one-engine-trials-7195-2026-12-31/${rel}\" > \"$out\"",
        "  test \"$(git hash-object \"$out\")\" = \"$blob\"",
        "done",
        "sed -n '/^## Archived files/,$p' sha256sums.txt | grep -E '^[0-9a-f]{64}  ' | sha256sum -c -",
        "",
        "# 2. Offline full-precision re-verification of all 98 retrieved raw streams, live stdouts, ledger, and tables:",
        "#    (Run from <RECORD>/sweeps-c; pass explicit path to frozen unmodified wf_bench_stock)",
        "python3 -B build_trial_c_report.py \\",
        "  --base-dir . \\",
        "  --stock-wf-bench <WF_BENCH_STOCK>",
        "",
        "# 3. Offline fault & Astra nonconstant oracle regression checks (throwaway /tmp only):",
        "python3 -B test_trial_c_faults.py \\",
        "  --stock-wf-bench <WF_BENCH_STOCK> \\",
        "  --bin-a6 <A6_P0_BIN> --bin-c0 <C0_P0_BIN> \\",
        "  --out /tmp/trial-c-fault-controls-check.txt",
        "",
        "# 4. Representative live benchpress direct tiny_int_x.c hold (e.g., 2-c2v2-vs-a6: A6_fresh [no prefix] vs C2v2 [argv[1]=cc]):",
        f"SOURCE_DATE_EPOCH={EPOCH} EXCLUSIVE_OWNER=neon-7195 \\",
        "  EXCLUSIVE_TITLE='buster #7195 Trial C 2-c2v2-vs-a6 tiny p<PAD> n<N>' \\",
        "  EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7195 \\",
        "  ~/buster-fast-bench/exclusive.sh \\",
        "  <WF_BENCH_STOCK> --pair --both-orders --equalize-stack --core-cycles \\",
        "    --out-state new --repeat 2 --reps 25 --copies <N> --cpu 2 \\",
        "    --copy-dir <SHM_CP> --raw <RAW_OUT> -- \\",
        "    A1 <A6_BIN> -c <TINY_C> -o '{out}' ::: \\",
        "    B1 <C2V2_BIN> cc -c <TINY_C> -o '{out}' ::: \\",
        "    B2 <C2V2_BIN> cc -c <TINY_C> -o '{out}' ::: \\",
        "    A2 <A6_BIN> -c <TINY_C> -o '{out}'",
        "",
        "# 5. Representative live benchpress unbatched ctest220 hold (e.g., 2-c2v2-vs-a6; 4*N O_EXCL copies in <SHM_U> verified pre-lock):",
        f"SOURCE_DATE_EPOCH={EPOCH} EXCLUSIVE_OWNER=neon-7195 \\",
        "  EXCLUSIVE_TITLE='buster #7195 Trial C 2-c2v2-vs-a6 ctest220 p<PAD> n<N>' \\",
        "  EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/7195 \\",
        "  ~/buster-fast-bench/exclusive.sh \\",
        "  <WF_BENCH_STOCK> --pair --both-orders --equalize-stack --core-cycles \\",
        "    --out-state new --repeat 2 --reps 25 --copies <N> --cpu 2 \\",
        "    --copy-dir <SHM_CP> --raw <RAW_OUT> -- \\",
        "    A1 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \\",
        f"       --expect-list-sha256 {LIST_BP_SHA} --expect-count 220 \\",
        "       --out '{out}' --keep-last --prefix no --pad-ptrs 2 --pad-bytes 40 ::: \\",
        "    B1 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \\",
        f"       --expect-list-sha256 {LIST_BP_SHA} --expect-count 220 \\",
        "       --out '{out}' --keep-last --prefix cc --pad-ptrs 1 --pad-bytes 37 ::: \\",
        "    B2 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \\",
        f"       --expect-list-sha256 {LIST_BP_SHA} --expect-count 220 \\",
        "       --out '{out}' --keep-last --prefix cc --pad-ptrs 1 --pad-bytes 37 ::: \\",
        "    A2 <WF_C_LAUNCH_TIMED> --copy-bin-dir <SHM_U> --list <CTEST_LIST> \\",
        f"       --expect-list-sha256 {LIST_BP_SHA} --expect-count 220 \\",
        "       --out '{out}' --keep-last --prefix no --pad-ptrs 2 --pad-bytes 40",
        "```",
        "",
    ])
    (base / "INDEX.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    print(
        f"TRIAL_C_REPORT_OK: {len(all_cells)} comparisons, {len(all_attempts)} verified streams "
        f"({len(direct_holds)} DIRECT_HOLD + {len(recovered_list)} RECOVERED_RAW_NO_HOLD_TIMER), "
        f"retests={total_retests}, max_direct_hold={max_hold:.3f}s, "
        f"worst_12num_diff_vs_stock={worst_12num_all:.3e} (<=5e-7)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
