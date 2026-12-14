#!/usr/bin/env python3
# table.py DIR [REF]: medians of link-foreign --time's phases (us) for each DIR/COMPILER-PATH.txt, and each column over
# REF's (default: the first compiler's --scalar column).
import glob, os, re, statistics, sys
directory = sys.argv[1]
def read(path):
    phases = {}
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
compilers = open(f"{directory}/compilers.txt").read().split()
columns = []
for c in compilers:
    for path in ("scalar", "vector"):
        f = f"{directory}/{c}-{path}.txt"
        if os.path.exists(f):
            t, n = read(f)
            columns.append((f"{c}/{path[0]}", t, n))
ref = sys.argv[2] if len(sys.argv) > 2 else next(name for (name, _, _) in columns if name.endswith("/s"))
reft = next(t for (name, t, _) in columns if name == ref)
print("links: " + " ".join(f"{name} {n}" for (name, _, n) in columns) + f"; ratio over {ref}")
print("phase".ljust(22) + "".join(f"{name:>16}" for (name, _, _) in columns))
for key in reft:
    vals = [t.get(key, 0) for (_, t, _) in columns]
    if max(vals) < 15 and key != "total":
        continue
    row = key.ljust(22)
    for v in vals:
        r = reft.get(key, 0)
        row += f"{v:9.0f} {v / r if r else 0:5.2f} "
    print(row)
