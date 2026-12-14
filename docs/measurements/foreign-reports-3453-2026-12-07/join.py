#!/usr/bin/env python3
# join.py NAME: foreign_parse's instructions of build NAME with their cycle samples ("count address instruction"), the
# total of all samples and of foreign_parse's.
import re, sys
name = sys.argv[1]
prefix = sys.argv[2] if len(sys.argv) > 2 else ""
counts = {}
total = 0
for line in open(f"ips-{prefix}{name}.txt"):
    c, a = line.split()
    counts[int(a, 16)] = int(c)
    total += int(c)
inside = 0
out = []
for line in open(f"parse-{name}.txt"):
    m = re.match(r"\s*([0-9a-f]+):\s+(.*)", line)
    if m:
        a = int(m.group(1), 16)
        c = counts.get(a, 0)
        inside += c
        out.append(f"{c:7d} {a:x} {m.group(2)}")
open(f"ann-{prefix}{name}.txt", "w").write("\n".join(out) + "\n")
print(name, "samples", total, "in foreign_parse", inside)
