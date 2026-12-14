#!/usr/bin/env python3
# placements.py DIR BASE HEAD SHIFT...: the medians of link-foreign --time's header and symbol phases in DIR, in
# microseconds, for each build at each placement of its code, by both paths, and each build's range over placements.
import re, statistics, sys
directory, base, head = sys.argv[1:4]
shifts = sys.argv[4:]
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
for path in ("vector", "scalar"):
    for phase in ("headers", "symbols", "total"):
        row = {}
        for build in (base, head):
            row[build] = []
            for s in shifts:
                name = build if s == "0" else f"{build}s{s}"
                t, n = read(f"{directory}/{name}-{path}.txt")
                row[build].append(t[phase])
        b, h = row[base], row[head]
        print(f"{path:7}{phase:9}" + " ".join(f"{x:6.0f}" for x in b) + f"  [{min(b):.0f}-{max(b):.0f}, median {statistics.median(b):.0f}]  |  " +
              " ".join(f"{x:6.0f}" for x in h) + f"  [{min(h):.0f}-{max(h):.0f}, median {statistics.median(h):.0f}]  ratio of medians {statistics.median(h) / statistics.median(b):.3f}")
