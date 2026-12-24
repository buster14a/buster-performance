#!/usr/bin/env python3
"""Analyze 9700X Bake-Off B4 (#5525 Opt-10.2) 4-event non-multiplexed cold and warm perf results."""
import csv
import os
import re
import statistics
import sys
from collections import defaultdict


def load_tsv(path):
    rows = []
    if not os.path.exists(path):
        return rows
    with open(path, newline="") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            rows.append(row)
    return rows


def to_float(s):
    try:
        return float(s)
    except Exception:
        return 0.0


def parse_info(info):
    out = {}
    for m in re.finditer(r"(\w+)=([0-9.]+)", info or ""):
        out[m.group(1)] = float(m.group(2))
    return out


def main():
    res_dir = sys.argv[1] if len(sys.argv) > 1 else "."
    cold_core = load_tsv(os.path.join(res_dir, "cold_core.tsv"))
    cold_aux = load_tsv(os.path.join(res_dir, "cold_aux.tsv"))
    warm_core = load_tsv(os.path.join(res_dir, "warm_core_0_16.tsv")) + load_tsv(os.path.join(res_dir, "warm_core_32_48.tsv"))
    warm_aux = load_tsv(os.path.join(res_dir, "warm_aux_p0.tsv"))

    all_rows = cold_core + cold_aux + warm_core + warm_aux
    counts = {}
    for row in all_rows:
        info = parse_info(row.get("wall_info", ""))
        key = (row["corpus"], row["gran"])
        if "insns" in info and key not in counts:
            counts[key] = (
                int(info.get("insns", 0)),
                int(info.get("orig_mops", info.get("insns", 0))),
            )

    print("=== WORKLOAD DENOMINATORS ===")
    for k, (insns, mops) in sorted(counts.items()):
        print(f"  {k[0]:20s} ({k[1]:4s}): logical_insns={insns:7d}  orig_mops={mops:7d}")

    bad_pct = [r for r in all_rows if to_float(r.get("min_pct", "0")) < 99.9]
    print(f"\nPerf multiplexing check (min_pct < 99.9%): {len(bad_pct)} / {len(all_rows)} rows")
    for b in bad_pct[:10]:
        print("  MULTIPLEX:", b.get("corpus"), b.get("mode"), b.get("arm"), b.get("min_pct"))

    # 1. Cold single-process (paired per round: mode - setup-only)
    print("\n=== COLD SINGLE-PROCESS (median of 5 core / 3 aux rounds, mode minus setup-only) ===")
    cc_map = {}
    for r in cold_core:
        k = (r["corpus"], r["gran"], int(r["arm"]), int(r["round"]), r["mode"])
        cc_map[k] = {
            "cu": to_float(r["cycles_u"]),
            "iu": to_float(r["insns_u"]),
            "bu": to_float(r["branches_u"]),
            "bm": to_float(r["bmiss_u"]),
            "ns": parse_info(r.get("wall_info", "")).get("ns_enc", 0.0),
        }
    ca_map = {}
    for r in cold_aux:
        k = (r["corpus"], r["gran"], int(r["arm"]), int(r["round"]), r["mode"])
        ca_map[k] = {
            "cu": to_float(r["cycles_u"]),
            "ck": to_float(r["cycles_k"]),
            "l1i": to_float(r["l1i_miss_u"]),
            "opc": to_float(r["opc_miss_u"]),
        }

    corpora = sorted({(r["corpus"], r["gran"]) for r in cold_core + warm_core})
    for corpus, gran in corpora:
        insns, mops = counts.get((corpus, gran), (1, 1))
        print(f"\n--- Cold: {corpus} ({gran}, insns={insns}, mops={mops}) ---")
        print(
            f"{'Mode':13s} {'Arm':4s} {'M cyc:u':>9s} {'cyc/ins':>8s} {'cyc/mop':>8s} {'inc_k':>8s} "
            f"{'ins/ins':>8s} {'bm/ins':>8s} {'IPC':>6s} {'L1I_m':>8s} {'OpC_m':>8s} {'us_enc':>8s}"
        )
        for mode in ["encode-only", "encode-relax"]:
            for arm in [1, 2, 3]:
                dc = defaultdict(list)
                for rd in range(5):
                    a = cc_map.get((corpus, gran, arm, rd, mode))
                    s = cc_map.get((corpus, gran, arm, rd, "setup-only"))
                    if a and s:
                        for f in ["cu", "iu", "bu", "bm"]:
                            dc[f].append(a[f] - s[f])
                        dc["ns"].append(a["ns"])
                da = defaultdict(list)
                for rd in range(3):
                    a = ca_map.get((corpus, gran, arm, rd, mode))
                    s = ca_map.get((corpus, gran, arm, rd, "setup-only"))
                    if a and s:
                        for f in ["ck", "l1i", "opc"]:
                            da[f].append(a[f] - s[f])
                if not dc["cu"]:
                    continue
                cu = statistics.median(dc["cu"])
                iu = statistics.median(dc["iu"])
                bm = statistics.median(dc["bm"])
                ns = statistics.median(dc["ns"])
                ck = statistics.median(da["ck"]) if da["ck"] else 0.0
                l1i = statistics.median(da["l1i"]) if da["l1i"] else 0.0
                opc = statistics.median(da["opc"]) if da["opc"] else 0.0
                ipc = iu / cu if cu > 0 else 0.0
                print(
                    f"{mode:13s} arm{arm} {cu/1e6:9.3f} {cu/insns:8.2f} {cu/mops:8.2f} {ck/1e3:7.1f}k "
                    f"{iu/insns:8.2f} {bm/insns:8.4f} {ipc:6.2f} {l1i:8.0f} {opc:8.0f} {ns/1e3:8.1f}"
                )

    # 2. Warm steady-state across 4 placements (0, 16, 32, 48 B)
    print("\n=== WARM STEADY-STATE ACROSS 4 PLACEMENTS (0, 16, 32, 48 B) ===")
    wc_map = {}
    for r in warm_core:
        k = (r["corpus"], r["gran"], r["mode"], int(r["arm"]), int(r["pad"]), int(r["round"]), int(r["iters"]))
        wc_map[k] = {
            "cu": to_float(r["cycles_u"]),
            "iu": to_float(r["insns_u"]),
            "bu": to_float(r["branches_u"]),
            "bm": to_float(r["bmiss_u"]),
        }
    wa_map = {}
    for r in warm_aux:
        k = (r["corpus"], r["gran"], r["mode"], int(r["arm"]), int(r["iters"]))
        wa_map[k] = {
            "ck": to_float(r["cycles_k"]),
            "l1i": to_float(r["l1i_miss_u"]),
            "opc": to_float(r["opc_miss_u"]),
        }

    iter_pairs = {
        "sqlite3.wfenc": (20, 120),
        "sqlite3.wfo0": (20, 120),
        "synthetic.wfevex100": (20, 120),
        "lvm.wfenc": (100, 600),
        "raddbg.wfenc": (10, 50),
    }

    for corpus, gran in corpora:
        insns, mops = counts.get((corpus, gran), (1, 1))
        lo, hi = iter_pairs.get(corpus, (20, 120))
        dit = hi - lo
        print(f"\n--- Warm 4-pad: {corpus} ({gran}, insns={insns}, mops={mops}, d_iters={dit}) ---")
        print(
            f"{'Mode':13s} {'Arm':4s} {'Med M cyc':>9s} {'Spread%':>8s} {'cyc/ins':>8s} {'cyc/mop':>8s} "
            f"{'ins/ins':>8s} {'bm/ins':>8s} {'IPC':>6s} {'L1I_m':>7s} {'OpC_m':>7s} {'inc_k':>7s} {'p0/p16/p32/p48 (M)':>28s}"
        )
        for mode in ["encode-only", "encode-relax"]:
            for arm in [1, 2, 3]:
                pad_meds = []
                all_iu, all_bm = [], []
                for pad in [0, 16, 32, 48]:
                    rcu = []
                    for rd in range(3):
                        a = wc_map.get((corpus, gran, mode, arm, pad, rd, hi))
                        b = wc_map.get((corpus, gran, mode, arm, pad, rd, lo))
                        if a and b:
                            rcu.append((a["cu"] - b["cu"]) / dit)
                            all_iu.append((a["iu"] - b["iu"]) / dit)
                            all_bm.append((a["bm"] - b["bm"]) / dit)
                    if rcu:
                        pad_meds.append(statistics.median(rcu))
                if not pad_meds:
                    continue
                med_cu = statistics.median(pad_meds)
                spread = 100.0 * (max(pad_meds) - min(pad_meds)) / med_cu if med_cu > 0 else 0.0
                med_iu = statistics.median(all_iu)
                med_bm = statistics.median(all_bm)
                ipc = med_iu / med_cu if med_cu > 0 else 0.0
                ah = wa_map.get((corpus, gran, mode, arm, hi))
                al = wa_map.get((corpus, gran, mode, arm, lo))
                l1i = (ah["l1i"] - al["l1i"]) / dit if (ah and al) else 0.0
                opc = (ah["opc"] - al["opc"]) / dit if (ah and al) else 0.0
                ck = (ah["ck"] - al["ck"]) / dit if (ah and al) else 0.0
                pstr = "/".join(f"{x/1e6:.3f}" for x in pad_meds)
                print(
                    f"{mode:13s} arm{arm} {med_cu/1e6:9.3f} {spread:7.2f}% {med_cu/insns:8.2f} {med_cu/mops:8.2f} "
                    f"{med_iu/insns:8.2f} {med_bm/insns:8.4f} {ipc:6.2f} {l1i:7.0f} {opc:7.0f} {ck/1e3:6.1f}k {pstr:>28s}"
                )


if __name__ == "__main__":
    main()
