#!/usr/bin/env python3
# linksum.py DIR BASE HEAD: medians of link-foreign --time's phases in DIR/COMPILER.txt, in microseconds, and head/base.
import re, statistics, sys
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
(base, nb) = read(f"{sys.argv[1]}/{sys.argv[2]}.txt")
(head, nh) = read(f"{sys.argv[1]}/{sys.argv[3]}.txt")
print(f"{sys.argv[2]}: {nb} links, {sys.argv[3]}: {nh} links; medians in microseconds")
for key in base:
    if key in head and base[key] > 0:
        print(f"{key:28}{base[key]:12.1f}{head[key]:12.1f}{head[key] / base[key]:8.3f}")
