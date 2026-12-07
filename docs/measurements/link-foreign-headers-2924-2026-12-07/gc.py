#!/usr/bin/env python3
# gc.py DIR COMPILER...: benchmark-foreign-gc rounds in DIR/COMPILER-ROUND.txt as medians over the rounds of each phase,
# and the vector path's time over the exact path's.
import glob, re, statistics, sys
directory = sys.argv[1]
rows = {}
for compiler in sys.argv[2:]:
    for path in sorted(glob.glob(f"{directory}/{compiler}-[0-9]*.txt")):
        for line in open(path):
            m = re.match(r"foreign-gc (\S+) count (\d+) .* (\S+) runs \d+ .*: resolve ([\d.]+) us convert ([\d.]+) us GC ([\d.]+) us write ([\d.]+) us cleanup ([\d.]+) us total ([\d.]+) us", line)
            if m:
                key = (compiler, m.group(1), int(m.group(2)), m.group(3))
                rows.setdefault(key, []).append([float(m.group(i)) for i in (4, 5, 7, 9)])
print("compiler shape count | resolve exact vector ratio | convert exact vector ratio | total exact vector ratio")
for (compiler, shape, count, variant) in sorted(rows):
    if variant.endswith("exact"):
        exact = [statistics.median(c) for c in zip(*rows[(compiler, shape, count, variant)])]
        other = (compiler, shape, count, variant.replace("exact", "vector"))
        if other in rows:
            vector = [statistics.median(c) for c in zip(*rows[other])]
            cells = [f"{exact[i]:9.1f} {vector[i]:9.1f} {vector[i] / exact[i]:.3f}" for i in (0, 1, 3)]
            print(f"{compiler:5} {shape:9} {count:6} | " + " | ".join(cells))
