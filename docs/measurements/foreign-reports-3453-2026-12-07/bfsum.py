#!/usr/bin/env python3
# bfsum.py DIR BASE HEAD [SHIFTED...]: benchmark-foreign's headers and symbols medians by the vector path in DIR/NAME.txt,
# each configuration's median over the rounds, and HEAD's over BASE's. Further names are listed beside them.
import re, statistics, sys
directory = sys.argv[1]
names = sys.argv[2:]
def read(path):
    rows = {}
    shape = kind = ""
    for line in open(path):
        m = re.match(r"(\d+) workers", line)
        if m: shape = m.group(1)
        m = re.match(r" (\w+):$", line)
        if m: kind = m.group(1)
        m = re.match(r"  (vector|exact)\s+1 lane\s+([\d.]+) us: .* headers ([\d.]+) symbols ([\d.]+) ", line)
        if m:
            rows.setdefault((shape, kind, m.group(1)), []).append((float(m.group(2)), float(m.group(3)), float(m.group(4))))
    return {k: tuple(statistics.median(x[i] for x in v) for i in range(3)) for (k, v) in rows.items()}, max(len(v) for v in rows.values())
tables = {}
for n in names:
    tables[n], rounds = read(f"{directory}/{n}.txt")
    print(f"{n}: {rounds} rounds")
for path in ("vector", "exact"):
    for (i, phase) in ((1, "headers"), (2, "symbols"), (0, "whole")):
        print(f"{path} {phase}: " + " ".join(f"{n:>9}" for n in names) + "   head/base")
        for key in tables[names[0]]:
            if key[2] != path: continue
            values = [tables[n][key][i] for n in names]
            print(f"  {key[0]:>6} {key[1]:8}" + " ".join(f"{v:9.1f}" for v in values) + f"   {values[1] / values[0]:.3f}")
