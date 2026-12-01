#!/usr/bin/env python3
# ab-sum.py RUNS.tsv [BASE]: medians by unit and build, and each build against BASE (the first build by default).
import sys, collections, statistics
rows = collections.defaultdict(lambda: collections.defaultdict(list))
order = []; units = []
for line in open(sys.argv[1]):
    r, unit, build, rest = line.rstrip("\n").split("\t")
    d = dict(kv.split("=") for kv in rest.split())
    for k, v in d.items(): rows[(unit, build)][k].append(float(v))
    if build not in order: order.append(build)
    if unit not in units: units.append(unit)
base = sys.argv[2] if len(sys.argv) > 2 else order[0]
med = lambda u, b, k: statistics.median(rows[(u, b)][k])
print("%-20s %-10s %9s %10s %9s %12s %9s %7s %8s" % ("unit", "build", "ms", "user Mcyc", "kern Mcyc", "instr M", "miss K", "faults", "vs base"))
total = collections.defaultdict(float)
for u in units:
    for b in order:
        if (u, b) not in rows: continue
        ms = med(u, b, "task-clock"); total[b] += ms if u != "sqlite3" else 0
        print("%-20s %-10s %9.3f %10.2f %9.2f %12.3f %9.1f %7.0f %+7.2f%%" % (u, b, ms, med(u, b, "cycles:u") / 1e6, med(u, b, "cycles:k") / 1e6, med(u, b, "instructions:u") / 1e6, med(u, b, "branch-misses:u") / 1e3, med(u, b, "page-faults"), 100.0 * (ms / med(u, base, "task-clock") - 1.0)))
for b in order:
    print("RAD's five units, %-10s %9.3f ms  %+7.2f%%" % (b, total[b], 100.0 * (total[b] / total[base] - 1.0)))
