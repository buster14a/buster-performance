#!/usr/bin/env python3
import json, os, subprocess, sys
from collections import Counter

raw = sys.argv[1]
bind = sys.argv[2]
arms = sys.argv[3].split(",")
lbr_arms = sys.argv[4].split(",") if len(sys.argv) > 4 and sys.argv[4] else []
placements = [int(x) for x in sys.argv[5].split(",")] if len(sys.argv) > 5 else [0, 1040, 2096]

print(f"=== PAIRED COLD TIMINGS ({os.path.basename(raw)}) ===")
for P in placements:
    pf = f"{raw}/pair_p{P}.txt"
    if not os.path.exists(pf): continue
    print(f"--- p{P} ---")
    for line in open(pf):
        if line.strip(): print("  " + line.rstrip())

print("\n=== 4-PMC PERF STAT (p0) ===")
def load_perf(arm):
    m = {}
    for p in [f"{raw}/perfA_{arm}.json", f"{raw}/perfB_{arm}.json"]:
        if not os.path.exists(p): continue
        for line in open(p):
            d = json.loads(line)
            m[d.get("event", "")] = (float(d.get("counter-value", 0)), float(d.get("pcnt-running", 100.0)))
    return m

st = load_perf(arms[0])
for arm in arms:
    m = load_perf(arm)
    if not m: continue
    cu, rcu = m["cycles:u"]; ck, rck = m["cycles:k"]
    ins, rins = m["instructions:u"]; bm, rbm = m["branch-misses:u"]
    l1i, rl1i = m["L1-icache-load-misses:u"]; oc, roc = m["op_cache_hit_miss.op_cache_miss:u"]
    l1d, rl1d = m["L1-dcache-load-misses:u"]; fe, rfe = m["r1000001a0:u"]
    min_run = min(rcu, rck, rins, rbm, rl1i, roc, rl1d, rfe)
    d_cu = (cu - st["cycles:u"][0]) / 1e6
    d_ins = (ins - st["instructions:u"][0]) / 1e6
    d_bm = (bm - st["branch-misses:u"][0]) / 1e3
    d_l1i = (l1i - st["L1-icache-load-misses:u"][0]) / 1e3
    d_oc = (oc - st["op_cache_hit_miss.op_cache_miss:u"][0]) / 1e6
    d_fe = (fe - st["r1000001a0:u"][0]) / 1e6
    print(f"{arm:5s}: cyc_u={cu/1e6:7.2f}M ({d_cu:+6.2f}M) cyc_k={ck/1e6:5.2f}M ins={ins/1e6:7.2f}M ({d_ins:+6.2f}M) IPC={ins/cu:.3f} bmiss={bm/1e3:7.1f}K ({d_bm:+6.1f}K) L1I={l1i/1e3:6.1f}K ({d_l1i:+6.1f}K) OC={oc/1e6:5.2f}M ({d_oc:+5.2f}M) L1D={l1d/1e3:6.1f}K FE={fe/1e6:6.1f}M ({d_fe:+5.1f}M) minRun={min_run:.1f}%")

if lbr_arms:
    tf = f"{raw}/lbr_throttle.txt"
    if os.path.exists(tf):
        print("\n=== LBR THROTTLE ===")
        print(open(tf).read().strip())
    print("\n=== TOP 10 ZERO-SKID LBR MISPREDICT PCs ===")
    for arm in lbr_arms:
        df = f"{raw}/lbr_{arm}.data"
        if not os.path.exists(df): continue
        out = subprocess.check_output(["perf", "script", "-i", df, "-F", "brstack"], text=True, stderr=subprocess.DEVNULL)
        c = Counter(); tot = 0
        for line in out.splitlines():
            parts = line.strip().split()
            if not parts: continue
            e0 = parts[0].split("/")
            if len(e0) >= 3 and e0[2] == "M": c[e0[0]] += 1; tot += 1
        print(f"--- {arm} (M_samples={tot}) ---")
        for pc, cnt in c.most_common(10):
            res = subprocess.check_output(["addr2line", "-e", f"{bind}/buster-wf-cc-{arm}-p0-g", "-f", pc], text=True).splitlines()
            fn = res[0] if len(res) > 0 else "?"
            loc = os.path.basename(res[1]) if len(res) > 1 else "?"
            print(f"  {pc} {cnt:5d} ({100.0*cnt/max(tot,1):5.2f}%)  {fn} @ {loc}")
