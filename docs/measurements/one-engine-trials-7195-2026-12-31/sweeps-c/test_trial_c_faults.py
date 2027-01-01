#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Mandatory offline fault controls for Trial C (#7195) on minipc BEFORE any live 9700X timing.

Exercises all three Astra fault controls on throwaway temporary files (zero real data touched):
  (1) Swap u00 and u01 compiler files (genuine equal-output A6_fresh vs C0=A4R) without changing mapping ->
      verify_copy_dir_identities MUST reject on SHA-256 identity before measurement.
  (2a) Substitute a structurally valid 4-set raw stream for an expected 2-set stream ->
      BOTH wf_c_analyze and stock wf_bench_stock --read-raw MUST reject.
  (2b) Delete one state=self sample line while preserving a valid-looking footer ->
      BOTH wf_c_analyze and stock wf_bench_stock --read-raw MUST reject (no ratio produced).
  (3a) All-constant N=2 R=25 real-schedule fixture: wall A=100000000 vs B=101000040 (q=1.0100004, prints 1.010000) ->
      integer check PB*100^8 > PA*101^8 is TRUE -> OVER / retest required!
  (3b) All-constant N=2 R=25 real-schedule fixture: wall A=100000000 vs B=101000000 (exact 1.0100000) ->
      integer check PB*100^8 == PA*101^8 -> WITHIN / no retest!
  (4) Astra's nonconstant N=2 R=25 synthetic oracle fixture (exact canonical schedule):
      A always wall_ns=100000000, cycles=500000000;
      B wall_ns=88000000+1000000*t+2000000*s, cycles=470000000+2500000*t+15000000*s
      (t=r-1 for r=1..25, t=0 for first/warmup; cycles_u=2/5 cycles, cycles_k=3/5 cycles).
      Proves:
        - Pre-fix wrong SE sqrt(ssw/(m*(m-1))) produces wrong rounds widths time [0.968752, 1.050972]
          and cycles [0.994325, 1.035409] and is CAUGHT on both time and cycles.
        - Corrupting ONLY cycles CI bounds (which the initial 2-point cycles check would miss) is CAUGHT
          by the tightened 12-number half-ULP (<= 5e-7) checker.
        - Post-fix wf_c_analyze.py AND stock wf_bench_stock --read-raw match ALL 12 oracle numbers verbatim
          at 6 decimals (<= 5e-7) with exact_over_1pct=False (NO wall retest).
"""
import argparse
import copy
import math
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import wf_c_analyze as wca


def write_synthetic_both_orders(
    path: Path,
    sets: int,
    rounds: int,
    wall_a: int,
    wall_b: int,
    cyc_a: int = 500000000,
    cyc_b: int = 505000000,
    drop_self_line: bool = False,
    forge_footer_after_drop: bool = False,
) -> None:
    lines = [f"both-orders sets={sets} rounds={rounds} repeat=2 core_cycles=1 a1=A1 b1=B1 b2=B2 a2=A2"]
    prev_set = 0
    prev_arm = 0
    for u in range(4 * sets):
        s, a = u // 4, u % 4
        lbl = wca.BOTH_ARMS[a]
        w = wall_a if a in (0, 3) else wall_b
        c = cyc_a if a in (0, 3) else cyc_b
        cu = (c * 4) // 10
        ck = c - cu
        lines.append(f"first order=initial set={s} arm={lbl} label={lbl} wall_ns={w} faults=100 rss_kb=4096 cycles={c} cycles_u={cu} cycles_k={ck}")
        prev_set, prev_arm = s, a

    dropped = False
    samp_written = 0
    for raw_r in range(rounds + 1):
        kind = "warmup" if raw_r == 0 else "sample"
        for slot in range(16 * sets):
            s, o, a, _unit, rep = wca.both_orders_step(raw_r, slot)
            och = "F" if o == 0 else "R"
            lbl = wca.BOTH_ARMS[a]
            plbl = wca.BOTH_ARMS[prev_arm]
            st = "self" if rep == 1 else "other"
            w = wall_a if a in (0, 3) else wall_b
            c = cyc_a if a in (0, 3) else cyc_b
            cu = (c * 4) // 10
            ck = c - cu
            ln = (
                f"{kind} round={raw_r} order={och} set={s} slot={slot} arm={lbl} label={lbl} "
                f"prev_set={prev_set} prev_arm={plbl} prev={plbl} state={st} "
                f"wall_ns={w} faults=100 rss_kb=4096 cycles={c} cycles_u={cu} cycles_k={ck}"
            )
            prev_set, prev_arm = s, a
            if drop_self_line and not dropped and raw_r == 5 and rep == 1:
                dropped = True
                continue
            lines.append(ln)
            if raw_r > 0:
                samp_written += 1

    end_samp = samp_written if forge_footer_after_drop else (rounds * 16 * sets)
    lines.append(f"both-orders-end sets={sets} rounds={rounds} warmup={16 * sets} samples={end_samp}")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_nonconstant_astra_oracle(path: Path) -> None:
    """Astra's exact nonconstant N=2 R=25 synthetic control (NEVER alters oracle values)."""
    sets = 2
    rounds = 25
    lines = [f"both-orders sets={sets} rounds={rounds} repeat=2 core_cycles=1 a1=A1 b1=B1 b2=B2 a2=A2"]
    prev_set = 0
    prev_arm = 0
    for u in range(4 * sets):
        s, a = u // 4, u % 4
        lbl = wca.BOTH_ARMS[a]
        t = 0
        if a in (0, 3):
            w, c = 100000000, 500000000
        else:
            w = 88000000 + 1000000 * t + 2000000 * s
            c = 470000000 + 2500000 * t + 15000000 * s
        assert c % 5 == 0
        cu = (c * 2) // 5
        ck = c - cu
        lines.append(
            f"first order=initial set={s} arm={lbl} label={lbl} wall_ns={w} faults=100 rss_kb=4096 "
            f"cycles={c} cycles_u={cu} cycles_k={ck}"
        )
        prev_set, prev_arm = s, a

    for raw_r in range(rounds + 1):
        kind = "warmup" if raw_r == 0 else "sample"
        t = 0 if raw_r == 0 else (raw_r - 1)
        for slot in range(16 * sets):
            s, o, a, _unit, rep = wca.both_orders_step(raw_r, slot)
            och = "F" if o == 0 else "R"
            lbl = wca.BOTH_ARMS[a]
            plbl = wca.BOTH_ARMS[prev_arm]
            st = "self" if rep == 1 else "other"
            if a in (0, 3):
                w, c = 100000000, 500000000
            else:
                w = 88000000 + 1000000 * t + 2000000 * s
                c = 470000000 + 2500000 * t + 15000000 * s
            assert c % 5 == 0
            cu = (c * 2) // 5
            ck = c - cu
            lines.append(
                f"{kind} round={raw_r} order={och} set={s} slot={slot} arm={lbl} label={lbl} "
                f"prev_set={prev_set} prev_arm={plbl} prev={plbl} state={st} "
                f"wall_ns={w} faults=100 rss_kb=4096 cycles={c} cycles_u={cu} cycles_k={ck}"
            )
            prev_set, prev_arm = s, a

    lines.append(f"both-orders-end sets={sets} rounds={rounds} warmup={16 * sets} samples={rounds * 16 * sets}")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def _pre_fix_wrong_rounds_ci(d: list[float]) -> dict:
    """Exact reproduction of the PRE-FIX 19,517B wf_c_analyze.py bug: se = sqrt(ssw / (m * (m - 1)))."""
    n = len(d)
    s = sorted(d)
    k = n // 5 if n >= 5 else 0
    m = n - 2 * k
    trimmed = s[k:n - k]
    mean = sum(trimmed) / m
    lo_val = s[k]
    hi_val = s[n - 1 - k]
    wins = [lo_val] * k + trimmed + [hi_val] * k
    wmean = sum(wins) / n
    ssw = sum((x - wmean) ** 2 for x in wins)
    se = math.sqrt(ssw / (m * (m - 1)))
    rad = wca.T975[m - 1] * se
    return {"ratio": math.exp(mean), "low": math.exp(mean - rad), "high": math.exp(mean + rad), "k": k, "df": m - 1}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--stock-wf-bench", type=Path, default=HERE.parent / "trial-d/tools/wf_bench_stock")
    ap.add_argument("--bin-a6", type=Path, default=HERE.parent / "sweeps-a/1-a4r-vs-a6/base/p0/buster-cc")
    ap.add_argument("--bin-c0", type=Path, default=HERE.parent / "sweeps-a/1-a4r-vs-a6/head/p0/buster-cc")
    ap.add_argument("--out", type=Path, default=HERE / "fault-controls-proof.txt")
    args = ap.parse_args()

    out_lines = [
        "# Trial C (#7195) Mandatory Offline Fault Controls (Throwaway Synthetic/Scratch ONLY)",
        f"# stock_wf_bench={args.stock_wf_bench.name} sha256={wca.sha256_file(args.stock_wf_bench)}",
        "",
    ]

    sha_a6 = wca.sha256_file(args.bin_a6)
    sha_c0 = wca.sha256_file(args.bin_c0)
    assert sha_a6 != sha_c0

    with tempfile.TemporaryDirectory(prefix="trial_c_faults_") as td:
        tdp = Path(td)

        # --- Fault (1): Swap u00 and u01 (genuine equal-output A6_fresh vs C0=A4R) without changing mapping ---
        cdir = tdp / "copies_n2"
        cdir.mkdir()
        for u in range(8):
            src = args.bin_a6 if (u % 4 in (0, 3)) else args.bin_c0
            shutil.copy2(src, cdir / f"u{u:02d}")
        # Honest control must pass
        honest_rows = wca.verify_copy_dir_identities(cdir, 2, sha_a6, sha_c0, "A6_fresh", "C0")
        assert len(honest_rows) == 8
        out_lines.append(f"[PASS] F1_honest_control_OK: 8/8 distinct inodes verified (A=A6_fresh {sha_a6[:12]}, B=C0 {sha_c0[:12]})")

        # Plant swap u00 <-> u01
        tmp_swap = tdp / "swap_tmp"
        shutil.move(str(cdir / "u00"), str(tmp_swap))
        shutil.move(str(cdir / "u01"), str(cdir / "u00"))
        shutil.move(str(tmp_swap), str(cdir / "u01"))
        try:
            wca.verify_copy_dir_identities(cdir, 2, sha_a6, sha_c0, "A6_fresh", "C0")
            raise AssertionError("Fault 1 ESCAPED: swapped u00/u01 was not rejected!")
        except ValueError as e:
            out_lines.append(f"[PASS] F1_swap_u00_u01_REFUSED: {e}")

        # --- Fault (2a): Substitute valid 4-set raw stream for expected 2-set stream ---
        raw4 = tdp / "valid_n4.raw"
        write_synthetic_both_orders(raw4, sets=4, rounds=25, wall_a=100000000, wall_b=100500000)
        # Stock wf_bench --read-raw with --copies 2 MUST reject
        cp_2a = subprocess.run(
            [str(args.stock_wf_bench), "--pair", "--both-orders", "--copies", "2", "--reps", "25", "--core-cycles", "--read-raw", str(raw4)],
            capture_output=True, text=True,
        )
        assert cp_2a.returncode != 0 and "both-orders | time" not in cp_2a.stdout, f"Fault 2a stock ESCAPED: {cp_2a}"
        try:
            wca.parse_and_validate_both_orders_raw(raw4, want_sets=2, want_rounds=25, require_cycles=True, stock_wf_bench=None)
            raise AssertionError("Fault 2a Python post-processor ESCAPED!")
        except ValueError as e:
            out_lines.append(f"[PASS] F2a_4set_for_2set_REFUSED_both: py='{e}' | stock_rc={cp_2a.returncode} stock_err='{cp_2a.stderr.strip()}'")

        # --- Fault (2b): Remove ONE state=self sample line keeping valid-looking footer (both intact & forged footer) ---
        for tag, forge in (("intact_footer", False), ("forged_footer", True)):
            raw_drop = tdp / f"drop_self_{tag}.raw"
            write_synthetic_both_orders(raw_drop, sets=2, rounds=25, wall_a=100000000, wall_b=100500000, drop_self_line=True, forge_footer_after_drop=forge)
            cp_2b = subprocess.run(
                [str(args.stock_wf_bench), "--pair", "--both-orders", "--copies", "2", "--reps", "25", "--core-cycles", "--read-raw", str(raw_drop)],
                capture_output=True, text=True,
            )
            assert cp_2b.returncode != 0 and "both-orders | time" not in cp_2b.stdout, f"Fault 2b ({tag}) stock ESCAPED: {cp_2b}"
            try:
                wca.parse_and_validate_both_orders_raw(raw_drop, want_sets=2, want_rounds=25, require_cycles=True, stock_wf_bench=None)
                raise AssertionError(f"Fault 2b ({tag}) Python post-processor ESCAPED!")
            except ValueError as e:
                out_lines.append(f"[PASS] F2b_drop_one_self_{tag}_REFUSED_both: py='{e}' | stock_rc={cp_2b.returncode} stock_err='{cp_2b.stderr.strip()}'")

        # --- Fault (3a): Constant N=2 R=25 wall A=100000000 vs B=101000040 -> q=1.0100004 (prints 1.010000) -> OVER / RETEST ---
        raw_over = tdp / "const_101000040.raw"
        write_synthetic_both_orders(raw_over, sets=2, rounds=25, wall_a=100000000, wall_b=101000040)
        res_over = wca.parse_and_validate_both_orders_raw(raw_over, want_sets=2, want_rounds=25, require_cycles=True, stock_wf_bench=args.stock_wf_bench)
        assert res_over["exact_over_1pct"] is True and res_over["exact_eq_1pct"] is False
        assert f"{res_over['wall_ci']['files']['ratio']:.6f}" == "1.010000"
        assert "between-files 1.010000 " in res_over["stock_read_raw"]
        out_lines.append(
            f"[PASS] F3a_constant_1_0100004_OVER_RETEST_REQUIRED: stock_prints=1.010000 exact_geom={res_over['geom_wall_ratio']:.12f} "
            f"PB*100^8>PA*101^8={res_over['exact_over_1pct']} (retest=REQUIRED)"
        )

        # --- Fault (3b): Constant N=2 R=25 wall A=100000000 vs B=101000000 -> exact 1.0100000 -> WITHIN / NO RETEST ---
        raw_eq = tdp / "const_101000000.raw"
        write_synthetic_both_orders(raw_eq, sets=2, rounds=25, wall_a=100000000, wall_b=101000000)
        res_eq = wca.parse_and_validate_both_orders_raw(raw_eq, want_sets=2, want_rounds=25, require_cycles=True, stock_wf_bench=args.stock_wf_bench)
        assert res_eq["exact_over_1pct"] is False and res_eq["exact_eq_1pct"] is True
        assert f"{res_eq['wall_ci']['files']['ratio']:.6f}" == "1.010000"
        assert "between-files 1.010000 " in res_eq["stock_read_raw"]
        out_lines.append(
            f"[PASS] F3b_constant_exact_1_0100000_WITHIN_NO_RETEST: stock_prints=1.010000 exact_geom={res_eq['geom_wall_ratio']:.12f} "
            f"PB*100^8==PA*101^8={res_eq['exact_eq_1pct']} over={res_eq['exact_over_1pct']} (retest=NOT_REQUIRED)"
        )

        # --- Fault (4): Astra's nonconstant N=2 R=25 synthetic oracle (pre-fix bug vs post-fix + 12-number check) ---
        raw_nc = tdp / "astra_nonconstant_n2_r25.raw"
        write_nonconstant_astra_oracle(raw_nc)
        res_nc = wca.parse_and_validate_both_orders_raw(
            raw_nc, want_sets=2, want_rounds=25, require_cycles=True, stock_wf_bench=args.stock_wf_bench
        )
        assert res_nc["exact_over_1pct"] is False and res_nc["exact_eq_1pct"] is False

        # Independent exact 6-place oracle (NEVER modified):
        oracle_t_str = ("1.009950", "0.890558", "1.145349", "1.009025", "0.969304", "1.050374")
        oracle_c_str = ("1.014889", "0.841129", "1.224545", "1.014659", "0.994607", "1.035116")
        got_t_py = (
            f"{res_nc['wall_ci']['files']['ratio']:.6f}",
            f"{res_nc['wall_ci']['files']['low']:.6f}",
            f"{res_nc['wall_ci']['files']['high']:.6f}",
            f"{res_nc['wall_ci']['rounds']['ratio']:.6f}",
            f"{res_nc['wall_ci']['rounds']['low']:.6f}",
            f"{res_nc['wall_ci']['rounds']['high']:.6f}",
        )
        got_c_py = (
            f"{res_nc['cycles_ci']['files']['ratio']:.6f}",
            f"{res_nc['cycles_ci']['files']['low']:.6f}",
            f"{res_nc['cycles_ci']['files']['high']:.6f}",
            f"{res_nc['cycles_ci']['rounds']['ratio']:.6f}",
            f"{res_nc['cycles_ci']['rounds']['low']:.6f}",
            f"{res_nc['cycles_ci']['rounds']['high']:.6f}",
        )
        mt = wca.RE_CI_TIME_LINE.search(res_nc["stock_read_raw"])
        mc = wca.RE_CI_CYC_LINE.search(res_nc["stock_read_raw"])
        assert mt is not None and mc is not None
        got_t_stock = tuple(mt.group(i) for i in range(1, 7))
        got_c_stock = tuple(mc.group(i) for i in range(1, 7))
        assert got_t_py == oracle_t_str, f"post-fix Python time {got_t_py} != oracle {oracle_t_str}"
        assert got_c_py == oracle_c_str, f"post-fix Python cycles {got_c_py} != oracle {oracle_c_str}"
        assert got_t_stock == oracle_t_str, f"stock --read-raw time {got_t_stock} != oracle {oracle_t_str}"
        assert got_c_stock == oracle_c_str, f"stock --read-raw cycles {got_c_stock} != oracle {oracle_c_str}"

        # Pre-fix wrong formula reproduction on the exact same per-round log contrasts:
        d_wall = []
        d_cyc = []
        for r in range(1, 26):
            t = r - 1
            rw = 0.5 * (
                math.log((88000000 + 1000000 * t) / 100000000)
                + math.log((88000000 + 1000000 * t + 2000000) / 100000000)
            )
            rc = 0.5 * (
                math.log((470000000 + 2500000 * t) / 500000000)
                + math.log((470000000 + 2500000 * t + 15000000) / 500000000)
            )
            d_wall.append(rw)
            d_cyc.append(rc)
        bad_w_rnd = _pre_fix_wrong_rounds_ci(d_wall)
        bad_c_rnd = _pre_fix_wrong_rounds_ci(d_cyc)
        assert (f"{bad_w_rnd['low']:.6f}", f"{bad_w_rnd['high']:.6f}") == ("0.968752", "1.050972")
        assert (f"{bad_c_rnd['low']:.6f}", f"{bad_c_rnd['high']:.6f}") == ("0.994325", "1.035409")

        bad_wall_ci = copy.deepcopy(res_nc["wall_ci"])
        bad_wall_ci["rounds"] = bad_w_rnd
        bad_cyc_ci = copy.deepcopy(res_nc["cycles_ci"])
        bad_cyc_ci["rounds"] = bad_c_rnd

        # Show pre-fix time mismatch is CAUGHT by tightened checker:
        try:
            wca.verify_printed_ci_text(res_nc["stock_read_raw"], bad_wall_ci, res_nc["cycles_ci"], "pre-fix-time-check")
            raise AssertionError("pre-fix time rounds CI ESCAPED!")
        except ValueError as e_t:
            err_t_msg = str(e_t)

        # Show pre-fix cycles-only mismatch is CAUGHT by tightened 12-number checker (while old 2-point cycles check would miss!):
        old_2pt_cycles_missed = (
            abs(float(got_c_stock[0]) - bad_cyc_ci["files"]["ratio"]) <= 2e-6
            and abs(float(got_c_stock[3]) - bad_cyc_ci["rounds"]["ratio"]) <= 2e-6
        )
        assert old_2pt_cycles_missed is True
        try:
            wca.verify_printed_ci_text(res_nc["stock_read_raw"], res_nc["wall_ci"], bad_cyc_ci, "pre-fix-cycles-check")
            raise AssertionError("pre-fix cycles rounds CI ESCAPED!")
        except ValueError as e_c:
            err_c_msg = str(e_c)

        out_lines.append(
            f"[PASS] F4a_nonconstant_pre_fix_wrong_rounds_CAUGHT: "
            f"pre_fix_time=[{bad_w_rnd['low']:.6f},{bad_w_rnd['high']:.6f}] caught='{err_t_msg}' | "
            f"pre_fix_cycles=[{bad_c_rnd['low']:.6f},{bad_c_rnd['high']:.6f}] caught='{err_c_msg}'"
        )
        out_lines.append(
            f"[PASS] F4b_old_2pt_cycles_gap_proven_and_closed: "
            f"old_2pt_cycles_would_miss={old_2pt_cycles_missed} tightened_12num_half_ulp_caught=True"
        )
        out_lines.append(
            f"[PASS] F4c_nonconstant_post_fix_and_stock_match_oracle_12of12: "
            f"time_files={got_t_stock[0]} [{got_t_stock[1]},{got_t_stock[2]}] "
            f"time_rounds={got_t_stock[3]} [{got_t_stock[4]},{got_t_stock[5]}] | "
            f"cycles_files={got_c_stock[0]} [{got_c_stock[1]},{got_c_stock[2]}] "
            f"cycles_rounds={got_c_stock[3]} [{got_c_stock[4]},{got_c_stock[5]}] | "
            f"exact_over_1pct={res_nc['exact_over_1pct']} (NO wall retest)"
        )
        out_lines.append(f"  [stock --read-raw time line]   {mt.group(0)}")
        out_lines.append(f"  [stock --read-raw cycles line] {mc.group(0)}")

    out_lines.append("")
    out_lines.append("ALL TRIAL C OFFLINE FAULT CONTROLS: PASS")
    txt = "\n".join(out_lines) + "\n"
    args.out.write_text(txt, encoding="utf-8")
    print(txt)
    return 0


if __name__ == "__main__":
    sys.exit(main())
