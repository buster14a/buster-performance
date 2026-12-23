#!/usr/bin/env python3
"""buster#6135, X0.5: candidates a call, from calls.cpp's rows. usage: calls.py FILE..."""
import collections
import os
import sys

print("unit\twhere\tcalls\tcandidates\tright_count\tright_templates\tone_candidate\tone_after_count\tone_after_templates\tover_8\tover_32\tmost")
for path in sys.argv[1:]:
    rows = collections.defaultdict(list)
    for line in open(path):
        w, *n = line.split()
        rows[w].append([int(x) for x in n])
    for w in ("plain", "definition", "instance"):
        r = rows[w]
        if r:
            n = len(r)
            print("\t".join([os.path.basename(path), w, str(n)] + [f"{sum(x[i] for x in r) / n:.1f}" for i in range(3)] + [f"{100 * sum(x[i] <= 1 for x in r) / n:.0f}%" for i in range(3)]
                            + [f"{100 * sum(x[0] > 8 for x in r) / n:.0f}%", f"{100 * sum(x[0] > 32 for x in r) / n:.0f}%", str(max(x[0] for x in r))]))
