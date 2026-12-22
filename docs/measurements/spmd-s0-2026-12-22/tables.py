#!/usr/bin/env python3
"""tables.py RESULTS OUT: the record's tables from the raw processes.

OUT/lengths-ARCH-SHIFT.tsv: cycles a call for every length (rows) and arm (columns), calls of one length.
OUT/rest-ARCH-SHIFT.tsv: every other row, with the lowest and highest process, instructions and branch misses.
OUT/noise.txt: how far processes lie apart that differ only in the repeat, or only in the placement.
"""
import collections
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rules import gmean  # noqa: E402

root, out = sys.argv[1:3]
os.makedirs(out, exist_ok=True)
noise = []
for arch in ("v4", "znver5"):
    for shift in ("0", "4"):
        runs = {}
        for path in glob.glob(os.path.join(root, f"{arch}-*-{shift}-*.tsv")):
            pad, rep = re.match(rf"{arch}-(\d+)-{shift}-(\d+)\.tsv", os.path.basename(path)).groups()
            rows = {}
            for line in open(path):
                f = line.rstrip("\n").split("\t")
                if f[0] != "busy":
                    rows[tuple(f[:5])] = [float(x) for x in f[5:8]]
            runs[(pad, rep)] = rows
        if not runs:
            continue
        keys = list(next(iter(runs.values())))
        value = {k: [r[k] for r in runs.values()] for k in keys}
        fixed = [k for k in keys if k[0] == "length" and k[2] == "fixed"]
        arms = list(dict.fromkeys(k[3] for k in fixed))
        lengths = sorted({int(k[4]) for k in fixed})
        kind = {k[3]: k[1] for k in fixed}
        with open(os.path.join(out, f"lengths-{arch}-{shift}.tsv"), "w") as f:
            f.write("n\t" + "\t".join(arms) + "\n")
            for n in lengths:
                f.write(f"{n}\t" + "\t".join(f"{gmean(v[0] for v in value[('length', kind[a], 'fixed', a, str(n))]):.4g}" for a in arms) + "\n")
        with open(os.path.join(out, f"rest-{arch}-{shift}.tsv"), "w") as f:
            f.write("question\tkernel\tinput\tarm\tcycles\tlowest\thighest\tinstructions\tmisses\n")
            for k in keys:
                if k not in fixed:
                    v = value[k]
                    f.write("\t".join(k[:4]) + f"\t{gmean(x[0] for x in v):.5g}\t{min(x[0] for x in v):.5g}\t{max(x[0] for x in v):.5g}\t{sum(x[1] for x in v) / len(v):.5g}\t{sum(x[2] for x in v) / len(v):.3g}\n")
        reps = sorted({r for _, r in runs})
        pads = sorted({p for p, _ in runs}, key=int)
        groups = collections.defaultdict(lambda: ([], []))
        for k in keys:
            name = k[0] + (" " + k[2] if k[0] == "length" else "")
            if len(reps) > 1:
                groups[name][0].extend(abs(runs[(p, reps[0])][k][0] / runs[(p, reps[1])][k][0] - 1.0) for p in pads if (p, reps[0]) in runs and (p, reps[1]) in runs)
            means = [gmean(runs[(p, r)][k][0] for r in reps if (p, r) in runs) for p in pads]
            groups[name][1].append(max(means) / min(means) - 1.0)
        for name, (a, b) in groups.items():
            a.sort()
            b.sort()
            pick = lambda v, q: 100 * v[int(q * (len(v) - 1))] if v else float("nan")
            noise.append(f"{arch} offset {shift} {name}: repeats apart by {pick(a, .5):.2f}% (median), {pick(a, .95):.1f}% (95th); the four placements by {pick(b, .5):.2f}%, {pick(b, .95):.1f}%")
open(os.path.join(out, "noise.txt"), "w").write("\n".join(noise) + "\n")
print("\n".join(noise))
