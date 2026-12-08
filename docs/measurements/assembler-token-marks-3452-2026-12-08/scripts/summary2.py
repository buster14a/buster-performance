# summary2.py ROWS: per row, main's median lex, parse and total (ms), then each variant's lex+parse over main's:
# the ratio of medians and, in brackets, the lowest and highest ratio of a round (each round pairs the variant's run
# with main's of that round).
import sys, statistics, collections
rows = collections.defaultdict(lambda: collections.defaultdict(dict))
order = []
for line in open(sys.argv[1]):
    f = line.split()
    if len(f) != 11:
        continue
    rows[f[2]][f[1]][int(f[0])] = [float(x) for x in f[3:]]
    if f[2] not in order: order.append(f[2])
names = [n for n in ["aa", "a1", "m1", "b1", "c1", "c2", "c3"] if any(n in r for r in rows.values())]
print("| Row | main lex | main parse | main total | " + " | ".join(names) + " |")
print("| --- | ---: | ---: | ---: | " + " | ".join("---:" for n in names) + " |")
lp = lambda v: v[0] + v[1]
for row in order:
    base = rows[row]["am"]
    med = lambda runs, f: statistics.median(f(v) for v in runs.values())
    cells = []
    for n in names:
        runs = rows[row][n]
        per = [lp(runs[r]) / lp(base[r]) for r in runs if r in base and lp(base[r]) > 0]
        cells.append("%.3f [%.3f, %.3f]" % (med(runs, lp) / med(base, lp), min(per), max(per)))
    print("| %s | %.3f | %.3f | %.3f | %s |" % (row, med(base, lambda v: v[0]), med(base, lambda v: v[1]), med(base, lambda v: v[6]), " | ".join(cells)))
