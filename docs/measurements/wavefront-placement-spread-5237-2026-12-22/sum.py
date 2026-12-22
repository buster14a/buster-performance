#!/usr/bin/env python3
"""Reads out/CORPUS.txt (wf_bench --pair --copies 4, eight pads) and prints the tables of README.md."""
import os, re, statistics as st
here = os.path.dirname(os.path.abspath(__file__))
pads = [0, 528, 1056, 1584, 2112, 2640, 3168, 3696]
print("| corpus | p0, ms | " + " | ".join(f"p{p}" for p in pads[1:]) + " | pads' range | without each pad's slowest copy | largest copies' spread |")
print("| --- " * (len(pads) + 4) + "|")
for c in ["sqlite3", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk"]:
    med = {}
    for line in open(f"{here}/out/{c}.txt"):
        m = re.match(r"\s+p(\d+) copy (\d)\s+after itself med=\s*([\d.]+) ms", line)
        if m:
            med.setdefault(int(m[1]), []).append(float(m[3]))
    assert sorted(med) == pads and all(len(v) == 4 for v in med.values()), (c, med)
    mean = {p: st.mean(med[p]) for p in pads}
    trim = {p: st.mean(sorted(med[p])[:3]) for p in pads}
    rng = lambda d: (max(d.values()) / min(d.values()) - 1) * 100
    spread = {p: (max(med[p]) / min(med[p]) - 1) * 100 for p in pads}
    w = max(spread, key=spread.get)
    print(f"| {c} | {mean[0]:.3f} | " + " | ".join(f"{(mean[p] / mean[0] - 1) * 100:+.2f}%" for p in pads[1:]) + f" | {rng(mean):.2f}% | {rng(trim):.2f}% | {spread[w]:.2f}% (p{w}) |")
