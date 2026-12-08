#!/usr/bin/env python3
# spread.py DIR COMPILER...: the minimum, lower quartile and median of link-foreign --time's header and symbol phases
# and of the whole link over a gate's links, in microseconds, by both paths: for inputs whose links vary more from one
# to the next than the builds differ.
import re, statistics, sys
directory = sys.argv[1]
for path in ("vector", "scalar"):
    for phase in ("headers", "symbols", "total"):
        for c in sys.argv[2:]:
            v = []
            for line in open(f"{directory}/{c}-{path}.txt"):
                m = re.match(r"link-foreign: ([\d.]+) ms", line)
                if m and phase == "total":
                    v.append(float(m.group(1)) * 1000)
                m = re.search(r" headers ([\d.]+) symbols ([\d.]+) ", line)
                if m and line.startswith("  resolve") and phase != "total":
                    v.append(float(m.group(1 if phase == "headers" else 2)) * 1000)
            q = statistics.quantiles(v, n=4)
            print(f"{path:7}{phase:8}{c:9} n {len(v):3}  minimum {min(v):6.0f}  lower quartile {q[0]:6.0f}  median {q[1]:6.0f}")
