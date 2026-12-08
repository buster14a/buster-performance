# rest_table.py DIR A B: the vector path's ticks outside the tables (tier0_validate_accepts' less tier0_scan_tables'),
# B over A, by route and input and by the function's entries: the median of the rounds' ratios, and their range.
import sys, glob, os, statistics
d, a, b = sys.argv[1:4]
bins = [(0, 64), (64, 256), (256, 1024), (1024, 4096), (4096, 1 << 30)]
def load(path):
    rows = []
    for line in open(path):
        f = line.split()
        if len(f) == 10 and f[0] == 'G':
            rows.append((int(f[1]), int(f[8]) - int(f[7]), int(f[7])))
    return rows
print('| route | input | entries | functions | %s ticks an entry outside the tables | %s / %s | rounds |' % (a, b, a))
print('|---|---|---|---:|---:|---:|---|')
for route in ('tier1', 'no-tape'):
    for inp in ('sqlite', 'lua', 'musl'):
        rounds = sorted(int(p.rsplit('-', 1)[1][:-4]) for p in glob.glob(os.path.join(d, '%s-%s-%s-*.txt' % (route, inp, a))))
        data = {r: (load(os.path.join(d, '%s-%s-%s-%d.txt' % (route, inp, a, r))), load(os.path.join(d, '%s-%s-%s-%d.txt' % (route, inp, b, r)))) for r in rounds}
        for lo, hi in bins + [(0, 1 << 30)]:
            ratios = []; base = []; n = 0; entries = 0
            for r in rounds:
                ra, rb = data[r]
                sa = sum(x[1] for x in ra if lo <= x[0] < hi); sb = sum(x[1] for x in rb if lo <= x[0] < hi)
                n = sum(1 for x in ra if lo <= x[0] < hi); entries = sum(x[0] for x in ra if lo <= x[0] < hi)
                if sa: ratios.append(sb / sa); base.append(sa)
            if ratios:
                label = 'all' if hi - lo == 1 << 30 else ('%d and more' % lo if hi == 1 << 30 else '%d to %d' % (lo, hi - 1))
                print('| %s | %s | %s | %d | %.2f | %.3f | %.3f to %.3f |' % (route, inp, label, n, statistics.median(base) / entries, statistics.median(ratios), min(ratios), max(ratios)))
