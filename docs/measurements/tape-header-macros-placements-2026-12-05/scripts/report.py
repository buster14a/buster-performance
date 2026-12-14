#!/usr/bin/env python3
"""report.py ROWS BASE BUILD... : each build against BASE over the placements in ROWS (measure.sh's rows.txt: placement,
build, run, user cycles, kernel cycles, user instructions, user branch misses, elapsed ns). For each placement the mean
of a build's runs; the change is the mean over placements of the per-placement ratio, with its smallest and largest and
a 95% t interval over the placements (each placement one paired comparison), and the medians a run."""
import sys, statistics as st
from collections import defaultdict

T975 = {1: 12.706, 2: 4.303, 3: 3.182, 4: 2.776, 5: 2.571, 6: 2.447, 7: 2.365, 8: 2.306, 9: 2.262, 10: 2.228, 11: 2.201, 15: 2.131}
rows, base, builds = sys.argv[1], sys.argv[2], sys.argv[3:]
v = defaultdict(list)
for line in open(rows):
    p, b, r, cu, ck, iu, bm, ns = line.split()
    v[(int(p), b)].append((int(cu), int(ck), int(iu), int(bm), int(ns)))
places = sorted({p for p, _ in v})
metrics = [("wall", lambda x: x[4]), ("user+kernel cycles", lambda x: x[0] + x[1]), ("user cycles", lambda x: x[0]),
           ("kernel cycles", lambda x: x[1]), ("user instructions", lambda x: x[2]), ("user branch misses", lambda x: x[3])]
def mean(b, p, f):
    return st.mean(f(x) for x in v[(p, b)])
for b in builds:
    print(f"{b} against {base}, {len(places)} placements, {len(v[(places[0], b)])} runs each a placement:")
    for name, f in metrics:
        ratios = [mean(b, p, f) / mean(base, p, f) - 1 for p in places]
        m = st.mean(ratios)
        half = T975[len(ratios) - 1] * st.stdev(ratios) / len(ratios) ** 0.5 if len(ratios) > 1 else 0
        print(f"  {name:20s} {100*m:+7.2f}%  (95% {100*(m-half):+.2f}% to {100*(m+half):+.2f}%; placements {100*min(ratios):+.2f}% to {100*max(ratios):+.2f}%)")
print("medians a run:")
for b in [base] + builds:
    xs = [x for p in places for x in v[(p, b)]]
    print(f"  {b:6s} wall {st.median(x[4] for x in xs)/1e6:9.3f} ms  user cycles {st.median(x[0] for x in xs)/1e6:9.2f} M  kernel {st.median(x[1] for x in xs)/1e6:7.2f} M  instructions {st.median(x[2] for x in xs)/1e6:9.2f} M  branch misses {st.median(x[3] for x in xs)/1e3:8.1f} K")
