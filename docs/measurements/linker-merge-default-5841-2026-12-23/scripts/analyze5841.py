#!/usr/bin/env python3
# analyze5841.py RESULTS_DIR > tables.md: medians and paired 95% intervals from results/time/INPUT.warm.hN.tsv. A paired ratio
# divides two configurations' times of one round, each the geometric mean of its two offsets of the code; the interval is the
# 2.5th to 97.5th percentile of the median of 10,000 bootstrap resamples of the rounds, drawn within each hold.
import glob, math, os, random, statistics, sys
R = sys.argv[1]; DRAWS = int(os.environ.get("DRAWS", "10000"))
INPUTS = [("hello_pie", "hello, PIE"), ("hello_static", "hello, static"), ("sqlite_o", "SQLite `-O2`"), ("sqlite_g", "SQLite `-O2 -g`"),
          ("raddbg", "RAD Debugger `-O0 -g`"), ("synth_o", "512 C objects `-O2`"), ("synth_g", "512 C objects `-O2 -g`"),
          ("buster_self", "buster's 45 objects, static `-g`"), ("synthcpp_o", "128 C++ objects `-O2`"), ("synthcpp_g", "128 C++ objects `-O2 -g`")]
data, failures, runs, kernel = {}, 0, 0, [0, 0, 0, 0]
for path in sorted(glob.glob(R + "/time/*.tsv")):
    name = os.path.basename(path).split(".")[0]; rounds = {}
    for line in list(open(path))[1:]:
        f = line.rstrip("\n").split("\t"); runs += 1; failures += f[8] != "0"
        rounds.setdefault(int(f[1]), {})[f[0]] = float(f[2])
        for i in range(4): kernel[i] += int(f[9 + i])
    full = max(len(r) for r in rounds.values())
    data.setdefault(name, []).append([r for _, r in sorted(rounds.items()) if len(r) == full])
value = lambda r, n, m: math.sqrt(r[n + "_" + m] * r[n + "_b_" + m])
def paired(k, a, b, m, get=value):
    rng = random.Random(5841); holds = [[get(r, a, m) / get(r, b, m) for r in h] for h in data[k]]
    draws = sorted(statistics.median(x for h in holds for x in rng.choices(h, k=len(h))) for _ in range(DRAWS))
    return statistics.median(x for h in holds for x in h), draws[int(DRAWS * .025)], draws[int(DRAWS * .975)]
ms = lambda k, n, m: statistics.median(value(r, n, m) for h in data[k] for r in h) / 1000
ci = lambda t: "%.3f [%.3f, %.3f]" % t
geo = lambda v: math.exp(sum(map(math.log, v)) / len(v))
print("Links that exited other than 0: %d of %d. compact_stall, compact_fail and the two others: %s.\n" % (failures, runs, kernel))
for m, title in (("mt", "Default lanes"), ("1t", "One lane on CPU 2")):
    print("### %s, over an existing output\n" % title)
    print("| Input | main, ms | head, ms | Head / main | Head without the merging / main | Head / main with both options |\n| --- | ---: | ---: | ---: | ---: | ---: |")
    cols = ([], [], [])
    for k, t in INPUTS:
        if k not in data: continue
        c = [paired(k, *p, m) for p in (("head", "main"), ("headoff", "main"), ("head", "mainon"))]
        for i in range(3): cols[i].append(c[i][0])
        print("| %s | %.3f | %.3f | %s |" % (t, ms(k, "main", m), ms(k, "head", m), " | ".join(map(ci, c))))
    print("| Geometric mean | | | %.3f | %.3f | %.3f |\n" % tuple(map(geo, cols)))
raw = lambda r, n, m: r[n + "_" + m]
print("### Second offset / first offset of one build\n\n| Input | main, default lanes | head, default lanes | main, one lane | head, one lane |\n| --- | ---: | ---: | ---: | ---: |")
for k, t in INPUTS:
    if k in data: print("| %s | %s |" % (t, " | ".join(ci(paired(k, n + "_b", n, m, raw)) for m in ("mt", "1t") for n in ("main", "head"))))
