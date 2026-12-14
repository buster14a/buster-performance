#!/usr/bin/env python3
# table.py GATE BASE HEAD: benchmark-assembler's parse and whole-run medians over the rounds by each compiler, per workload
# and size, and the head's over the base's.
import statistics as st, collections, sys
d = collections.defaultdict(list)
order = []
for l in open(sys.argv[1]):
    p = l.split()
    if len(p) < 10:
        continue
    key = (p[1], int(p[2]))
    if key not in order:
        order.append(key)
    d[key + (p[0],)].append([float(x) for x in p[3:11]])
base, head = sys.argv[2], sys.argv[3]
print("| Workload | Functions | Parse ms, main | change | change / main | Total ms, main | change | change / main |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for (w, n) in order:
    a, b = d[(w, n, base)], d[(w, n, head)]
    pa, pb = st.median(x[1] for x in a), st.median(x[1] for x in b)
    ta, tb = st.median(x[6] for x in a), st.median(x[6] for x in b)
    print(f"| {w} | {n if n else ''} | {pa:.3f} | {pb:.3f} | {pb / pa:.3f} | {ta:.3f} | {tb:.3f} | {tb / ta:.3f} |")
