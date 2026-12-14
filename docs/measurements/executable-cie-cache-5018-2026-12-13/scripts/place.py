#!/usr/bin/env python3
# place.py GATE BASE HEAD PASS: for each unwind row, head over base: the median over every round and placement of the
# per-file medians' ratio of the same placement and round, and the range over the placements' medians.
import sys, re, glob, statistics, os
row = re.compile(r"unwind shapes, (.*?)\s+(\d+) FDEs an atom, (count|entries)\s+([0-9.]+) ns per FDE")
gate, base, head, want = sys.argv[1:5]
names = {"a CIE and its FDEs": "plain", "two CIEs, half the FDEs with an LSDA": "half", "two CIEs, an FDE in 16 with an LSDA": "few",
         "a CIE with a personality, every FDE with an LSDA": "all", "a CIE with a personality, two FDEs in three with an LSDA": "some", "two CIEs, no LSDA": "two"}
def read(path):
    rows = {}
    for line in open(path):
        m = row.search(line)
        if m and m.group(3) == want:
            rows[(names[m.group(1).strip()], int(m.group(2)))] = float(m.group(4))
    return rows
ratios = {}
places = {}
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
order = list(names.values())
for shape in order:
    cells = []
    for k in sorted(k for k in ratios if k[0] == shape):
        meds = [statistics.median(v) for v in places[k].values()]
        cells.append("%d: %.3f [%.3f-%.3f]" % (k[1], statistics.median(ratios[k]), min(meds), max(meds)))
    print(shape + "  " + "  ".join(cells))
