#!/usr/bin/env python3
# ab-sweep.py RUNS.tsv: builds named TREE@SHIFT; for each unit and tree the mean over the placements of each
# placement's median, with the least and the most, and each tree against the first.
import sys, collections, statistics
rows = collections.defaultdict(lambda: collections.defaultdict(list))
trees = []; units = []
for line in open(sys.argv[1]):
    r, unit, build, rest = line.rstrip("\n").split("\t")
    tree, shift = build.split("@")
    d = dict(kv.split("=") for kv in rest.split())
    for k, v in d.items(): rows[(unit, tree, shift)][k].append(float(v))
    if tree not in trees: trees.append(tree)
    if unit not in units: units.append(unit)
def stat(unit, tree, key):
    meds = [statistics.median(v[key]) for (u, t, s), v in rows.items() if u == unit and t == tree]
    return statistics.mean(meds), min(meds), max(meds), len(meds)
base = trees[0]
print("%-20s %-6s %24s %28s %10s %12s %9s" % ("unit", "tree", "ms: mean (least-most)", "user Mcyc: mean (least-most)", "kern Mcyc", "instr M", "miss K"))
tot = collections.defaultdict(float); totc = collections.defaultdict(float)
for u in units:
    for t in trees:
        ms = stat(u, t, "task-clock"); cu = stat(u, t, "cycles:u"); ck = stat(u, t, "cycles:k"); ins = stat(u, t, "instructions:u"); mis = stat(u, t, "branch-misses:u")
        if u != "sqlite3": tot[t] += ms[0]; totc[t] += cu[0]
        b = stat(u, base, "task-clock"); bc = stat(u, base, "cycles:u")
        print("%-20s %-6s %8.3f (%7.3f-%7.3f) %9.2f (%7.2f-%7.2f) %10.2f %12.3f %9.1f   ms %+6.2f%%  user cycles %+6.2f%%  [%d placements]" % (u, t, ms[0], ms[1], ms[2], cu[0] / 1e6, cu[1] / 1e6, cu[2] / 1e6, ck[0] / 1e6, ins[0] / 1e6, mis[0] / 1e3, 100 * (ms[0] / b[0] - 1), 100 * (cu[0] / bc[0] - 1), ms[3]))
for t in trees:
    print("RAD's five units, %-6s %9.3f ms %+6.2f%%   user cycles %9.2f M %+6.2f%%" % (t, tot[t], 100 * (tot[t] / tot[base] - 1), totc[t] / 1e6, 100 * (totc[t] / totc[base] - 1)))
