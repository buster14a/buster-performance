#!/usr/bin/env python3
# families.py FAMILIES.tsv REPORT.txt.gz...: each `perf report --sort sym -F period,sym` report's cycles by kernel family
# (the first prefix of FAMILIES a [k] symbol starts with), and its user and kernel totals, M cycles.
import gzip
import re
import sys

prefixes = []
for line in open(sys.argv[1]):
    if line.startswith("#") or not line.strip():
        continue
    prefix, family = line.rstrip("\n").split("\t")
    prefixes.append((prefix, family.replace("kernel: ", "")))
families = []
for _, f in prefixes:
    if f not in families:
        families.append(f)
families.append("other kernel")
results = {}
for path in sys.argv[2:]:
    sums = {"user": 0, "kernel": 0}
    for line in gzip.open(path, "rt"):
        m = re.match(r"\s*(\d+)\s+\[(.)\]\s+(\S+)", line)
        if not m:
            continue
        period, mode, sym = int(m.group(1)), m.group(2), m.group(3)
        if mode != "k":
            sums["user"] += period
            continue
        sums["kernel"] += period
        family = next((f for p, f in prefixes if sym.startswith(p)), "other kernel")
        sums[family] = sums.get(family, 0) + period
    results[path.split("/")[-1].replace("report-", "").replace(".txt.gz", "")] = sums
names = list(results)
print("| family, M cycles | " + " | ".join(names) + " |")
print("| --- | " + " | ".join("---:" for _ in names) + " |")
for row in ["user", "kernel"] + families:
    if all(results[n].get(row, 0) == 0 for n in names):
        continue
    print(f"| {row} | " + " | ".join(f"{results[n].get(row, 0) / 1e6:,.1f}" for n in names) + " |")
