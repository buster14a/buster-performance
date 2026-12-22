#!/usr/bin/env python3
# analyze2.py RESULTS_DIR HOLD...: per input and mode, each build's mean over its placements of the per-placement median
# (us), and head over base. Intervals are 95% bootstraps: "rounds" resamples the shared rounds with the placements as
# built; "+placements" also draws each build's placements again, as a build's own placement is one draw from them.
import sys, random, statistics as st, collections, glob, os
D, holds = sys.argv[1], sys.argv[2:]
random.seed(5845)
P = [0, 16, 32, 48, 1040, 2080, 3120, 5136]
for i in ("hello", "pie_o", "abs_o", "pie_g"):
    for mode in ("1t", "mt"):
        t = collections.defaultdict(dict); bad = 0
        for h in holds:
            p = "%s/%s_%s.h%s.tsv" % (D, i, mode, h)
            if not os.path.exists(p): continue
            for line in open(p):
                f = line.rstrip("\n").split("\t")
                if f[0] == "name": continue
                t[f[0]][(h, int(f[1]))] = float(f[2]); bad += f[8] != "0"
        if not t: continue
        k = sorted(t["base-0"])
        col = {(b, n): [t["%s-%d" % (b, n)][x] for x in k] for b in ("base", "head") for n in P}
        med = {c: st.median(v) for c, v in col.items()}
        mean = lambda b: st.mean(med[b, n] for n in P)
        R1, R2 = [], []
        for _ in range(400):
            r = random.choices(range(len(k)), k=len(k))
            m = {c: st.median([v[x] for x in r]) for c, v in col.items()}
            R1.append(sum(m["head", n] for n in P) / sum(m["base", n] for n in P))
            for _ in range(5):
                R2.append(sum(m["head", n] for n in random.choices(P, k=8)) / sum(m["base", n] for n in random.choices(P, k=8)))
        q = lambda r: "[%.4f, %.4f]" % (sorted(r)[int(len(r) * .025)], sorted(r)[int(len(r) * .975) - 1])
        spread = lambda b: "%.0f-%.0f" % (min(med[b, n] for n in P), max(med[b, n] for n in P))
        print("%-6s %s n=%d fail=%d base %.1f (%s) head %.1f (%s) ratio %.4f rounds %s +placements %s" %
              (i, mode, len(k), bad, mean("base"), spread("base"), mean("head"), spread("head"), mean("head") / mean("base"), q(R1), q(R2)))
