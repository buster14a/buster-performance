#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Master offline verifier and aggregator for all 42 live benchpress pad-0 counter datasets."""
import csv
import importlib.util
import json
import os
import statistics
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
RUN_DIR = ROOT / "live-20270101T004243Z"
AGG_PY = ROOT.parent / "counts-prep" / "tools" / "wf_count_aggregate.py"
AGG_OUT = RUN_DIR / "aggregates"
AGG_OUT.mkdir(parents=True, exist_ok=True)

spec = importlib.util.spec_from_file_location("wf_count_aggregate", str(AGG_PY))
wfa = importlib.util.module_from_spec(spec)
spec.loader.exec_module(wfa)

# (series_dir, series, workload, manifest_name, base_arm, denom, denom_label, groups, M)
DATASETS = [
    ("A", "A", "shell", "series-a-shell.manifest", "A6", 199255.0, "tokens_shell_o0", ["G1", "G2", "G3", "G4"], 4),
    ("A", "A", "sqlite3", "series-a-sqlite3.manifest", "A6", 689270.0, "tokens_sqlite3_sweep_o0", ["G1", "G2", "G3", "G4"], 4),
    ("A-supp-plain", "A-supp-plain", "sqlite3-plain", "series-a-supp-plain-sqlite3-plain.manifest", "A6", 702364.0, "tokens_sqlite3_plain_o0", ["G1"], 4),
    ("B", "B", "shell", "series-b-shell.manifest", "B0", 199255.0, "tokens_shell_o0", ["G1", "G2", "G3", "G4"], 4),
    ("B", "B", "sqlite3", "series-b-sqlite3.manifest", "B0", 689270.0, "tokens_sqlite3_sweep_o0", ["G1", "G2", "G3", "G4"], 4),
    ("B-supp-plain", "B-supp-plain", "sqlite3-plain", "series-b-supp-plain-sqlite3-plain.manifest", "B0", 702364.0, "tokens_sqlite3_plain_o0", ["G1"], 4),
    ("C-tiny", "C-tiny", "tiny", "series-c-tiny-tiny.manifest", "A6_fresh", 1.0, "per_process", ["G1", "G2", "G3", "G4"], 4),
    ("C-ctest220", "C-ctest220", "ctest220", "series-c-ctest220-ctest220.manifest", "A6_fresh", 220.0, "per_process_in_220_batch_incl_launcher", ["G1", "G2", "G3", "G4"], 4),
    ("D-O0", "D-O0", "shell", "series-d-o0-shell.manifest", "D0", 199255.0, "tokens_shell_o0", ["G1", "G2", "G3", "G4"], 8),
    ("D-O0", "D-O0", "sqlite3", "series-d-o0-sqlite3.manifest", "D0", 689270.0, "tokens_sqlite3_sweep_o0", ["G1", "G2", "G3", "G4"], 8),
    ("D-O2", "D-O2", "shell", "series-d-o2-shell.manifest", "D0", 200428.0, "tokens_shell_o2_predefs", ["G1", "G2", "G3", "G4"], 8),
    ("D-O2", "D-O2", "sqlite3", "series-d-o2-sqlite3.manifest", "D0", 690257.0, "tokens_sqlite3_sweep_o2_predefs", ["G1", "G2", "G3", "G4"], 8),
]

STEP_PAIRS = {
    "A": [
        ("A2", "A1", "real_forced_capture_layout_flags_byte_equal"),
        ("A1b", "A1", "diag_remove_forced_capture_NON_IDENTICAL"),
        ("A2b", "A1b", "nonspmd_layout_flags_byte_equal"),
        ("A3", "A2b", "skip_opt_setup_plain_O0_byte_equal"),
        ("A4", "A3", "add_cc_startup_static_front_byte_equal"),
        ("A4R", "A4", "cc_first_vs_opt_first_byte_equal"),
        ("A4R", "A5", "remaining_WF_OPT_checks_vs_fields_only_byte_equal"),
        ("A5", "A6", "opt_struct_fields_kept_vs_removed_byte_equal"),
        ("A6", "A6_committed", "fresh_vs_committed_layout_byte_equal"),
        ("A6_dup", "A6", "identical_arm_noise_control"),
        ("A1b", "A6", "nonspmd_total_gap_byte_equal"),
        ("A1", "A6", "diag_real_total_gap_NON_IDENTICAL"),
        ("A4R", "A6", "cc_first_with_inproc_opt_vs_fresh_cc_byte_equal"),
    ],
    "A-supp-plain": [
        ("A2", "A1", "real_forced_capture_layout_flags_byte_equal"),
        ("A1b", "A1", "diag_remove_forced_capture_NON_IDENTICAL"),
        ("A2b", "A1b", "nonspmd_layout_flags_byte_equal"),
        ("A3", "A2b", "skip_opt_setup_plain_O0_byte_equal"),
        ("A4", "A3", "add_cc_startup_static_front_byte_equal"),
        ("A4R", "A4", "cc_first_vs_opt_first_byte_equal"),
        ("A4R", "A5", "remaining_WF_OPT_checks_vs_fields_only_byte_equal"),
        ("A5", "A6", "opt_struct_fields_kept_vs_removed_byte_equal"),
        ("A6", "A6_committed", "fresh_vs_committed_layout_byte_equal"),
        ("A6_dup", "A6", "identical_arm_noise_control"),
        ("A4R", "A6", "cc_first_with_inproc_opt_vs_fresh_cc_byte_equal"),
        ("A1", "A6", "diag_real_total_gap_NON_IDENTICAL"),
    ],
    "B": [
        ("B1", "B0", "walk_mode_guard_w"),
        ("B2p", "B0", "primary_proto_4helper_p_replay"),
        ("B3p", "B0", "primary_proto_wp_replay"),
        ("B2", "B0", "extended_all_store_sites_p"),
        ("B3", "B0", "extended_all_store_sites_wp"),
        ("B4", "B0", "lex_pp_64B_block_p"),
        ("B0_dup", "B0", "identical_arm_noise_control"),
        ("B2", "B2p", "extended_minus_primary_p"),
        ("B3", "B3p", "extended_minus_primary_wp"),
    ],
    "B-supp-plain": [
        ("B1", "B0", "walk_mode_guard_w"),
        ("B2p", "B0", "primary_proto_4helper_p_replay"),
        ("B3p", "B0", "primary_proto_wp_replay"),
        ("B2", "B0", "extended_all_store_sites_p"),
        ("B3", "B0", "extended_all_store_sites_wp"),
        ("B4", "B0", "lex_pp_64B_block_p"),
        ("B0_dup", "B0", "identical_arm_noise_control"),
    ],
    "C-tiny": [
        ("A6_committed", "A6_fresh", "committed_vs_fresh_cc"),
        ("C0_A4R", "A6_fresh", "inproc_opt_cc_first_vs_fresh_cc"),
        ("C1v2", "C0_A4R", "pure_cc_subcmd_dispatch_no_stack_copy"),
        ("C2v2", "C1v2", "pure_buster_ld_linked_in"),
        ("C2v2", "C0_A4R", "dispatch_plus_ld_linked_in"),
        ("C2v2", "A6_fresh", "full_unified_cc_ld_opt_vs_fresh_cc"),
        ("C2_dup", "C2v2", "identical_arm_noise_control"),
    ],
    "C-ctest220": [
        ("A6_committed", "A6_fresh", "committed_vs_fresh_cc"),
        ("C0_A4R", "A6_fresh", "inproc_opt_cc_first_vs_fresh_cc"),
        ("C1v2", "C0_A4R", "pure_cc_subcmd_dispatch_no_stack_copy"),
        ("C2v2", "C1v2", "pure_buster_ld_linked_in"),
        ("C2v2", "C0_A4R", "dispatch_plus_ld_linked_in"),
        ("C2v2", "A6_fresh", "full_unified_cc_ld_opt_vs_fresh_cc"),
        ("C2_dup", "C2v2", "identical_arm_noise_control"),
    ],
    "D-O0": [
        ("D1v2", "D0", "diag_shared_stmt_walk_O0_over_24KiB"),
        ("D0_dup", "D0", "identical_arm_noise_control"),
    ],
    "D-O2": [
        ("D1v2", "D0", "diag_shared_stmt_walk_O2_over_24KiB"),
        ("D0_dup", "D0", "identical_arm_noise_control"),
    ],
}


def check_ledger():
    ledger = list(csv.DictReader((RUN_DIR / "locks-ledger.tsv").open(), delimiter="\t"))
    ok_holds = [r for r in ledger if int(r["exit_rc"]) == 0]
    fail_holds = [r for r in ledger if int(r["exit_rc"]) != 0]
    excl_lines = []
    for r in ledger:
        lf = RUN_DIR / "locks" / Path(r["log_file"]).name
        for ln in lf.read_text(encoding="utf-8", errors="replace").splitlines():
            if "exclusive.sh:" in ln:
                excl_lines.append((r["hold_id"], ln))
    return ledger, ok_holds, fail_holds, excl_lines


def check_registry_post():
    reg = {}
    for ln in (RUN_DIR / "manifests" / "known-arms-registry.tsv").read_text().splitlines():
        if not ln.strip() or ln.startswith("#"):
            continue
        cols = ln.split("\t")
        reg[cols[0]] = (cols[1], cols[2])
    post = {}
    for ln in (RUN_DIR / "postflight" / "staged-files-post-sha256.txt").read_text().splitlines():
        if not ln.strip():
            continue
        sha, rel = ln.split(None, 1)
        post[rel] = sha
    # Verify every manifest's arms match post-run staged binary SHAs & registry (name, prefix, bin_sha)
    mismatches = []
    checked = 0
    for mf in sorted((RUN_DIR / "manifests").glob("series-*.manifest")):
        man = wfa.parse_manifest(mf)
        for ln in mf.read_text().splitlines():
            if ln.startswith("arm\t"):
                cols = ln.split("\t")
                aname, apref, bpath, bsha = cols[1], cols[2], cols[3], cols[4]
                rel = "bins_c/" + Path(bpath).name if "/bins_c/" in bpath else "bins/" + Path(bpath).name
                checked += 1
                if post.get(rel) != bsha:
                    mismatches.append(f"{mf.name} {aname}: post={post.get(rel)} != man={bsha}")
                if reg.get(aname) != (apref, bsha):
                    mismatches.append(f"{mf.name} {aname}: reg={reg.get(aname)} != man={(apref, bsha)}")
    return checked, mismatches


def main() -> int:
    ledger, ok_holds, fail_holds, excl_lines = check_ledger()
    print(f"=== LEDGER AUDIT: total={len(ledger)} ok={len(ok_holds)} fail={len(fail_holds)} ===")
    for r in fail_holds:
        print(f"  [EXPECTED_PRESERVED_FAIL] {r['hold_id']} rc={r['exit_rc']} dur={r['dur_s']}s title={r['title']}")
    print(f"  exclusive.sh messages across all {len(ledger)} holds: {len(excl_lines)}")
    for hid, ln in excl_lines:
        print(f"    {hid}: {ln}")

    # Verify expected 42 count holds all succeeded with rc=0 in ledger
    ledger_rc = {r["hold_id"]: int(r["exit_rc"]) for r in ledger}
    checked_bins, bin_mismatches = check_registry_post()
    print(f"=== POST-RUN BINARY INTEGRITY: checked={checked_bins} mismatches={len(bin_mismatches)} ===")
    assert not bin_mismatches, f"Binary mismatches: {bin_mismatches}"

    summary_json = {
        "run_tag": "live-20270101T004243Z",
        "ledger_total": len(ledger),
        "ledger_ok": len(ok_holds),
        "ledger_fail_preserved": [r["hold_id"] for r in fail_holds],
        "exclusive_messages": excl_lines,
        "datasets": {},
        "step_contrasts": {},
    }

    global_min_pcnt = 100.0
    global_max_pcnt = 0.0
    global_g3_max_abs_l2 = 0.0
    global_slots = 0

    for sdir, series, wl, mname, base_arm, denom, dlabel, grps, M in DATASETS:
        mpath = RUN_DIR / "manifests" / mname
        manifest = wfa.parse_manifest(mpath)
        ds_key = f"{series}__{wl}"
        summary_json["datasets"][ds_key] = {
            "series": series, "workload": wl, "base_arm": base_arm,
            "denom": denom, "denom_label": dlabel, "K": manifest["K"], "M": M,
            "arms": manifest["arms"], "groups": {}, "derived": {},
        }
        per_arm_medians = {a: {} for a in manifest["arms"]}
        step_out = {}

        for g in grps:
            # Map dataset to ledger hold_id
            if series == "A" and wl == "shell":
                hid = f"1-canary-A-shell-{g}"
            elif series in ("A-supp-plain", "B-supp-plain"):
                hid = f"2-{series}-{g}"
            elif series in ("C-tiny", "C-ctest220"):
                hid = f"2-{series}-{g}"
            else:
                hid = f"2-{series}-{wl}-{g}"
            assert hid in ledger_rc and ledger_rc[hid] == 0, f"Ledger hold {hid} missing or rc != 0: {ledger_rc.get(hid)}"

            slots_p = RUN_DIR / sdir / f"raw-slots-{series}-{wl}-{g}-c0-{M}.tsv"
            meta_p = RUN_DIR / sdir / f"run-meta-{series}-{wl}-{g}-c0-{M}.txt"
            out_p = AGG_OUT / f"agg-{series}-{wl}-{g}.txt"

            # Run actual CLI wf_count_aggregate.py!
            cmd = [
                sys.executable, str(AGG_PY),
                "--manifest", str(mpath),
                "--group", g,
                "--base-arm", base_arm,
                "--denom", str(denom),
                "--denom-label", dlabel,
                "--slots", str(slots_p),
                "--meta", str(meta_p),
                "--out", str(out_p),
            ]
            cp = subprocess.run(cmd, capture_output=True, text=True)
            if cp.returncode != 0:
                print(f"[FAIL] {series} {wl} {g}: rc={cp.returncode}\n{cp.stderr}", file=sys.stderr)
                return 1

            # Also load via module to compute global checks, derived metrics, and step contrasts
            ok, errs, rows, evs = wfa.verify_and_load(manifest, [slots_p], [meta_p], g)
            assert ok, f"verify_and_load failed: {errs}"
            global_slots += len(rows)

            raw_rows = list(csv.DictReader(slots_p.open(), delimiter="\t"))
            mn_p = min(float(r["min_pcnt"]) for r in raw_rows)
            mx_p = max(float(r["max_pcnt"]) for r in raw_rows)
            global_min_pcnt = min(global_min_pcnt, mn_p)
            global_max_pcnt = max(global_max_pcnt, mx_p)
            g3_max = max(abs(float(r["l2_diff"])) for r in raw_rows) if g == "G3" else 0.0
            if g == "G3":
                global_g3_max_abs_l2 = max(global_g3_max_abs_l2, g3_max)

            metrics = (["cycles_total"] + evs) if g == "G1" else list(evs)
            rounds = sorted({r["round"] for r in rows})
            by_arm_m_r = {}
            by_arm_m_c = {}
            by_arm_m_p = {}
            for r in rows:
                a = r["arm"]
                for m in metrics:
                    v = r["vals"][m]
                    by_arm_m_r.setdefault((a, m), {})[r["round"]] = v
                    by_arm_m_c.setdefault((a, m, r["copy"]), []).append(v)
                    by_arm_m_p.setdefault((a, m, r["pos"]), []).append(v)

            grp_arms = {}
            for a in manifest["arms"]:
                grp_arms[a] = {}
                for m in metrics:
                    vals = list(by_arm_m_r[(a, m)].values())
                    med, q25, q75 = wfa.median_iqr(vals)
                    c_meds = [statistics.median(by_arm_m_c[(a, m, c)]) for c in range(4)]
                    p_meds = [statistics.median(by_arm_m_p[(a, m, p)]) for p in range(manifest["K"])]
                    per_arm_medians[a][f"{g}:{m}"] = med
                    grp_arms[a][m] = {
                        "med": med, "q25": q25, "q75": q75, "iqr": q75 - q25,
                        "copy_max_min_diff": max(c_meds) - min(c_meds),
                        "copy_max_min_ratio": (max(c_meds) / min(c_meds)) if min(c_meds) > 0 else None,
                        "pos_max_min_diff": max(p_meds) - min(p_meds),
                        "pos_max_min_ratio": (max(p_meds) / min(p_meds)) if min(p_meds) > 0 else None,
                    }

            summary_json["datasets"][ds_key]["groups"][g] = {
                "hold_id": hid, "slots": len(rows), "min_pcnt": mn_p, "max_pcnt": mx_p,
                "g3_max_abs_l2_diff": g3_max, "arms": grp_arms,
            }

            # Compute step contrasts
            for a_arm, b_arm, label in STEP_PAIRS[series]:
                pkey = f"{a_arm}__vs__{b_arm}"
                step_out.setdefault(pkey, {"arm": a_arm, "base": b_arm, "label": label, "metrics": {}})
                for m in metrics:
                    st = wfa.paired_round_bootstrap_ci(by_arm_m_r[(a_arm, m)], by_arm_m_r[(b_arm, m)], rounds)
                    step_out[pkey]["metrics"][f"{g}:{m}"] = st

        # Compute derived Zen 5 metrics per arm from group medians
        for a in manifest["arms"]:
            pm = per_arm_medians[a]
            d = {}
            if "G1:instructions:u" in pm:
                ins = pm["G1:instructions:u"]
                cu = pm["G1:cycles:u"]
                ck = pm["G1:cycles:k"]
                ct = pm["G1:cycles_total"]
                br = pm["G1:ex_ret_brn:u"]
                bm = pm["G1:ex_ret_brn_misp:u"]
                d["insns_per_denom"] = ins / denom
                d["bmiss_per_denom"] = bm / denom
                d["brn_per_denom"] = br / denom
                d["bmiss_rate_pct"] = (100.0 * bm / br) if br > 0 else None
                d["ipc_u"] = (ins / cu) if cu > 0 else None
                d["cycles_u_per_denom"] = cu / denom
                d["cycles_k_per_denom"] = ck / denom
                d["cycles_total_per_denom"] = ct / denom
                d["page_faults"] = pm["G1:page-faults"]
                d["minor_faults"] = pm["G1:minor-faults"]
            if "G2:ic_tag_hit_miss.instruction_cache_miss:u" in pm:
                d["l1i_miss_per_denom"] = pm["G2:ic_tag_hit_miss.instruction_cache_miss:u"] / denom
                d["ic_fill_l2_per_denom"] = pm["G2:ic_cache_fill_l2:u"] / denom
                d["ic_fill_sys_per_denom"] = pm["G2:ic_cache_fill_sys:u"] / denom
                oc_m = pm["G2:op_cache_hit_miss.op_cache_miss:u"]
                oc_a = pm["G2:op_cache_hit_miss.all_op_cache_accesses:u"]
                d["op_cache_miss_per_denom"] = oc_m / denom
                d["op_cache_miss_pct"] = (100.0 * oc_m / oc_a) if oc_a > 0 else None
            if "G3:l2_cache_req_stat.ic_access_in_l2:u" in pm:
                ica = pm["G3:l2_cache_req_stat.ic_access_in_l2:u"]
                ich = pm["G3:l2_cache_req_stat.ic_hit_in_l2:u"]
                dca = pm["G3:l2_cache_req_stat.dc_access_in_l2:u"]
                dch = pm["G3:l2_cache_req_stat.dc_hit_in_l2:u"]
                l2m = pm["G3:l2_cache_req_stat.ic_dc_miss_in_l2:u"]
                d["l2_ic_access"] = ica
                d["l2_ic_miss"] = ica - ich
                d["l2_ic_hit_pct"] = (100.0 * ich / ica) if ica > 0 else None
                d["l2_dc_access"] = dca
                d["l2_dc_miss"] = dca - dch
                d["l2_dc_hit_pct"] = (100.0 * dch / dca) if dca > 0 else None
                d["l2_ic_dc_miss"] = l2m
            if "G4:ex_ret_ops:u" in pm:
                ops = pm["G4:ex_ret_ops:u"]
                ins4 = pm["G4:instructions:u"]
                cu4 = pm["G4:cycles:u"]
                d["ops_per_insn"] = (ops / ins4) if ins4 > 0 else None
                d["ops_per_cycle_u"] = (ops / cu4) if cu4 > 0 else None
                d["g4_insns_minus_g1_insns"] = (ins4 - pm["G1:instructions:u"]) if "G1:instructions:u" in pm else None
            summary_json["datasets"][ds_key]["derived"][a] = d

        summary_json["step_contrasts"][ds_key] = step_out

    summary_json["global_checks"] = {
        "datasets_verified": 42,
        "total_verified_slots": global_slots,
        "global_min_pcnt": global_min_pcnt,
        "global_max_pcnt": global_max_pcnt,
        "global_g3_max_abs_l2_diff": global_g3_max_abs_l2,
    }
    out_json = AGG_OUT / "master-summary.json"
    out_json.write_text(json.dumps(summary_json, indent=2), encoding="utf-8")
    print(f"=== ALL 42 DATASETS VERIFIED & AGGREGATED ===")
    print(f"  total_verified_slots = {global_slots}")
    print(f"  global_min_pcnt      = {global_min_pcnt}")
    print(f"  global_max_pcnt      = {global_max_pcnt}")
    print(f"  global_g3_max_l2diff = {global_g3_max_abs_l2}")
    print(f"  wrote {out_json}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
