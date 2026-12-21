#!/usr/bin/env python3
# Reads 9700x/six-runs/*/replay_*.txt and stages.txt; prints the record's tables.
# usage: python3 analysis/table.py   (from the record's directory)
import glob, os, re, statistics as st
CYC_PER_TICK = 51950101 / 36098822  # 9700x/six-runs/tsc.txt: cycles over TSC ticks of a stock sqlite3.c compile
def total(path):
    for line in open(path):
        if line.startswith("TOTAL"):
            f = line.replace("|", " ").split()
            return dict(units=int(f[1]), toks=int(f[2]), t1_all=float(f[3]), re_units=int(f[4]), re_toks=int(f[5]),
                        t=[float(x) for x in f[6:12]], diff=int(f[-1]))
def moved(path):
    for line in open(path):
        if line.startswith("units of a replayed class"):
            return int(line.split()[-1])
def stage(path):
    out = {}
    for line in open(path):
        f = line.split()
        if f and f[0] == "FUNC_BODY" and "cyc" not in out:
            out.update(cyc=float(f[1]), ins=float(f[2]), bmiss=float(f[5]))
        if line.startswith("uninstrumented_ref"):
            out["all"] = float(re.search(r"cycles=([0-9.]+)M", line).group(1))
    return out
print("cycles a TSC tick: %.3f" % CYC_PER_TICK)
print()
print("corpus  body_toks  replayed_units  replayed_toks  share  moved_state  diff | raw ratios run2..6 over run1 | timer-corrected run2, run6")
rows = {}
for c in ("sqlite", "shell", "raddbg", "radbin", "lnk"):
    e0 = [total(p) for p in sorted(glob.glob("9700x/six-runs/%s/replay_e0_*.txt" % c))]
    e1 = [total(p) for p in sorted(glob.glob("9700x/six-runs/%s/replay_e1_*.txt" % c))]
    t0 = [st.mean(r["t"][i] for r in e0) for i in range(6)]
    t1 = [st.mean(r["t"][i] for r in e1) for i in range(6)]
    inc = [t1[i] - t0[i] for i in range(6)]          # one more timer reading in every run
    cor = [t0[i] - inc[i] for i in range(6)]         # if the run's own reading costs what an added one does
    raw = [t0[i] / t0[0] for i in range(1, 6)]
    r = e0[0]; s = stage("9700x/six-runs/%s/stages.txt" % c)
    rows[c] = (r, t0, inc, cor, s)
    print("%-7s %9d %9d %9d  %4.1f%% %7d %5d | %s | %.3f %.3f" % (c, r["toks"], r["re_units"], r["re_toks"], 100.0 * r["re_toks"] / r["toks"],
          moved(sorted(glob.glob("9700x/six-runs/%s/replay_e0_*.txt" % c))[0]), sum(x["diff"] for x in e0 + e1),
          " ".join("%.3f" % x for x in raw), cor[1] / cor[0], cor[5] / cor[0]))
print()
print("corpus  ticks a replayed unit, run 1..6 | one more reading costs, run 1..6 (ticks a unit)")
for c, (r, t0, inc, cor, s) in rows.items():
    print("%-7s %s | %s" % (c, " ".join("%6.1f" % (x * 1e6 / r["re_units"]) for x in t0), " ".join("%5.1f" % (x * 1e6 / r["re_units"]) for x in inc)))
print()
print("corpus  cycles a replayed token: run 1, run 2, run 6 (raw) | run 1, run 6 (timer-corrected) | stock FUNC_BODY: M cycles, cycles a body token, mispredicts a body token | tax at the raw and corrected run-6 ratio, M cycles, and its share of the warm compile")
for c, (r, t0, inc, cor, s) in rows.items():
    k = 1e6 * CYC_PER_TICK / r["re_toks"]
    lo = 1.0 - t0[5] / t0[0]; hi = 1.0 - cor[5] / cor[0]
    print("%-7s %5.1f %5.1f %5.1f | %5.1f %5.1f | %7.3f %5.1f %5.3f | %5.2f to %5.2f, %4.1f%% to %4.1f%% of %.2f" % (c, t0[0] * k, t0[1] * k, t0[5] * k, cor[0] * k, cor[5] * k,
          s["cyc"], s["cyc"] * 1e6 / r["toks"], s["bmiss"] * 1e3 / r["toks"], s["cyc"] * lo, s["cyc"] * hi, 100 * s["cyc"] * lo / s["all"], 100 * s["cyc"] * hi / s["all"], s["all"]))
