#!/usr/bin/env python3
# analyze.py RESULTS_DIR HOLD...: medians (ms) and paired ratios. A round's value of a build is the mean of its two
# copies' times; the ratio is the median over rounds of head over base, its 95% interval a bootstrap over rounds.
import sys, random, statistics as st, collections
D, holds = sys.argv[1], sys.argv[2:]
random.seed(5845)
def ci(p):
    m = lambda s: st.median(b for _, b in s) / st.median(a for a, _ in s)
    r = sorted(m([p[random.randrange(len(p))] for _ in p]) for _ in range(2000))
    return "%.4f [%.4f, %.4f]" % (m(p), r[50], r[1949])
for i in ("hello", "pie_o", "abs_o", "pie_g"):
    t = collections.defaultdict(dict)
    for h in holds:
        for line in open("%s/%s.h%s.tsv" % (D, i, h)):
            f = line.rstrip("\n").split("\t")
            if f[0] != "name": t[f[0]][(h, int(f[1]))] = float(f[2]) / 1000
    for mode in ("1t", "mt"):
        g = lambda n: t[n + "_" + mode]
        k = sorted(g("base-a"))
        two = lambda b, x: (g(b + "-a")[x] + g(b + "-b")[x]) / 2
        print("%-6s %s n=%d base %.3f head %.3f  head/base %s  A/A base %s head %s" % (i, mode, len(k), st.median(two("base", x) for x in k),
              st.median(two("head", x) for x in k), ci([(two("base", x), two("head", x)) for x in k]),
              ci([(g("base-a")[x], g("base-b")[x]) for x in k]), ci([(g("head-a")[x], g("head-b")[x]) for x in k])))
        if "base-a-ms_" + mode in t:
            print("       --merge-strings %.3f -> %.3f  %s" % (st.median(g("base-a-ms").values()), st.median(g("head-a-ms").values()), ci([(g("base-a-ms")[x], g("head-a-ms")[x]) for x in k])))
