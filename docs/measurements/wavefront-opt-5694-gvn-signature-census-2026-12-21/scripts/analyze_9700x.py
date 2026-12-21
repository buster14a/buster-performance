#!/usr/bin/env python3
"""buster#5694 (d): per-row cost of the signature pass on the 9700X from perf stat at 20 and 60 iterations.
(i60 - i20) / 40 / rows removes loading and preparation; three runs each."""
import csv, glob, os, re, sys

d = sys.argv[1] if len(sys.argv) > 1 else "out-9700x"

def read(path):
    v = {}
    for row in csv.reader(open(path)):
        if len(row) > 2 and row[0] and not row[0].startswith("#"):
            v[row[2]] = float(row[0])
    return v

for unit in ("sqlite3", "raddbg"):
    rows = int(re.search(r"rows\t(\d+)", open(f"{d}/plain_{unit}_i20_run1.txt").read()).group(1))
    print(f"{unit}: {rows} rows a pass")
    for run in (1, 2, 3):
        a = read(f"{d}/perf_{unit}_i20_run{run}.csv")
        b = read(f"{d}/perf_{unit}_i60_run{run}.csv")
        per = {k: (b[k] - a[k]) / 40.0 / rows for k in b}
        print(f"  run {run}: insns/row {per['instructions:u']:.2f}  cyc/row {per['cycles:u']:.2f}  "
              f"bmiss/row {per['branch-misses:u']:.4f}  branches/row {per['branches:u']:.2f}  "
              f"IPC {per['instructions:u'] / per['cycles:u']:.2f}  pass M cyc {per['cycles:u'] * rows / 1e6:.3f}")
