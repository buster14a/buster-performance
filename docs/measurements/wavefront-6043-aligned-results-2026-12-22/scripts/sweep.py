#!/usr/bin/env python3
# sweep.py DIR: head over base, wf_bench --pair --copies 4 after-itself ratios of the copies' means, a row a placement.
import collections, re, statistics as st, sys
C = "sqlite shell radbin lnk lua musl raddbg".split()
P = "0 528 1056 1584 2112 2640 3168 3696".split()
R, S, B = {}, {}, collections.defaultdict(list)
for p in P:
    for c in C:
        d = collections.defaultdict(list)
        for line in open(f"{sys.argv[1]}/{c}-p{p}.raw"):
            m = re.match(r"sample round=(\d+) .*label=(\S+) .*state=self wall_ns=(\d+).*copy=(\d+) prev", line)
            if m and int(m[1]) > 0:
                d[m[2], int(m[4])].append(int(m[3]))
        assert len(d) == 8 and all(len(v) == 9 for v in d.values()), (p, c, len(d))
        med = {a: [st.median(v) / 1e6 for k, v in d.items() if k[0] == a] for a in ("base", "head")}
        R[p, c] = st.mean(med["head"]) / st.mean(med["base"])
        S[p, c] = max(med["base"]) / min(med["base"]) - 1
        B[c].append((st.mean(med["base"]), st.mean(med["head"])))
print("%-7s" % "pad" + "".join("%9s" % c for c in C) + "%9s" % "mean")
for p in P:
    print("%-7s" % p + "".join("%9.4f" % R[p, c] for c in C) + "%9.4f" % st.mean(R[p, c] for c in C))
print("%-7s" % "mean" + "".join("%9.4f" % st.mean(R[p, c] for p in P) for c in C) + "%9.4f" % st.mean(R.values()))
print("%-7s" % "worst" + "".join("%9.4f" % max(R[p, c] for p in P) for c in C))
print("%-7s" % "spread" + "".join("%8.2f%%" % (100 * max(S[p, c] for p in P)) for c in C) + "   largest difference between base's own copies at one pad")
for i, a in enumerate(("base", "head")):
    print("%-7s" % a + "".join("%9.3f" % st.mean(x[i] for x in B[c]) for c in C) + "   ms")
