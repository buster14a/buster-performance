#!/usr/bin/env python3
# linkgate.py DIR COMPILER...: medians of link-foreign --time's phases in DIR/COMPILER-PATH.txt, in microseconds, and
# each compiler's default path over its --scalar path.
import re, statistics, sys
directory = sys.argv[1]
def read(path):
    phases = {}
    group = ""
    for line in open(path):
        m = re.match(r"link-foreign: ([\d.]+) ms", line)
        if m:
            phases.setdefault("total", []).append(float(m.group(1)))
            continue
        m = re.match(r"  (\S+)\s+([\d.]+) ms(.*)", line)
        if m:
            group = m.group(1)
            phases.setdefault(group, []).append(float(m.group(2)))
            for (sub, value) in re.findall(r" ([a-z+]+) ([\d.]+)(?= |$)", m.group(3)):
                phases.setdefault(group + "." + sub, []).append(float(value))
    return {k: statistics.median(v) * 1000 for (k, v) in phases.items()}, len(phases.get("total", []))
tables = {}
for compiler in sys.argv[2:]:
    for path in ("scalar", "vector"):
        tables[(compiler, path)], n = read(f"{directory}/{compiler}-{path}.txt")
        print(f"{compiler} {path}: {n} links")
keys = list(tables[(sys.argv[2], "scalar")].keys())
print("phase".ljust(22) + "".join(f"{c + ' scalar':>12}{c + ' vector':>12}{'ratio':>7}" for c in sys.argv[2:]))
for key in keys:
    row = key.ljust(22)
    show = False
    for compiler in sys.argv[2:]:
        s = tables[(compiler, "scalar")].get(key, 0)
        v = tables[(compiler, "vector")].get(key, 0)
        show = show or s >= 20 or v >= 20
        row += f"{s:12.0f}{v:12.0f}{(v / s if s else 0):7.3f}"
    if show:
        print(row)
