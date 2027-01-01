#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Offline schedule verifier and statistical aggregator for buster#7195 pad-0 Zen 5 counts.

Strictly verifies completeness and orthogonal schedule integrity before computing any summary:
  - Exact expected total slots (M * K * K), zero missing cycles, zero dropped/duplicated (cycle, rot, pos).
  - Exact orthogonal formula on EVERY row: round == cycle*K + rot, arm_idx == (pos + K - rot) % K,
    arm == manifest_arms[arm_idx], copy == (cycle + rot) % 4.
  - Every run-meta file (when supplied) has status=COMPLETE, postflight_ok=1, completed_slots==expected_slots.
  - Every row satisfies min_pcnt >= 99.5, max_pcnt <= 100.000001, min_rt_ns > 0, and (for G3) exact l2_diff == 0.

Aggregation semantics (one placement pad 0 ONLY — NO speed qualification):
  - For G1: sums cycles_total = cycles:u + cycles:k per sample FIRST, then takes median & IQR; separately medians
    cycles:u, cycles:k, instructions:u, ex_ret_brn:u, ex_ret_brn_misp:u, page-faults, minor-faults.
  - Reports BOTH difference of medians AND median of same-round differences (and ratios, suppressed when denom == 0).
  - Matched paired-round bootstrap 95% CI (fixed seed=20261231, B=10000) describes variation conditional on the
    4 fixed copies at this single placement (pad 0) only — it does NOT bound layout variation across placements.
  - Reports duplicate-arm, copy-spread, and position-spread diagnostics factually (no arbitrary threshold).
  - Prints unrounded raw values alongside formatted tables.
"""
import argparse
import math
import random
import statistics
import sys
import tempfile
from pathlib import Path

BOOTSTRAP_SEED = 20261231
BOOTSTRAP_REPS = 10000


def parse_manifest(path: Path) -> dict:
    info = {"arms": [], "arm_obj_sha": {}}
    for raw in path.read_text(encoding="utf-8").splitlines():
        ln = raw.strip()
        if not ln or ln.startswith("#"):
            continue
        if ln.startswith("arm\t"):
            cols = ln.split("\t")
            info["arms"].append(cols[1])
            info["arm_obj_sha"][cols[1]] = cols[5]
        elif "=" in ln:
            k, v = ln.split("=", 1)
            info[k] = v
    info["K"] = len(info["arms"])
    info["M"] = int(info["cycles"])
    info["copies"] = int(info["copies"])
    return info


def quantile(sorted_vals: list[float], q: float) -> float:
    n = len(sorted_vals)
    if n == 0:
        return math.nan
    pos = q * (n - 1)
    lo = int(math.floor(pos))
    hi = int(math.ceil(pos))
    if lo == hi:
        return sorted_vals[lo]
    return sorted_vals[lo] + (pos - lo) * (sorted_vals[hi] - sorted_vals[lo])


def median_iqr(vals: list[float]) -> tuple[float, float, float]:
    s = sorted(vals)
    return quantile(s, 0.5), quantile(s, 0.25), quantile(s, 0.75)


def safe_ratio(num: float, den: float) -> str:
    if den == 0.0:
        return "n/a(denom=0)"
    return f"{num / den:.8f}"


def paired_round_bootstrap_ci(arm_by_round: dict[int, float], base_by_round: dict[int, float], rounds: list[int]):
    """Matched paired-round resampling (fixed seed=20261231), conditional on 4 fixed copies & pad 0 only."""
    rng = random.Random(BOOTSTRAP_SEED)
    n = len(rounds)
    a_vec = [arm_by_round[r] for r in rounds]
    b_vec = [base_by_round[r] for r in rounds]

    diff_of_meds = statistics.median(a_vec) - statistics.median(b_vec)
    same_round_diffs = [a_vec[i] - b_vec[i] for i in range(n)]
    med_of_diffs = statistics.median(same_round_diffs)

    zero_in_base = any(x == 0.0 for x in b_vec)
    med_base = statistics.median(b_vec)
    ratio_of_meds = None if med_base == 0.0 else (statistics.median(a_vec) / med_base)
    med_of_ratios = None if zero_in_base else statistics.median([a_vec[i] / b_vec[i] for i in range(n)])

    boot_diff_med = []
    boot_med_diff = []
    boot_ratio = []
    for _ in range(BOOTSTRAP_REPS):
        idxs = [rng.randrange(n) for _ in range(n)]
        ba = [a_vec[j] for j in idxs]
        bb = [b_vec[j] for j in idxs]
        ma = statistics.median(ba)
        mb = statistics.median(bb)
        boot_diff_med.append(ma - mb)
        boot_med_diff.append(statistics.median([ba[j] - bb[j] for j in range(n)]))
        if mb != 0.0:
            boot_ratio.append(ma / mb)

    boot_diff_med.sort()
    boot_med_diff.sort()
    ci_diff_med = (quantile(boot_diff_med, 0.025), quantile(boot_diff_med, 0.975))
    ci_med_diff = (quantile(boot_med_diff, 0.025), quantile(boot_med_diff, 0.975))
    if len(boot_ratio) == BOOTSTRAP_REPS and ratio_of_meds is not None:
        boot_ratio.sort()
        ci_ratio = (quantile(boot_ratio, 0.025), quantile(boot_ratio, 0.975))
    else:
        ci_ratio = None

    return {
        "diff_of_meds": diff_of_meds,
        "ci_diff_of_meds": ci_diff_med,
        "med_of_same_round_diffs": med_of_diffs,
        "ci_med_of_diffs": ci_med_diff,
        "ratio_of_meds": ratio_of_meds,
        "ci_ratio_of_meds": ci_ratio,
        "med_of_same_round_ratios": med_of_ratios,
    }


def verify_and_load(manifest: dict, tsv_paths: list[Path], meta_paths: list[Path], expect_group: str) -> tuple[bool, list[str], list[dict], list[str]]:
    errors: list[str] = []
    K = manifest["K"]
    M = manifest["M"]
    arms = manifest["arms"]
    expected_total = M * K * K

    # 1. Verify run-meta files if provided
    meta_slots_sum = 0
    for mp in meta_paths:
        kv = {}
        for ln in mp.read_text(encoding="utf-8").splitlines():
            for tok in ln.split():
                if "=" in tok:
                    k, v = tok.split("=", 1)
                    kv[k] = v
        st = kv.get("status", "")
        pf = kv.get("postflight_ok", "0")
        cs = int(kv.get("completed_slots", "-1"))
        es = int(kv.get("expected_slots", "-2"))
        if st != "COMPLETE" or pf != "1" or cs != es or es <= 0:
            errors.append(f"run-meta '{mp.name}' is NOT complete: status={st!r} postflight_ok={pf} completed={cs} expected={es}")
        else:
            meta_slots_sum += cs
    if meta_paths and meta_slots_sum != expected_total:
        errors.append(f"run-meta completed_slots sum={meta_slots_sum} != expected M*K*K={expected_total}")

    # 2. Load all slot rows & check exact orthogonal schedule integrity
    rows: list[dict] = []
    event_cols: list[str] = []
    seen_coords: set[tuple[int, int, int]] = set()
    cycles_seen: set[int] = set()

    for tp in tsv_paths:
        lines = tp.read_text(encoding="utf-8").splitlines()
        if not lines:
            errors.append(f"empty slot TSV '{tp.name}'")
            continue
        hdr = lines[0].split("\t")
        if len(hdr) < 18 or hdr[:17] != [
            "series", "workload", "group", "cycle", "rot", "round", "pos", "copy", "arm_idx", "arm",
            "min_pcnt", "max_pcnt", "min_rt_ns", "max_rt_ns", "l2_diff", "ev_pcnts", "ev_rts_ns"
        ]:
            errors.append(f"unexpected TSV header in '{tp.name}': {hdr[:17]}")
            continue
        evs = hdr[17:]
        if not event_cols:
            event_cols = evs
        elif evs != event_cols:
            errors.append(f"mismatched event columns in '{tp.name}': {evs} != {event_cols}")
            continue

        for rno, raw in enumerate(lines[1:], start=2):
            if not raw.strip():
                continue
            cols = raw.split("\t")
            if len(cols) != len(hdr):
                errors.append(f"{tp.name}:{rno}: bad column count {len(cols)} != {len(hdr)}")
                continue
            series, wl, grp = cols[0], cols[1], cols[2]
            if series != manifest["series"] or wl != manifest["workload"] or grp != expect_group:
                errors.append(f"{tp.name}:{rno}: series/workload/group mismatch ({series},{wl},{grp})")
                continue
            cyc = int(cols[3])
            rot = int(cols[4])
            rnd = int(cols[5])
            pos = int(cols[6])
            cpy = int(cols[7])
            aidx = int(cols[8])
            aname = cols[9]
            min_pcnt = float(cols[10])
            max_pcnt = float(cols[11])
            min_rt = float(cols[12])
            l2_diff = float(cols[14])

            # Check exact range & orthogonal formula!
            if not (0 <= cyc < M and 0 <= rot < K and 0 <= pos < K):
                errors.append(f"{tp.name}:{rno}: out-of-range coord (cyc={cyc},rot={rot},pos={pos}) for M={M},K={K}")
                continue
            coord = (cyc, rot, pos)
            if coord in seen_coords:
                errors.append(f"{tp.name}:{rno}: duplicate slot coord {coord}")
                continue
            seen_coords.add(coord)
            cycles_seen.add(cyc)

            exp_rnd = cyc * K + rot
            exp_aidx = (pos + K - rot) % K
            exp_arm = arms[exp_aidx]
            exp_cpy = (cyc + rot) % 4
            if rnd != exp_rnd:
                errors.append(f"{tp.name}:{rno}: bad round {rnd} != expected {exp_rnd}")
            if aidx != exp_aidx or aname != exp_arm:
                errors.append(f"{tp.name}:{rno}: arm schedule violation got=({aidx},{aname}) expected=({exp_aidx},{exp_arm})")
            if cpy != exp_cpy:
                errors.append(f"{tp.name}:{rno}: copy schedule violation at coord {coord}: got copy={cpy}, expected copy={exp_cpy}")
            if min_pcnt < 99.5 or max_pcnt > 100.000001 or not (min_rt > 0.0):
                errors.append(f"{tp.name}:{rno}: invalid perf running/runtime (pcnt={min_pcnt}..{max_pcnt}, min_rt={min_rt})")
            if expect_group == "G3" and l2_diff != 0.0:
                errors.append(f"{tp.name}:{rno}: nonzero G3 L2 residual l2_diff={l2_diff}")

            vals = {evs[i]: float(cols[17 + i]) for i in range(len(evs))}
            if expect_group == "G1":
                vals["cycles_total"] = vals["cycles:u"] + vals["cycles:k"]
            rows.append({
                "cycle": cyc, "rot": rot, "round": rnd, "pos": pos, "copy": cpy,
                "arm_idx": aidx, "arm": aname, "vals": vals, "l2_diff": l2_diff,
            })

    missing_cycles = sorted(set(range(M)) - cycles_seen)
    if missing_cycles:
        errors.append(f"missing entire cycle(s): {missing_cycles} (expected 0..{M-1})")
    if len(seen_coords) != expected_total:
        errors.append(f"incomplete slot count: got {len(seen_coords)} unique slots != expected M*K*K={expected_total}")
    return len(errors) == 0, errors, rows, event_cols


def summarize(manifest: dict, rows: list[dict], event_cols: list[str], group: str, base_arm: str, denom: float, denom_label: str) -> str:
    arms = manifest["arms"]
    metrics = (["cycles_total"] + event_cols) if group == "G1" else list(event_cols)
    rounds = sorted({r["round"] for r in rows})
    by_arm_metric_round: dict[tuple[str, str], dict[int, float]] = {}
    by_arm_metric_copy: dict[tuple[str, str, int], list[float]] = {}
    by_arm_metric_pos: dict[tuple[str, str, int], list[float]] = {}

    for r in rows:
        a = r["arm"]
        for m in metrics:
            v = r["vals"][m]
            by_arm_metric_round.setdefault((a, m), {})[r["round"]] = v
            by_arm_metric_copy.setdefault((a, m, r["copy"]), []).append(v)
            by_arm_metric_pos.setdefault((a, m, r["pos"]), []).append(v)

    out = [
        f"# Pad-0 Count Summary: Series={manifest['series']} Workload={manifest['workload']} Group={group}",
        "# Scope: ONE PLACEMENT (pad 0) ONLY — NO speed qualification.",
        f"# Denominator: {denom:g} ({denom_label}); matched paired-round bootstrap seed={BOOTSTRAP_SEED}, B={BOOTSTRAP_REPS} (conditional on 4 fixed copies at pad 0 only; does NOT bound other placements).",
        f"# Baseline arm: {base_arm} | Verified slots: {len(rows)} ({manifest['M']} cycles x {manifest['K']} rots x {manifest['K']} arms = {len(rounds)} rounds/arm)",
        "",
        "## 1. Per-Arm Raw Unrounded & Normalized Medians, IQRs, Copy Spread & Position Spread",
        "arm\tmetric\tstatus_note\tmedian_raw\tq25_raw\tq75_raw\tmedian_per_denom\tcopy_spread_ratio\tcopy_spread_diff\tpos_spread_ratio\tpos_spread_diff",
    ]
    base_obj = manifest["arm_obj_sha"].get(base_arm, "")
    for a in arms:
        note = "diagnostic_nonidentical_obj" if (manifest["arm_obj_sha"].get(a, "") != base_obj) else "byte_equal_to_base"
        if manifest["series"].startswith("D-"):
            note += "|diagnostic_over_24KiB_hot_limit"
        for m in metrics:
            vals = list(by_arm_metric_round[(a, m)].values())
            med, q25, q75 = median_iqr(vals)
            c_meds = [statistics.median(by_arm_metric_copy[(a, m, c)]) for c in range(4)]
            p_meds = [statistics.median(by_arm_metric_pos[(a, m, p)]) for p in range(manifest["K"])]
            c_rat = safe_ratio(max(c_meds), min(c_meds))
            p_rat = safe_ratio(max(p_meds), min(p_meds))
            per_d = safe_ratio(med, denom)
            out.append(
                f"{a}\t{m}\t{note}\t{med:.6f}\t{q25:.6f}\t{q75:.6f}\t{per_d}\t{c_rat}\t{max(c_meds)-min(c_meds):.6f}\t{p_rat}\t{max(p_meds)-min(p_meds):.6f}"
            )

    out.extend([
        "",
        f"## 2. Paired-Round Contrasts vs Baseline `{base_arm}` (Diff of Medians AND Median of Same-Round Diffs; Conditional on 4 Fixed Copies at Pad 0)",
        "arm\tmetric\tdiff_of_medians\tci95_diff_med_lo\tci95_diff_med_hi\tmed_of_same_round_diffs\tci95_med_diff_lo\tci95_med_diff_hi\tratio_of_medians\tci95_ratio_lo\tci95_ratio_hi\tmed_of_same_round_ratios",
    ])
    for a in arms:
        if a == base_arm:
            continue
        for m in metrics:
            st = paired_round_bootstrap_ci(by_arm_metric_round[(a, m)], by_arm_metric_round[(base_arm, m)], rounds)
            r_str = "n/a(denom=0)" if st["ratio_of_meds"] is None else f"{st['ratio_of_meds']:.8f}"
            mr_str = "n/a(denom=0)" if st["med_of_same_round_ratios"] is None else f"{st['med_of_same_round_ratios']:.8f}"
            if st["ci_ratio_of_meds"] is None:
                cr_lo, cr_hi = "n/a(denom=0)", "n/a(denom=0)"
            else:
                cr_lo, cr_hi = f"{st['ci_ratio_of_meds'][0]:.8f}", f"{st['ci_ratio_of_meds'][1]:.8f}"
            out.append(
                f"{a}\t{m}\t{st['diff_of_meds']:.6f}\t{st['ci_diff_of_meds'][0]:.6f}\t{st['ci_diff_of_meds'][1]:.6f}\t"
                f"{st['med_of_same_round_diffs']:.6f}\t{st['ci_med_of_diffs'][0]:.6f}\t{st['ci_med_of_diffs'][1]:.6f}\t"
                f"{r_str}\t{cr_lo}\t{cr_hi}\t{mr_str}"
            )
    return "\n".join(out) + "\n"


def run_self_test() -> int:
    print("# Offline Aggregate Verifier Self-Test (Complete Control + Faults 2c, 2d, 2e, 2f + Zero-Denom Suppression)")
    with tempfile.TemporaryDirectory(prefix="wf_agg_selftest_") as td:
        td_p = Path(td)
        arms = ["A6_committed", "A6_fresh", "C0_A4R", "C1v2", "C2v2", "C2_dup"]
        K, M = len(arms), 4
        man_p = td_p / "test.manifest"
        man_lines = [
            "series=C-tiny", "workload=tiny", "out_state=new", f"cycles={M}", "copies=4",
            "launcher=none", "list_path=none", "list_sha256=none", "args=-c /tmp/tiny.c",
        ]
        for a in arms:
            man_lines.append(f"arm\t{a}\tno\t/bin/true\t{'a'*64}\t{'b'*64}")
        man_p.write_text("\n".join(man_lines) + "\n")
        manifest = parse_manifest(man_p)

        hdr = "\t".join([
            "series", "workload", "group", "cycle", "rot", "round", "pos", "copy", "arm_idx", "arm",
            "min_pcnt", "max_pcnt", "min_rt_ns", "max_rt_ns", "l2_diff", "ev_pcnts", "ev_rts_ns",
            "cycles:u", "cycles:k", "instructions:u", "ex_ret_brn:u", "ex_ret_brn_misp:u", "page-faults", "minor-faults",
        ])
        slot_lines = [hdr]
        for cyc in range(M):
            for rot in range(K):
                rnd = cyc * K + rot
                cpy = (cyc + rot) % 4
                for pos in range(K):
                    aidx = (pos + K - rot) % K
                    aname = arms[aidx]
                    # Deterministic synthetic counts (ex_ret_brn_misp=0 on base to exercise zero-denom ratio suppression!)
                    cu = 400000 + aidx * 1000 + cpy * 50 + pos * 10
                    ck = 300000 + aidx * 200
                    ins = 500000 + aidx * 500
                    brn = 60000 + aidx * 50
                    misp = 0 if aname == "A6_fresh" else 10
                    pf = 50 + aidx
                    slot_lines.append("\t".join([
                        "C-tiny", "tiny", "G1", str(cyc), str(rot), str(rnd), str(pos), str(cpy), str(aidx), aname,
                        "100.00", "100.00", "150000", "150000", "0",
                        "100.00;100.00;100.00;100.00;100.00;100.00;100.00",
                        "150000;150000;150000;150000;150000;150000;150000",
                        str(cu), str(ck), str(ins), str(brn), str(misp), str(pf), str(pf),
                    ]))

        good_tsv = td_p / "good.tsv"
        good_tsv.write_text("\n".join(slot_lines) + "\n")
        good_meta = td_p / "good.meta"
        good_meta.write_text(f"completed_slots={M*K*K} expected_slots={M*K*K} postflight_ok=1 status=COMPLETE\n")

        # Control P1: valid complete schedule
        ok, errs, rows, evs = verify_and_load(manifest, [good_tsv], [good_meta], "G1")
        assert ok, f"Control failed: {errs}"
        rep = summarize(manifest, rows, evs, "G1", "A6_fresh", 1.0, "per_process")
        assert "n/a(denom=0)" in rep, "Zero-denominator ratio suppression did not trigger!"
        assert "cycles_total" in rep and "diff_of_medians" in rep and "med_of_same_round_diffs" in rep
        print("  [PASS] P1_complete_valid_schedule: ok=True slots=144/144 (cycles_total summed per sample, zero-denom ratio suppressed)")

        # Fault 2c: switch copy index on ONE single slot out of 144!
        bad_copy_lines = list(slot_lines)
        c1 = bad_copy_lines[10].split("\t")
        c1[7] = str((int(c1[7]) + 1) % 4)
        bad_copy_lines[10] = "\t".join(c1)
        f2c_tsv = td_p / "f2c_bad_copy.tsv"
        f2c_tsv.write_text("\n".join(bad_copy_lines) + "\n")
        ok2c, errs2c, _, _ = verify_and_load(manifest, [f2c_tsv], [good_meta], "G1")
        assert not ok2c and any("copy schedule violation" in e for e in errs2c), f"Fault 2c escaped! {errs2c}"
        print(f"  [PASS] F2c_single_slot_copy_switched: rejected=True | {errs2c[0]}")

        # Fault 2d: drop an entire cycle (cycle 3 omitted -> 108/144 rows)!
        drop_cyc_lines = [slot_lines[0]] + [ln for ln in slot_lines[1:] if ln.split("\t")[3] != "3"]
        f2d_tsv = td_p / "f2d_drop_cycle.tsv"
        f2d_tsv.write_text("\n".join(drop_cyc_lines) + "\n")
        ok2d, errs2d, _, _ = verify_and_load(manifest, [f2d_tsv], [], "G1")
        assert not ok2d and any("missing entire cycle" in e for e in errs2d), f"Fault 2d escaped! {errs2d}"
        print(f"  [PASS] F2d_dropped_entire_cycle: rejected=True | {' ; '.join(errs2d)}")

        # Fault 2e: incomplete run-meta (partial run must NEVER pass!)
        bad_meta = td_p / "bad.meta"
        bad_meta.write_text(f"completed_slots=108 expected_slots={M*K*K} postflight_ok=0 status=INCOMPLETE_OR_FAILED\n")
        ok2e, errs2e, _, _ = verify_and_load(manifest, [good_tsv], [bad_meta], "G1")
        assert not ok2e and any("NOT complete" in e for e in errs2e), f"Fault 2e escaped! {errs2e}"
        print(f"  [PASS] F2e_incomplete_run_meta: rejected=True | {errs2e[0]}")

        # Fault 2f: swap arm name on ONE single slot!
        bad_arm_lines = list(slot_lines)
        c2 = bad_arm_lines[20].split("\t")
        c2[9] = "A6_fresh" if c2[9] != "A6_fresh" else "C0_A4R"
        bad_arm_lines[20] = "\t".join(c2)
        f2f_tsv = td_p / "f2f_bad_arm.tsv"
        f2f_tsv.write_text("\n".join(bad_arm_lines) + "\n")
        ok2f, errs2f, _, _ = verify_and_load(manifest, [f2f_tsv], [good_meta], "G1")
        assert not ok2f and any("arm schedule violation" in e for e in errs2f), f"Fault 2f escaped! {errs2f}"
        print(f"  [PASS] F2f_single_slot_arm_swapped: rejected=True | {errs2f[0]}")

    print("AGGREGATE SELF-TEST OVERALL: PASS")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description="Verify & aggregate buster#7195 pad-0 count TSVs")
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--manifest", type=Path)
    ap.add_argument("--group")
    ap.add_argument("--base-arm")
    ap.add_argument("--denom", type=float, default=1.0)
    ap.add_argument("--denom-label", default="per_unit")
    ap.add_argument("--slots", type=Path, nargs="+")
    ap.add_argument("--meta", type=Path, nargs="*", default=[])
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()

    if args.self_test:
        return run_self_test()

    if not args.manifest or not args.group or not args.base_arm or not args.slots:
        ap.error("--manifest, --group, --base-arm, and --slots are required (or --self-test)")

    manifest = parse_manifest(args.manifest)
    ok, errs, rows, evs = verify_and_load(manifest, args.slots, args.meta, args.group)
    if not ok:
        for e in errs:
            sys.stderr.write(f"AGGREGATE VERIFY FAIL: {e}\n")
        return 1
    rep = summarize(manifest, rows, evs, args.group, args.base_arm, args.denom, args.denom_label)
    if args.out:
        args.out.write_text(rep, encoding="utf-8")
    else:
        sys.stdout.write(rep)
    return 0


if __name__ == "__main__":
    sys.exit(main())
