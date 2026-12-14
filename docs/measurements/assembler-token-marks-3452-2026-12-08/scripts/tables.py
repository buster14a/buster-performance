# tables.py RECORD: the README's tables from the gates' rows. A row's value is the median over its rounds; a ratio is
# the variant's median over main's (am), and aa is main's second copy, the A/A control.
import sys, statistics, collections
def load(path):
    rows = collections.defaultdict(lambda: collections.defaultdict(list)); order = []
    for line in open(path):
        f = line.split()
        if len(f) != 11: continue
        rows[f[2]][f[1]].append([float(x) for x in f[3:]])
        if f[2] not in order: order.append(f[2])
    return rows, order
med = lambda runs, f: statistics.median(f(v) for v in runs)
lp = lambda v: v[0] + v[1]
total = lambda v: v[6]
record = sys.argv[1]
rows, order = load(record + "/gate-4/rows.txt")
print("Final gate (gate-4, seven rounds): c2 against main\n")
print("| Row | main lex + parse (ms) | c2 lex + parse (ms) | c2 / main | A/A | main total (ms) | c2 total (ms) | c2 / main | A/A |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for row in order:
    r = rows[row]
    print("| %s | %.3f | %.3f | %.3f | %.3f | %.3f | %.3f | %.3f | %.3f |" % (row, med(r["am"], lp), med(r["c2"], lp), med(r["c2"], lp) / med(r["am"], lp), med(r["aa"], lp) / med(r["am"], lp), med(r["am"], total), med(r["c2"], total), med(r["c2"], total) / med(r["am"], total), med(r["aa"], total) / med(r["am"], total)))
print("\nThe forms (gate-2 and gate-3, five rounds each): lex + parse over main's\n")
rows2, order2 = load(record + "/gate-2/rows.txt")
rows3, _ = load(record + "/gate-3/rows.txt")
print("| Row | A/A (gate-2) | a1 | b1 | m1 (gate-2) | A/A (gate-3) | m1 (gate-3) | c1 |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for row in order2:
    a, b = rows2[row], rows3[row]
    q = lambda r, n: med(r[n], lp) / med(r["am"], lp)
    print("| %s | %.3f | %.3f | %.3f | %.3f | %.3f | %.3f | %.3f |" % (row, q(a, "aa"), q(a, "a1"), q(a, "b1"), q(a, "m1"), q(b, "aa"), q(b, "m1"), q(b, "c1")))
