# fin_summary.py FILE...: main (arms bNN) against the branch (arms hNN) at the four placements NN of an ab3.sh table: per
# placement, the median over rounds of each counter and the median, least and most of head/base user cycles measured in the
# same round; then all placements' rounds pooled, and the geometric mean of the four placements' medians.
import sys, statistics, collections, math
for path in sys.argv[1:]:
    rows = collections.defaultdict(dict)
    for line in open(path):
        f = line.split()
        if len(f) == 6:
            rows[f[1]][int(f[0])] = [float(x) for x in f[2:]]
    print(path)
    print('%-9s %3s %12s %12s %26s %12s %8s' % ('placement', 'n', 'base cyc:u', 'head cyc:u', 'head/base: median [min, max]', 'head instr', 'ratio'))
    pooled = []
    medians = []
    for p in sorted({a[1:] for a in rows if a[0] in 'bh'}):
        b = rows['b' + p]
        h = rows['h' + p]
        rs = sorted(set(b) & set(h))
        q = [h[r][0] / b[r][0] for r in rs]
        pooled += q
        medians.append(statistics.median(q))
        bi = statistics.median(b[r][2] for r in rs)
        hi = statistics.median(h[r][2] for r in rs)
        print('%-9s %3d %12.0f %12.0f   %6.4f [%6.4f, %6.4f] %12.0f %8.4f' % (p, len(rs), statistics.median(b[r][0] for r in rs), statistics.median(h[r][0] for r in rs), statistics.median(q), min(q), max(q), hi, hi / bi))
    gm = math.exp(sum(math.log(m) for m in medians) / len(medians))
    print('pooled    %3d   median %6.4f [%6.4f, %6.4f]; geometric mean of the placement medians %6.4f' % (len(pooled), statistics.median(pooled), min(pooled), max(pooled), gm))
    print()
