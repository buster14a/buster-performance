#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Replayable offline fault controls for build_sweeps_index.py (throwaway synthetic data ONLY; zero real data mutated)."""
import argparse
import hashlib
import importlib.util
import shutil
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("build_sweeps_index", str(HERE / "build_sweeps_index.py"))
bsi = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bsi)


def make_synthetic_raw(path: Path, sweep_id: str, cell_name: str, copies: int, rounds: int, main_ns: int, head_ns: int, corrupt_pred: bool = False):
    units = 4 * copies
    slots = 2 * units
    lines = []
    # first block
    for i in range(units):
        lbl = bsi.LABELS[i % 4]
        cpy = i // 4
        w = head_ns if lbl in ("head", "head-again") else main_ns
        lines.append(f"first label={lbl} wall_ns={w} faults=100 copy={cpy}")
    # warmup round=0
    for slot in range(slots):
        u = bsi.pair_order_sweep(slot, 2, True)
        pu = (units - 1) if slot == 0 else bsi.pair_order_sweep(slot - 1, 2, True)
        lbl = bsi.LABELS[u % 4]
        plbl = bsi.LABELS[pu % 4]
        st = "self" if (slot % 2 != 0) else "other"
        w = head_ns if lbl in ("head", "head-again") else main_ns
        lines.append(f"warmup round=0 slot={slot} label={lbl} prev={plbl} state={st} wall_ns={w} faults=100 rss_kb=1000 copy={u // 4} prev_copy={pu // 4}")
    # sample rounds 1..rounds
    for r in range(1, rounds + 1):
        for slot in range(slots):
            u = bsi.pair_order_sweep(slot, 2, True)
            pslot = (slots - 1) if slot == 0 else (slot - 1)
            pu = bsi.pair_order_sweep(pslot, 2, True)
            lbl = bsi.LABELS[u % 4]
            plbl = bsi.LABELS[pu % 4]
            if corrupt_pred and r == 2 and slot == 3:
                plbl = "main" if plbl != "main" else "head"
            st = "self" if (slot % 2 != 0) else "other"
            w = head_ns if lbl in ("head", "head-again") else main_ns
            lines.append(f"sample round={r} slot={slot} label={lbl} prev={plbl} state={st} wall_ns={w} faults=100 rss_kb=1000 copy={u // 4} prev_copy={pu // 4}")
    lines.append(f"complete sweep={sweep_id} cell={cell_name} copies={copies} order=alternating-sets rounds={rounds}")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def build_synth_sweep(base_dir: Path, corpus: str, pad0_main: int, pad0_head: int, write_retest: bool, stale_pass_report: bool = False) -> tuple[Path, str]:
    sdir = base_dir
    raw = sdir / "results/raw"
    raw.mkdir(parents=True, exist_ok=True)
    man_txt = f"sweep-v2 {corpus} buster-cc -O0 buster-cc -O0 aaaa1111 bbbb2222\n"
    (sdir / "manifest").write_text(man_txt, encoding="utf-8")
    man_id = hashlib.sha256(man_txt.encode()).hexdigest()[:16]
    for p in bsi.PADS:
        m_ns = pad0_main if p == "0" else 100000000
        h_ns = pad0_head if p == "0" else 100000000
        make_synthetic_raw(raw / f"p{p}-{corpus}.raw", man_id, f"p{p}-{corpus}", 2, 25, m_ns, h_ns)
        if p == "0" and write_retest:
            make_synthetic_raw(raw / f"p0-{corpus}-again.raw", man_id, f"p0-{corpus}-again", 4, 25, m_ns, h_ns)
    if stale_pass_report:
        pads_row = " | ".join(["1.0000"] * 8)
        (sdir / "report-final.txt").write_text(
            f"# key=synth utc=2027-01-01T00:00:00Z rc=0\n"
            f"`buster-cc -O0` (`wf_bench --sweep`, `{man_id}`, diagnostic only):\n"
            f"| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |\n"
            f"| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |\n"
            f"| {corpus} | {pads_row} | **1.0000** | 1.0000 | 1.0000 | 0.00% |\n",
            encoding="utf-8",
        )
    return sdir, man_id


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--sweeps-dir", type=Path, default=HERE)
    ap.add_argument("--out", type=Path, default=None)
    args = ap.parse_args()
    out_lines = [
        "# Offline Fault Controls for build_sweeps_index.py (Throwaway Synthetic Directories ONLY)",
        "",
    ]
    with tempfile.TemporaryDirectory(prefix="sweeps_idx_faults_") as td:
        td_p = Path(td)

        # Control 1a: Exact 101004000 / 100000000 = 1.01004 (prints 1.0100 at 4 decimals) -> OVER (rc=1) with required retest!
        d1a, _ = build_synth_sweep(td_p / "f1a_over_101004", "sqlite3", 100000000, 101004000, write_retest=True)
        res1a = bsi.verify_sweep_dir(d1a, "f1a_over_101004", ["sqlite3"], require_metadata=False)
        p0_1a = res1a["cells"][0]
        assert f"{p0_1a['deciding']['ratio']:.4f}" == "1.0100", "Expected 4-decimal display 1.0100"
        assert p0_1a["retested"] and p0_1a["over"] and res1a["computed_rc"] == 1 and res1a["over_n"] == 1
        out_lines.append(
            f"[PASS] F1a_unrounded_1_01004_OVER: display={p0_1a['deciding']['ratio']:.4f} exact={p0_1a['deciding']['ratio']:.15f} "
            f"retested={p0_1a['retested']} over={p0_1a['over']} computed_rc={res1a['computed_rc']} (NOT fooled by 1.0100 print!)"
        )

        # Control 1b: Exact 101000000 / 100000000 = 1.010000000 -> WITHIN (rc=0) WITHOUT retest!
        d1b, _ = build_synth_sweep(td_p / "f1b_exact_101000", "sqlite3", 100000000, 101000000, write_retest=False)
        res1b = bsi.verify_sweep_dir(d1b, "f1b_exact_101000", ["sqlite3"], require_metadata=False)
        p0_1b = res1b["cells"][0]
        assert (not p0_1b["retested"]) and (not p0_1b["over"]) and res1b["computed_rc"] == 0 and res1b["over_n"] == 0
        out_lines.append(
            f"[PASS] F1b_exact_1_010000000_WITHIN: display={p0_1b['deciding']['ratio']:.4f} exact={p0_1b['deciding']['ratio']:.15f} "
            f"retested={p0_1b['retested']} over={p0_1b['over']} computed_rc={res1b['computed_rc']} (exact 1.01 passes without retest)"
        )

        # Fault 2: Remove ONLY required retest raw while keeping stale passing report-final.txt -> MUST REFUSE!
        d2, _ = build_synth_sweep(td_p / "f2_missing_retest", "sqlite3", 100000000, 101004000, write_retest=False, stale_pass_report=True)
        try:
            bsi.verify_sweep_dir(d2, "f2_missing_retest", ["sqlite3"], require_metadata=False)
            raise AssertionError("Fault 2 ESCAPED: missing required retest with stale pass report was not rejected!")
        except ValueError as e:
            assert "MISSING REQUIRED RETEST" in str(e)
            out_lines.append(f"[PASS] F2_missing_retest_with_stale_pass_report_REFUSED: {e}")

        # Fault 3a: Corrupted #7192 predecessor chain on one sample row -> MUST REFUSE!
        d3a, mid3a = build_synth_sweep(td_p / "f3a_bad_pred", "sqlite3", 100000000, 100000000, write_retest=False)
        make_synthetic_raw(d3a / "results/raw/p0-sqlite3.raw", mid3a, "p0-sqlite3", 2, 25, 100000000, 100000000, corrupt_pred=True)
        try:
            bsi.verify_sweep_dir(d3a, "f3a_bad_pred", ["sqlite3"], require_metadata=False)
            raise AssertionError("Fault 3a ESCAPED: corrupted predecessor chain was not rejected!")
        except ValueError as e:
            assert "predecessor chain violation" in str(e)
            out_lines.append(f"[PASS] F3a_corrupted_predecessor_chain_REFUSED: {e}")

        # Fault 3b: Invalid early stop at 15 rounds when ratio=1.0080 (> 1.0075 bound) -> MUST REFUSE!
        d3b, mid3b = build_synth_sweep(td_p / "f3b_bad_short", "sqlite3", 100000000, 100000000, write_retest=False)
        make_synthetic_raw(d3b / "results/raw/p0-sqlite3.raw", mid3b, "p0-sqlite3", 2, 15, 100000000, 100800000)
        try:
            bsi.verify_sweep_dir(d3b, "f3b_bad_short", ["sqlite3"], require_metadata=False)
            raise AssertionError("Fault 3b ESCAPED: invalid early stop bound was not rejected!")
        except ValueError as e:
            assert "INVALID short stop" in str(e)
            out_lines.append(f"[PASS] F3b_invalid_short_stop_bound_REFUSED: {e}")

        # Fault 3c: Wrong manifest ID inside complete receipt -> MUST REFUSE!
        d3c, _ = build_synth_sweep(td_p / "f3c_bad_mid", "sqlite3", 100000000, 100000000, write_retest=False)
        make_synthetic_raw(d3c / "results/raw/p0-sqlite3.raw", "deadbeef00000000", "p0-sqlite3", 2, 25, 100000000, 100000000)
        try:
            bsi.verify_sweep_dir(d3c, "f3c_bad_mid", ["sqlite3"], require_metadata=False)
            raise AssertionError("Fault 3c ESCAPED: mismatched manifest ID receipt was not rejected!")
        except ValueError as e:
            assert "receipt mismatch" in str(e)
            out_lines.append(f"[PASS] F3c_wrong_manifest_id_receipt_REFUSED: {e}")

        # Fault 3d: Corrupted 1-hex-digit digest in bins16-sha256.txt vs manifest (still 16 lines!) -> MUST REFUSE!
        d3d = td_p / "f3d_bad_bins16"
        (d3d / "results/raw").mkdir(parents=True, exist_ok=True)
        man_lines = ["sweep-v2 sqlite3 buster-cc -O0 buster-cc -O0 aaaa1111 bbbb2222"]
        b16_lines = []
        for si, side in enumerate(("base", "head")):
            for pi, p in enumerate(bsi.PADS):
                h = f"{si:02x}{pi:02x}" + ("a" * 60)
                man_lines.append(f"{h}  {side}/p{p}/buster-cc")
                # Flip 1 hex digit on head/p3696 only
                hb = ("f" + h[1:]) if (side == "head" and p == "3696") else h
                b16_lines.append(f"{hb}  {side}/p{p}/buster-cc")
        man_txt = "\n".join(man_lines) + "\n"
        (d3d / "manifest").write_text(man_txt, encoding="utf-8")
        mid3d = hashlib.sha256(man_txt.encode()).hexdigest()[:16]
        (d3d / "revisions").write_text("aaaa1111 t1\nbbbb2222 t2\n", encoding="utf-8")
        (d3d / "epoch-controller-receipt.txt").write_text("utc=2027-01-01T00:00:00Z pid=1 cwd_match=1 whitelist_epoch=SOURCE_DATE_EPOCH=1700000000 cmd=./wf_bench\n", encoding="utf-8")
        (d3d / "clocks.tsv").write_text("sweep-clock-v2\ts\t0\t1\t2\t3\t4\t5\n", encoding="utf-8")
        (d3d / "bins16-sha256.txt").write_text(f"# manifest_id={mid3d}\n" + "\n".join(b16_lines) + "\n", encoding="utf-8")
        for p in bsi.PADS:
            make_synthetic_raw(d3d / f"results/raw/p{p}-sqlite3.raw", mid3d, f"p{p}-sqlite3", 2, 25, 100000000, 100000000)
        try:
            bsi.verify_sweep_dir(d3d, "f3d_bad_bins16", ["sqlite3"], require_metadata=True)
            raise AssertionError("Fault 3d ESCAPED: corrupted digest in bins16-sha256.txt was not rejected!")
        except ValueError as e:
            assert "bins16-sha256.txt digest mismatch vs manifest" in str(e)
            out_lines.append(f"[PASS] F3d_corrupted_bins16_digest_vs_manifest_REFUSED: {e}")

    # Also verify Astra's two real exact check values on Sweep 3 (3-a4r-vs-a6_committed) if present!
    s3 = args.sweeps_dir / "3-a4r-vs-a6_committed"
    if s3.exists() and (s3 / "results/raw/p0-raddbg-again.raw").exists():
        res3 = bsi.verify_sweep_dir(s3, "3-a4r-vs-a6_committed", bsi.ALL8, require_metadata=True)
        rad_p0 = [x for x in res3["cells"] if x["corpus"] == "raddbg" and x["pad"] == "0"][0]
        musl_p0 = [x for x in res3["cells"] if x["corpus"] == "musl1336" and x["pad"] == "0"][0]
        out_lines.append("")
        out_lines.append("## Exact Real Sweep 3 Anchor Cross-Check")
        out_lines.append(f"  p0-raddbg-again: deciding_q={rad_p0['deciding']['ratio']:.15f} decision={'OVER' if rad_p0['over'] else 'WITHIN'} (display={rad_p0['deciding']['ratio']:.4f})")
        out_lines.append(f"  p0-musl1336    : rounds={musl_p0['first']['rounds']} q={musl_p0['first']['ratio']:.15f} upper_bound={musl_p0['first']['short_upper']:.16f}")

    out_lines.append("")
    out_lines.append("ALL OFFLINE FAULT CONTROLS: PASS")
    txt = "\n".join(out_lines) + "\n"
    out_path = args.out if args.out is not None else (args.sweeps_dir / "fault-controls-proof.txt")
    out_path.write_text(txt, encoding="utf-8")
    print(txt)
    return 0


if __name__ == "__main__":
    sys.exit(main())
