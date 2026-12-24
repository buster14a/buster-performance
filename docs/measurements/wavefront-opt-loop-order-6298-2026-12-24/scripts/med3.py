#!/usr/bin/env python3
# med3.py FILE...: each arm's median over main's, by program and placement; an arm is the mean of its two copies.
import sys, statistics as st, collections
d = collections.defaultdict(list); h = collections.defaultdict(set); bad = 0; ends = 0
for f in sys.argv[1:]:
    p = f.split(".p")[-1].split(".")[0]; prog = f.split("/")[-1].split(".")[0]
    for l in open(f):
        w = l.split(); ends += l.startswith("# end")
        if l.startswith("#") or len(w) < 9: continue
        a = w[0].split(":")[-1]; k = prog if ":" not in w[0] else prog + "/" + w[0].split(":")[0]
        bad += w[2] != "0"; h[k].add(w[8])
        if w[1] != "0": d[k, p, a].append([int(x) for x in w[3:8]])
print("complete", ends, "failed runs", bad, "different outputs", [k for k in h if len(h[k]) != 1])
acc = collections.defaultdict(list)
for k, p in sorted({x[:2] for x in d}):
    m = {a: [st.median(c) for c in zip(*v)] for (q, r, a), v in d.items() if (q, r) == (k, p)}
    if "main2" not in m: continue
    two = lambda a: [(x + y) / 2 for x, y in zip(m[a], m[a + "2"])]
    b = two("main"); out = "%-15s p%-2s main %7.1f M (copies %.3f)" % (k, p, b[0] / 1e6, m["main2"][0] / m["main"][0])
    for a in ("fix", "lay"):
        if a in m:
            r = [x / y for x, y in zip(two(a), b)]; acc[k, a].append(r[0])
            out += " | %s cyc %.3f (copies %.3f) insn %.3f miss %.3f loads %.3f" % (a, r[0], m[a + "2"][0] / m[a][0], r[1], r[2], r[3])
    print(out)
print("median over placements:", *["%s %s %.3f (%d)" % (k, a, st.median(v), len(v)) for (k, a), v in sorted(acc.items())], sep="\n  ")
