# bgate_table.py DIR A B: bgate.sh's rows: tier0_validate's ns, cycles and instructions a typed entry by each compiler
# (the median of the rounds' 21-pass medians), and B's ns over A's (the median of the rounds' ratios, lowest, highest).
import sys, glob, os, statistics
d, a, b = sys.argv[1:4]
print('| input | %s ns/entry | cycles | instructions | %s ns/entry | cycles | instructions | ns, %s / %s | rounds |' % (a, b, b, a))
print('|---|---:|---:|---:|---:|---:|---:|---:|---|')
for inp in ('musl', 'sqlite', 'lua', 'generated'):
    rows = {}
    for who in (a, b):
        for path in glob.glob(os.path.join(d, '%s-%s-*.txt' % (inp, who))):
            rnd = int(path.rsplit('-', 1)[1][:-4])
            for line in open(path):
                f = line.split()
                if f and f[0] == 'validate':
                    rows.setdefault(rnd, {})[who] = (float(f[1]), float(f[2]), float(f[3]))
    rs = sorted(r for r in rows if a in rows[r] and b in rows[r])
    med = lambda who, k: statistics.median(rows[r][who][k] for r in rs)
    ratios = [rows[r][b][0] / rows[r][a][0] for r in rs]
    print('| %s | %.2f | %.2f | %.2f | %.2f | %.2f | %.2f | **%.3f** | %.3f to %.3f (%d) |' % (inp, med(a, 0), med(a, 1), med(a, 2), med(b, 0), med(b, 1), med(b, 2), statistics.median(ratios), min(ratios), max(ratios), len(rs)))
