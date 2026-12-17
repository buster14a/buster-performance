#!/usr/bin/env python3
"""Parse Sub-Gate 2A (#5228) raw logs and compute medians, quartiles, per-round sums, and writer budgets."""
import math, re, sys
from collections import defaultdict

def quantiles(vals):
    s = sorted(vals)
    n = len(s)
    assert n > 0
    med = s[n // 2] if n % 2 == 1 else 0.5 * (s[n // 2 - 1] + s[n // 2])
    # Exact quartile positions for n=7: indices 1 (25th/Q1), 3 (50th/median), 5 (75th/Q3)
    q1 = s[n // 4]
    q3 = s[(3 * n) // 4]
    return med, q1, q3, s[0], s[-1]

def parse_wall(path):
    data = defaultdict(lambda: defaultdict(dict))  # data[wl][arm][round] = dict
    cur = None
    with open(path) as f:
        for line in f:
            line = line.strip()
            m = re.match(r"^run (\S+) (\d+) (\S+)$", line)
            if m:
                cur = (m.group(1), int(m.group(2)), m.group(3))
                continue
            m = re.match(r"^elapsed_ms ([0-9.]+) minflt (\d+) majflt (\d+) rss_kib (\d+)$", line)
            if m and cur:
                wl, rnd, arm = cur
                data[wl][arm][rnd] = {
                    "ms": float(m.group(1)),
                    "minflt": int(m.group(2)),
                    "majflt": int(m.group(3)),
                    "rss_kib": int(m.group(4)),
                }
                cur = None
    return data

def parse_perf(path):
    data = defaultdict(lambda: defaultdict(lambda: defaultdict(dict)))
    cur = None
    bad_pct = []
    with open(path) as f:
        for line in f:
            line = line.strip()
            m = re.match(r"^perf (\S+) (\d+) (\S+)$", line)
            if m:
                cur = (m.group(1), int(m.group(2)), m.group(3))
                continue
            if cur and "," in line and not line.startswith("locked "):
                parts = line.split(",")
                if len(parts) >= 5:
                    val_s, _, ev, run_ns, pct_s = parts[:5]
                    if ev in ("cycles:u", "cycles:k", "minor-faults"):
                        wl, rnd, arm = cur
                        val = float(val_s)
                        pct = float(pct_s) if pct_s else 0.0
                        if pct < 99.5:
                            bad_pct.append((wl, rnd, arm, ev, pct))
                        data[wl][arm][rnd][ev] = val
    return data, bad_pct

def main():
    res_dir = sys.argv[1]
    w_wf = parse_wall(f"{res_dir}/wall_wf.txt")
    w_cc = parse_wall(f"{res_dir}/wall_cc.txt")
    perf, bad_pct = parse_perf(f"{res_dir}/perf_all.txt")
    print(f"perf multiplexing warnings (<99.5%): {len(bad_pct)}")
    if bad_pct:
        print("WARNING:", bad_pct[:10])

    # GPT-6 locked gates from #5228
    gpt6_gates = {
        "lua33": {"compile": 9.301, "llvm_ar": 4.673, "gnu_ar": 7.838, "total_llvm": 13.975, "gate20": 11.180},
        "musl1336": {"compile": 28.257, "llvm_ar": 8.950, "gnu_ar": 83.858, "total_llvm": 37.258, "gate20": 29.806},
    }

    for wl in ("lua33", "musl1336"):
        print(f"\n==================== {wl} (rounds 1..7, n=7 after round 0 warmup) ====================")
        print(f"{'arm':16s} | {'med ms':>8s} | {'Q1..Q3 ms':>17s} | {'uCyc M':>8s} | {'kCyc M':>8s} | {'totCyc M':>8s} | {'minflt(p)':>9s} | {'minflt(r)':>9s} | {'RSS KiB':>8s}")
        print("-" * 112)
        summary = {}
        for src_name, wdict, arm_key, perf_key in [
            ("wf_new",     w_wf, "wf_new",     "wf_new"),
            ("wf_over",    w_wf, "wf_over",    "wf_over"),
            ("wf_nowrite", w_wf, "wf_nowrite", "wf_nowrite"),
            ("wf_llvm-ar", w_wf, "wf_llvm-ar", "llvm-ar"),
            ("wf_ar",      w_wf, "wf_ar",      "ar"),
            ("cc_new",     w_cc, "cc_new",     "cc_new"),
            ("cc_over",    w_cc, "cc_over",    "cc_over"),
            ("cc_llvm-ar", w_cc, "cc_llvm-ar", "llvm-ar"),
            ("cc_ar",      w_cc, "cc_ar",      "ar"),
        ]:
            rounds = [r for r in range(1, 8) if r in wdict[wl].get(arm_key, {})]
            ms_vals = [wdict[wl][arm_key][r]["ms"] for r in rounds]
            flt_r = [wdict[wl][arm_key][r]["minflt"] for r in rounds]
            rss_v = [wdict[wl][arm_key][r]["rss_kib"] for r in rounds]
            med, q1, q3, mn, mx = quantiles(ms_vals)
            flt_r_med = quantiles(flt_r)[0]
            rss_med = quantiles(rss_v)[0]

            p_rounds = [r for r in range(1, 8) if r in perf[wl].get(perf_key, {})]
            uc = quantiles([perf[wl][perf_key][r]["cycles:u"] / 1e6 for r in p_rounds])[0]
            kc = quantiles([perf[wl][perf_key][r]["cycles:k"] / 1e6 for r in p_rounds])[0]
            tc = quantiles([(perf[wl][perf_key][r]["cycles:u"] + perf[wl][perf_key][r]["cycles:k"]) / 1e6 for r in p_rounds])[0]
            pf = quantiles([perf[wl][perf_key][r]["minor-faults"] for r in p_rounds])[0]

            summary[src_name] = {"med": med, "q1": q1, "q3": q3, "uc": uc, "kc": kc, "tc": tc, "pf": pf, "flt_r": flt_r_med, "rss": rss_med}
            print(f"{src_name:16s} | {med:8.3f} | {q1:7.3f} .. {q3:7.3f} | {uc:8.3f} | {kc:8.3f} | {tc:8.3f} | {pf:9.1f} | {flt_r_med:9.1f} | {rss_med:8.0f}")

        # Per-round sums (matching GPT-6's methodology)
        wf_llvm_sums = [w_wf[wl]["wf_new"][r]["ms"] + w_wf[wl]["wf_llvm-ar"][r]["ms"] for r in range(1, 8)]
        wf_gnu_sums  = [w_wf[wl]["wf_new"][r]["ms"] + w_wf[wl]["wf_ar"][r]["ms"] for r in range(1, 8)]
        cc_llvm_sums = [w_cc[wl]["cc_new"][r]["ms"] + w_cc[wl]["cc_llvm-ar"][r]["ms"] for r in range(1, 8)]
        cc_gnu_sums  = [w_cc[wl]["cc_new"][r]["ms"] + w_cc[wl]["cc_ar"][r]["ms"] for r in range(1, 8)]

        wf_new_vs_nw = [w_wf[wl]["wf_new"][r]["ms"] - w_wf[wl]["wf_nowrite"][r]["ms"] for r in range(1, 8)]
        wf_ovr_vs_nw = [w_wf[wl]["wf_over"][r]["ms"] - w_wf[wl]["wf_nowrite"][r]["ms"] for r in range(1, 8)]
        wf_new_vs_ovr = [w_wf[wl]["wf_new"][r]["ms"] - w_wf[wl]["wf_over"][r]["ms"] for r in range(1, 8)]
        cc_new_vs_ovr = [w_cc[wl]["cc_new"][r]["ms"] - w_cc[wl]["cc_over"][r]["ms"] for r in range(1, 8)]

        wf_llvm_med, wf_llvm_q1, wf_llvm_q3, _, _ = quantiles(wf_llvm_sums)
        wf_gnu_med, wf_gnu_q1, wf_gnu_q3, _, _ = quantiles(wf_gnu_sums)
        cc_llvm_med, cc_llvm_q1, cc_llvm_q3, _, _ = quantiles(cc_llvm_sums)
        cc_gnu_med, cc_gnu_q1, cc_gnu_q3, _, _ = quantiles(cc_gnu_sums)

        io_new_med = quantiles(wf_new_vs_nw)[0]
        io_ovr_med = quantiles(wf_ovr_vs_nw)[0]
        new_minus_ovr_wf = quantiles(wf_new_vs_ovr)[0]
        new_minus_ovr_cc = quantiles(cc_new_vs_ovr)[0]

        g = gpt6_gates[wl]
        wf_gate20 = 0.80 * wf_llvm_med
        cc_gate20 = 0.80 * cc_llvm_med

        # Writer budgets:
        # 1. Direct buster-wf against GPT-6 fixed gate & against adjacent buster-wf 20% gate
        budget_wf_vs_gpt6 = g["gate20"] - summary["wf_nowrite"]["med"]
        budget_wf_vs_adj  = wf_gate20 - summary["wf_nowrite"]["med"]
        # 2. Calibrated production buster-wf-cc --no-write floor = cc_new - (wf_new - wf_nowrite)
        cc_nowrite_est = summary["cc_new"]["med"] - io_new_med
        budget_cc_vs_gpt6 = g["gate20"] - cc_nowrite_est
        budget_cc_vs_adj  = cc_gate20 - cc_nowrite_est

        print(f"\n  Per-round totals ({wl}):")
        print(f"    buster-wf    + llvm-ar : median {wf_llvm_med:.3f} ms (Q1..Q3 {wf_llvm_q1:.3f}..{wf_llvm_q3:.3f}) -> adj 20% gate <= {wf_gate20:.3f} ms")
        print(f"    buster-wf    + GNU ar  : median {wf_gnu_med:.3f} ms (Q1..Q3 {wf_gnu_q1:.3f}..{wf_gnu_q3:.3f})")
        print(f"    buster-wf-cc + llvm-ar : median {cc_llvm_med:.3f} ms (Q1..Q3 {cc_llvm_q1:.3f}..{cc_llvm_q3:.3f}) -> adj 20% gate <= {cc_gate20:.3f} ms (GPT-6 ref: {g['total_llvm']:.3f} -> <= {g['gate20']:.3f} ms)")
        print(f"    buster-wf-cc + GNU ar  : median {cc_gnu_med:.3f} ms (Q1..Q3 {cc_gnu_q1:.3f}..{cc_gnu_q3:.3f})")
        print(f"\n  Loose-.o I/O cost deltas ({wl}, median of per-round diffs):")
        print(f"    wf_new  - wf_nowrite (new tmpfs files)      : {io_new_med:+.3f} ms  (kCyc {summary['wf_new']['kc'] - summary['wf_nowrite']['kc']:+.3f} M, totCyc {summary['wf_new']['tc'] - summary['wf_nowrite']['tc']:+.3f} M)")
        print(f"    wf_over - wf_nowrite (overwrite tmpfs files): {io_ovr_med:+.3f} ms  (kCyc {summary['wf_over']['kc'] - summary['wf_nowrite']['kc']:+.3f} M, totCyc {summary['wf_over']['tc'] - summary['wf_nowrite']['tc']:+.3f} M)")
        print(f"    wf_new  - wf_over                           : {new_minus_ovr_wf:+.3f} ms")
        print(f"    cc_new  - cc_over                           : {new_minus_ovr_cc:+.3f} ms")
        print(f"    wf_new  - cc_new (dynamic vs static driver) : {summary['wf_new']['med'] - summary['cc_new']['med']:+.3f} ms  (kCyc {summary['wf_new']['kc'] - summary['cc_new']['kc']:+.3f} M, uCyc {summary['wf_new']['uc'] - summary['cc_new']['uc']:+.3f} M)")
        print(f"\n  In-memory archive writer budget ({wl}):")
        print(f"    Direct buster-wf  vs GPT-6 gate ({g['gate20']:.3f} ms): {budget_wf_vs_gpt6:+.3f} ms  (wf_nowrite={summary['wf_nowrite']['med']:.3f} ms)")
        print(f"    Direct buster-wf  vs adj   gate ({wf_gate20:.3f} ms): {budget_wf_vs_adj:+.3f} ms")
        print(f"    Calib  wf-cc est  vs GPT-6 gate ({g['gate20']:.3f} ms): {budget_cc_vs_gpt6:+.3f} ms  (cc_nowrite_est={cc_nowrite_est:.3f} ms)")
        print(f"    Calib  wf-cc est  vs adj   gate ({cc_gate20:.3f} ms): {budget_cc_vs_adj:+.3f} ms")

if __name__ == "__main__":
    main()
