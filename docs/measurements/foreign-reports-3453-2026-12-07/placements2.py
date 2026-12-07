#!/usr/bin/env python3
# placements2.py DIR "BASE BUILD..." "SUFFIX...": the medians of link-foreign --time's header and symbol phases and
# of the whole link in DIR, in microseconds, for each build at each placement of its code (a suffix of the compiler's
# name, - for none), by both paths; each build's range and median over the placements, the ratio of its median to the
# first build's, and at how many placements it is above the first build.
import re, statistics, sys
directory = sys.argv[1]
builds = sys.argv[2].split()
suffixes = ["" if s == "-" else s for s in sys.argv[3].split()]
def read(path):
    phases = {"headers": [], "symbols": [], "total": []}
    for line in open(path):
        m = re.match(r"link-foreign: ([\d.]+) ms", line)
        if m:
            phases["total"].append(float(m.group(1)))
        m = re.search(r" headers ([\d.]+) symbols ([\d.]+) ", line)
        if m and line.startswith("  resolve"):
            phases["headers"].append(float(m.group(1)))
            phases["symbols"].append(float(m.group(2)))
    return {k: statistics.median(v) * 1000 for (k, v) in phases.items()}, len(phases["total"])
print("placements: " + " ".join(s or "0" for s in suffixes))
for path in ("vector", "scalar"):
    for phase in ("headers", "symbols", "total"):
        rows = {}
        for build in builds:
            rows[build] = [read(f"{directory}/{build}{s}-{path}.txt")[0][phase] for s in suffixes]
        base = rows[builds[0]]
        for build in builds:
            r = rows[build]
            above = sum(1 for (x, y) in zip(r, base) if x > y)
            print(f"{path:7}{phase:8}{build:5}" + " ".join(f"{x:6.0f}" for x in r) + f"  [{min(r):.0f}-{max(r):.0f}, median {statistics.median(r):.0f}, mean {statistics.mean(r):.1f}]" +
                  ("" if build == builds[0] else f"  median/base {statistics.median(r) / statistics.median(base):.3f}, mean/base {statistics.mean(r) / statistics.mean(base):.3f}, above base at {above} of {len(r)}"))
