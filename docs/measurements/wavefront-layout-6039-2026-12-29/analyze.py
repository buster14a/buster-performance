#!/usr/bin/env python3
import sys, statistics
from collections import defaultdict

path = sys.argv[1]
ref_arm = sys.argv[2]

# corpus -> arm -> event -> list of (round, val)
data = defaultdict(lambda: defaultdict(lambda: defaultdict(list)))
bad_pct = []

with open(path) as f:
    hdr = f.readline()
    for line in f:
        parts = line.rstrip("\n").split("\t")
        if len(parts) < 7:
            continue
        corpus, rnd, arm, p, ev, val, pct = parts[:7]
        rnd = int(rnd)
        if rnd == 0:
            continue
        try:
            v = float(val)
        except ValueError:
            continue
        if pct and pct != "":
            try:
                if float(pct) < 99.5:
                    bad_pct.append((corpus, rnd, arm, ev, pct))
            except ValueError:
                pass
        data[corpus][arm][ev].append((rnd, v))

if bad_pct:
    print(f"WARNING: {len(bad_pct)} multiplexed rows (<99.5%)! First 5: {bad_pct[:5]}")
else:
    print("Multiplexing check: ALL rows >= 99.5% running.")

evs = [
    ("instructions:u", "insns"),
    ("cycles:u", "cycles"),
    ("task-clock", "clock"),
    ("branch-misses:u", "bmiss"),
    ("ic_cache_fill_l2:u", "ic_l2"),
    ("ic_tag_hit_miss.instruction_cache_miss:u", "ic_miss"),
    ("op_cache_hit_miss.op_cache_miss:u", "oc_miss"),
    ("de_no_dispatch_per_slot.no_ops_from_frontend:u", "fe_noop"),
]

for corpus in ["sqlite3", "shell", "lua33", "musl1336"]:
    if corpus not in data:
        continue
    arms = list(data[corpus].keys())
    print(f"\n==================== {corpus} (ref={ref_arm}) ====================")
    # Check rounds count
    ref_cyc = [v for _, v in data[corpus][ref_arm]["cycles:u"]]
    print(f"rounds={len(ref_cyc)}, ref cycles:u median={statistics.median(ref_cyc)/1e6:.3f}M (mean={statistics.mean(ref_cyc)/1e6:.3f}M, std={statistics.stdev(ref_cyc)/statistics.mean(ref_cyc)*100:.2f}%)")
    hdr_cols = " ".join(f"{short:>8}" for _, short in evs)
    print(f"{'arm':<20} {hdr_cols}   cyc_mean cyc_std%")
    ref_med = {ev: statistics.median([v for _, v in data[corpus][ref_arm][ev]]) for ev, _ in evs if data[corpus][ref_arm][ev]}
    ref_mean_cyc = statistics.mean(ref_cyc)
    for arm in arms:
        cols = []
        for ev, _ in evs:
            vals = [v for _, v in data[corpus][arm][ev]]
            if vals and ev in ref_med and ref_med[ev] > 0:
                cols.append(f"{statistics.median(vals)/ref_med[ev]:8.4f}")
            else:
                cols.append(f"{'-':>8}")
        cycs = [v for _, v in data[corpus][arm]["cycles:u"]]
        m_ratio = statistics.mean(cycs) / ref_mean_cyc if cycs else 0
        sd_pct = statistics.stdev(cycs) / statistics.mean(cycs) * 100 if len(cycs) > 1 else 0
        print(f"{arm:<20} " + " ".join(cols) + f"   {m_ratio:8.4f} {sd_pct:7.2f}%")
