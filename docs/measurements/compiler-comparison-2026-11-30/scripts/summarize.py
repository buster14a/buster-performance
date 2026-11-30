#!/usr/bin/env python3
# summarize.py RESULTS_DIR: medians of the compile jobs (all units; and the units every config compiled), and of the
# runtime jobs, by config.
import os, statistics, sys
R = sys.argv[1]
CONFIGS = "tcc clang-O0 clang-O3 gcc-O0 gcc-O3 buster-tape buster-direct buster-tier0 buster-tier1".split()
def perf(path):
    d = {}
    for line in open(path):
        f = line.strip().split(",")
        if len(f) > 3 and not line.startswith("#"):
            try: d[f[2]] = float(f[0])
            except ValueError: pass
    return d
def wall(path):
    line = [l for l in open(path) if l.startswith("wall_ns ")][-1].split()
    assert line[3] == "0" or "/compile/" in path, f"{path}: a run failed"
    return int(line[1])
print("## compile time (median of timed rounds; CPU 2)")
for corpus in ["sqlite", "lua", "musl"]:
    statuses = {}
    rows = {}
    for c in CONFIGS:
        d = f"{R}/compile/{corpus}/{c}"
        if not os.path.exists(f"{d}/done"): continue
        rounds = sorted(int(n.split(".")[1]) for n in os.listdir(d) if n.startswith("wall.") and n != "wall.0")
        st = [[l.split() for l in open(f"{d}/status.{r}")] for r in rounds]
        statuses[c] = [int(x[1]) for x in st[0]]
        rows[c] = (rounds, st, d)
    common = [i for i in range(len(next(iter(statuses.values())))) if all(s[i] == 0 for s in statuses.values())] if statuses else []
    print(f"\n### {corpus}: units {len(next(iter(statuses.values()), []))}, compiled by every config {len(common)}")
    print("config | failed | wall ms (all) | wall ms (common) | task-clock ms | user Mcycles | user Minstr | kernel Mcycles")
    for c in CONFIGS:
        if c not in rows: continue
        rounds, st, d = rows[c]
        walls = [wall(f"{d}/wall.{r}") / 1e6 for r in rounds]
        cw = [sum(int(st[k][i][2]) for i in common) / 1e6 for k in range(len(rounds))]
        ps = [perf(f"{d}/perf.{r}") for r in rounds]
        m = lambda key: statistics.median(p.get(key, 0) for p in ps)
        print(f"{c} | {sum(1 for x in statuses[c] if x)} | {statistics.median(walls):.1f} | {statistics.median(cw):.1f} | {m('task-clock'):.1f} | {m('cycles:u')/1e6:.0f} | {m('instructions:u')/1e6:.0f} | {m('cycles:k')/1e6:.0f}")
print("\n## run time (median of rounds 1..N; CPU 2)")
rt = f"{R}/runtime"
for prog in ["speedtest1", "musl", "arithmetic", "calls", "closures", "strings", "tables"]:
    d = f"{rt}/{prog}"
    if not os.path.exists(f"{d}/done"): continue
    print(f"\n### {prog}\nconfig | wall ms | user Mcycles | user Minstr | IPC")
    for c in CONFIGS:
        rs = sorted(int(n.split(".")[-2]) for n in os.listdir(d) if n.startswith(c + ".") and n.endswith(".wall"))
        rs = [r for r in rs if r > 0]
        if not rs: continue
        try: w = statistics.median(wall(f"{d}/{c}.{r}.wall") / 1e6 for r in rs)
        except AssertionError: print(f"{c} | not built | | |"); continue
        ps = [perf(f"{d}/{c}.{r}.perf") for r in rs]
        cy = statistics.median(p.get("cycles:u", 0) for p in ps); ins = statistics.median(p.get("instructions:u", 0) for p in ps)
        print(f"{c} | {w:.1f} | {cy/1e6:.0f} | {ins/1e6:.0f} | {ins/cy if cy else 0:.2f}")
