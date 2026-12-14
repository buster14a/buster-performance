#!/usr/bin/env python3
# sum.py OUTDIR BASE HEAD...: the median of each unwind row over the rounds, and HEAD over BASE.
import sys, re, glob, statistics, os
out, base, heads = sys.argv[1], sys.argv[2], sys.argv[3:]
row = re.compile(r"unwind shapes, (.*?)\s+(\d+) FDEs an atom, (count|entries)\s+([0-9.]+) ns per FDE")
prog = re.compile(r"unwind tables, (count|entries)\s+([0-9.]+) ns per FDE \((\d+) FDEs in (\d+) atoms\)")
def read(name):
    rows = {}
    for f in sorted(glob.glob(os.path.join(out, name + "-*.txt"))):
        for line in open(f):
            m = row.search(line)
            if m:
                rows.setdefault((m.group(1).strip(), int(m.group(2)), m.group(3)), []).append(float(m.group(4)))
            m = prog.search(line)
            if m:
                rows.setdefault(("program %s in %s" % (m.group(3), m.group(4)), 0, m.group(1)), []).append(float(m.group(2)))
    return rows
b = read(base)
hs = {h: read(h) for h in heads}
shapes = []
for k in b:
    if k[0] not in shapes:
        shapes.append(k[0])
for p in ("count", "entries"):
    print("== %s ==" % p)
    for s in shapes:
        cells = []
        for f in sorted({k[1] for k in b if k[0] == s and k[2] == p}):
            bv = statistics.median(b[(s, f, p)])
            parts = ["%4d: %6.3f" % (f, bv)]
            for h in heads:
                hv = hs[h].get((s, f, p))
                if hv:
                    parts.append("%6.3f (%.3f)" % (statistics.median(hv), statistics.median(hv) / bv))
            cells.append(" ".join(parts))
        print(s)
        for c in cells:
            print("   " + c)
