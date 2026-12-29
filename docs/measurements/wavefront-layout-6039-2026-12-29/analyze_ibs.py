#!/usr/bin/env python3
import bisect, subprocess, sys
from collections import defaultdict

def load_syms(bin_path, obj_path):
    shdrs = {}
    out = subprocess.check_output(["readelf", "-SW", obj_path], text=True)
    for line in out.splitlines():
        line = line.strip()
        if line.startswith("[") and "]" in line:
            idx_s = line[1:line.index("]")].strip()
            if idx_s.isdigit():
                parts = line[line.index("]")+1:].split()
                if parts:
                    shdrs[int(idx_s)] = parts[0]
    sec_of = {}
    out = subprocess.check_output(["readelf", "-sW", obj_path], text=True)
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 8 and parts[3] == "FUNC" and parts[6].isdigit():
            sec_of[parts[7]] = shdrs.get(int(parts[6]), ".text")
    addrs, meta = [], []
    out = subprocess.check_output(["nm", "-nS", bin_path], text=True)
    for line in out.splitlines():
        p = line.split()
        if len(p) == 4 and p[2] in ("t", "T"):
            a = int(p[0], 16)
            sz = int(p[1], 16)
            addrs.append(a)
            meta.append((a, a + sz, p[3], sec_of.get(p[3], "other")))
    return addrs, meta

def analyze(arm, tsv_path, bin_path, obj_path):
    addrs, meta = load_syms(bin_path, obj_path)
    by_sec = defaultdict(lambda: [0, 0, 0, 0])  # total, ic, oc, lat
    by_fn = defaultdict(lambda: [0, 0, 0, 0])
    by_set = defaultdict(lambda: [0, 0, 0])    # total, ic, oc
    total = [0, 0, 0, 0]
    with open(tsv_path) as f:
        for line in f:
            p = line.strip().split("\t")
            if len(p) < 5: continue
            addr = int(p[0], 16)
            ic, oc, l2, lat = int(p[1]), int(p[2]), int(p[3]), int(p[4])
            total[0] += 1; total[1] += ic; total[2] += oc; total[3] += lat
            i = bisect.bisect_right(addrs, addr) - 1
            if i >= 0 and addr < meta[i][1]:
                _, _, fn, sec = meta[i]
            else:
                fn, sec = "<outside>", "<outside>"
            for d, k in ((by_sec, sec), (by_fn, f"{fn} ({sec})")):
                d[k][0] += 1; d[k][1] += ic; d[k][2] += oc; d[k][3] += lat
            s = (addr >> 6) & 63
            by_set[s][0] += 1; by_set[s][1] += ic; by_set[s][2] += oc
    return total, by_sec, by_fn, by_set

arms = [
    ("main_p0",         "/tmp/exp6039/exp1b/main_p0",         "/tmp/exp6039/inspect/main-p0.o"),
    ("main_hotbe_1584", "/tmp/exp6039/exp1b/main_hotbe_1584", "/tmp/exp6039/inspect/main-p0.o"),
    ("main_hotbe_2048", "/tmp/exp6039/exp1b/main_hotbe_2048", "/tmp/exp6039/inspect/main-p0.o"),
    ("main_p1584",      "/tmp/exp6039/exp1b/main_p1584",      "/tmp/exp6039/inspect/main-p1584.o"),
]
res = {}
for arm, bp, op in arms:
    res[arm] = analyze(arm, f"/tmp/exp6039/ibs/{arm}_sqlite3.tsv", bp, op)

print("=== TOTALS ===")
for arm, _, _ in arms:
    t = res[arm][0]
    print(f"  {arm:<18} samples={t[0]:6d}  ic_miss={t[1]:5d} ({t[1]/max(t[0],1)*100:5.2f}%)  oc_miss={t[2]:5d} ({t[2]/max(t[0],1)*100:5.2f}%)  avg_lat={t[3]/max(t[0],1):5.2f}")

print("\n=== IC MISSES BY SECTION ===")
secs = sorted(set(k for arm in res for k in res[arm][1]), key=lambda k: -res["main_p0"][1][k][1])
print(f"{'section':<24} " + " ".join(f"{a[:14]:>14}" for a, _, _ in arms))
for s in secs[:14]:
    vals = [res[a][1][s][1] for a, _, _ in arms]
    if max(vals) < 10: continue
    print(f"{s:<24} " + " ".join(f"{v:14d}" for v in vals))

print("\n=== OC MISSES BY SECTION ===")
secs = sorted(set(k for arm in res for k in res[arm][1]), key=lambda k: -res["main_p0"][1][k][2])
print(f"{'section':<24} " + " ".join(f"{a[:14]:>14}" for a, _, _ in arms))
for s in secs[:14]:
    vals = [res[a][1][s][2] for a, _, _ in arms]
    if max(vals) < 20: continue
    print(f"{s:<24} " + " ".join(f"{v:14d}" for v in vals))

print("\n=== TOP 20 FUNCTIONS BY IC_MISS DELTA (main_p0 vs main_hotbe_1584 / main_p1584) ===")
fns = sorted(set(k for arm in res for k in res[arm][2]), key=lambda k: -res["main_p0"][2][k][1])
print(f"{'function (section)':<48} {'p0_ic':>6} {'hbe_ic':>6} {'p15_ic':>6} | {'p0_oc':>6} {'hbe_oc':>6} {'p15_oc':>6}")
for fn in fns[:22]:
    a0, ah, ap = res["main_p0"][2][fn], res["main_hotbe_1584"][2][fn], res["main_p1584"][2][fn]
    print(f"{fn[:48]:<48} {a0[1]:6d} {ah[1]:6d} {ap[1]:6d} | {a0[2]:6d} {ah[2]:6d} {ap[2]:6d}")

print("\n=== L1I SET DISTRIBUTION OF IC_MISS (sets 0..63, sorted by main_p0 ic_miss) ===")
top_sets = sorted(range(64), key=lambda s: -res["main_p0"][3][s][1])
print(f"{'set':>4} {'p0_ic':>7} {'hbe1584':>8} {'hbe2048':>8} {'p1584':>8} | {'p0_tot':>7}")
for s in top_sets[:20]:
    print(f"{s:4d} {res['main_p0'][3][s][1]:7d} {res['main_hotbe_1584'][3][s][1]:8d} {res['main_hotbe_2048'][3][s][1]:8d} {res['main_p1584'][3][s][1]:8d} | {res['main_p0'][3][s][0]:7d}")
