#!/usr/bin/env python3
# seg.py NAME...: each build's samples in foreign_parse between its calls of clock_gettime, and in 100-instruction
# chunks of the first stretch.
import sys
prefix = sys.argv[1]
for name in sys.argv[2:]:
    rows = [l.rstrip("\n") for l in open(f"ann-{prefix}{name}.txt")]
    marks = [i for (i, l) in enumerate(rows) if "<clock_gettime>" in l and "call" in l]
    bounds = [0] + marks + [len(rows)]
    sums = [sum(int(r.split()[0]) for r in rows[bounds[k]:bounds[k + 1]]) for k in range(len(bounds) - 1)]
    print(name, "marks", marks, "sums", sums)
    a, b = bounds[1], bounds[2]
    chunks = []
    for s in range(a, b, 100):
        chunks.append(sum(int(r.split()[0]) for r in rows[s:min(s + 100, b)]))
    print("  chunks", chunks)
