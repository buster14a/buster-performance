#!/usr/bin/env python3
# prog.py GATE BASE HEAD: the generated programs' unwind rows (benchmark-executable --only links --lanes 1), head over
# base: the median over rounds and placements of the same placement and round's ratio, and the placements' range.
import sys, re, glob, statistics, os
pat = re.compile(r"unwind tables, (count|entries)\s+([0-9.]+) ns per FDE \((\d+) FDEs in (\d+) atoms\)")
gate, base, head = sys.argv[1:4]
def read(path):
    return {(m.group(3), m.group(4), m.group(1)): float(m.group(2)) for m in (pat.search(l) for l in open(path)) if m}
ratios, places = {}, {}
for f in glob.glob(os.path.join(gate, base + "*-*.txt")):
    tail = os.path.basename(f)[len(base):]
    h = os.path.join(gate, head + tail)
    if not os.path.exists(h):
        continue
    b, c = read(f), read(h)
    place = tail.rsplit("-", 1)[0] or "plain"
    for k in b:
        if k in c:
            ratios.setdefault(k, []).append(c[k] / b[k])
            places.setdefault(k, {}).setdefault(place, []).append(c[k] / b[k])
for k in sorted(ratios, key=lambda k: (int(k[0]), k[2])):
    meds = [statistics.median(v) for v in places[k].values()]
    print("%7s FDEs in %4s atoms, %-7s %.3f [%.3f-%.3f] (%d readings)" % (k[0], k[1], k[2], statistics.median(ratios[k]), min(meds), max(meds), len(ratios[k])))
