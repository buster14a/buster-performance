#!/usr/bin/env python3
# table.py PASS GATE:NAME... : HEAD over base for the unwind shapes' PASS rows (count or entries), the median of each
# gate's rounds, at 1, 2, 4, 16, 256 and 1,024 FDEs an atom; a markdown table, a row per shape and form.
import sys, re, glob, statistics, os
row = re.compile(r"unwind shapes, (.*?)\s+(\d+) FDEs an atom, (count|entries)\s+([0-9.]+) ns per FDE")
sizes = [1, 2, 4, 16, 256, 1024]
names = {"a CIE and its FDEs": "plain", "two CIEs, half the FDEs with an LSDA": "half", "two CIEs, an FDE in 16 with an LSDA": "few",
         "a CIE with a personality, every FDE with an LSDA": "all", "a CIE with a personality, two FDEs in three with an LSDA": "some", "two CIEs, no LSDA": "two"}
def read(gate, name, want):
    rows = {}
    for f in glob.glob(os.path.join(gate, name + "-*.txt")):
        for line in open(f):
            m = row.search(line)
            if m and m.group(3) == want:
                rows.setdefault((names[m.group(1).strip()], int(m.group(2))), []).append(float(m.group(4)))
    return {k: statistics.median(v) for k, v in rows.items()}
want = sys.argv[1]
pairs = [a.split(":") for a in sys.argv[2:]]
print("| Shape | Form | " + " | ".join("%d" % s for s in sizes) + " |")
print("| --- | --- | " + " | ".join("---:" for s in sizes) + " |")
for shape in names.values():
    for gate, name in pairs:
        base = read(gate, "base", want)
        head = read(gate, name, want)
        cells = ["%.2f" % (head[(shape, s)] / base[(shape, s)]) if (shape, s) in head and (shape, s) in base else "" for s in sizes]
        print("| %s | %s | %s |" % (shape, name, " | ".join(cells)))
