import sys, re, collections, statistics
rows = []
for line in open(sys.argv[1]):
    if line.startswith(' '): continue
    p = line.rstrip('\n').split(' ', 6)
    if len(p) < 7: continue
    rows.append((p[0], int(p[1]), int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6]))
tot = sum(r[1] for r in rows)
by = collections.defaultdict(list)
for cls, cyc, n, nm, st, tk, s in rows:
    by[s].append(cyc)
print("total %.2fM; per shape: n, sum, mean, median, p90, max; share of sum above 4x median" % (tot / 1e6))
top = sorted(by.items(), key=lambda kv: -sum(kv[1]))[:int(sys.argv[2])]
for s, v in top:
    v.sort(); med = statistics.median(v); p90 = v[int(len(v) * 0.9)]
    tail = sum(x for x in v if x > 4 * med)
    print("%-22s n=%5d sum=%7.1fK mean=%6.1f med=%5.0f p90=%6.0f max=%7d tail>4med=%4.1f%%" % (s[:22], len(v), sum(v) / 1e3, sum(v) / len(v), med, p90, v[-1], 100 * tail / sum(v)))
# global: sum of per-unit min(cyc, 4*median of its shape) for shapes with >= 8 instances
capped = 0; uncapped = 0
for s, v in by.items():
    if len(v) >= 8:
        med = statistics.median(v)
        capped += sum(min(x, 4 * med) for x in v); uncapped += sum(v)
print("shapes with >=8 instances: %.2fM ticks, of which above 4x the shape's median: %.2fM (%.1f%%)" % (uncapped / 1e6, (uncapped - capped) / 1e6, 100 * (uncapped - capped) / uncapped))
allv = sorted(r[1] for r in rows)
big = sum(x for x in allv if x > 3000)
print("units over 3,000 ticks: %d, holding %.2fM ticks (%.1f%% of body)" % (sum(1 for x in allv if x > 3000), big / 1e6, 100 * big / tot))
big = sum(x for x in allv if x > 1000)
print("units over 1,000 ticks: %d, holding %.2fM ticks (%.1f%% of body)" % (sum(1 for x in allv if x > 1000), big / 1e6, 100 * big / tot))
