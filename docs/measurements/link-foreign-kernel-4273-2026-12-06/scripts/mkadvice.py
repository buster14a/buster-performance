#!/usr/bin/env python3
# From lists/a: for each input and mode, the head build twice through /usr/bin/env, with BUSTER_TEST_HUGE_ADVICE=1 (its
# arenas advised MADV_HUGEPAGE, as before) and =0 (unadvised, the head's default where THP is `always`).
import os, sys
src, out = sys.argv[1:3]
os.makedirs(out, exist_ok=True)
for name in sorted(os.listdir(src)):
    rows = []
    for line in open(os.path.join(src, name)):
        fields = line.rstrip("\n").split("\t")
        if not fields[0].startswith("head"):
            continue
        for label, value in (("advised", "1"), ("unadvised", "0")):
            copy = list(fields)
            copy[0] = fields[0].replace("head", label)
            copy[3:3] = ["/usr/bin/env", "BUSTER_TEST_HUGE_ADVICE=" + value]
            rows.append(copy)
    with open(os.path.join(out, name), "w") as file:
        for fields in rows:
            file.write("\t".join(fields) + "\n")
