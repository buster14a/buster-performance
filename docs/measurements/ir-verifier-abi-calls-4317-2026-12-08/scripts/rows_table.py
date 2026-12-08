#!/usr/bin/env python3
# rows_table.py OUT/rows.txt BASE HEAD: each shape's medians of ns per instruction by size, and head / base.
import statistics, sys
path, base, head = sys.argv[1:4]
data = {}
for l in open(path):
    f = l.split()
    if len(f) == 6:
        data.setdefault((f[2], int(f[3]), int(f[4]), f[0]), []).append(float(f[5]))
shapes = sorted({(k[0], k[1]) for k in data}, key=lambda s: (['hint', 'indirect', 'atomic', 'stack', 'fence', 'abi'].index(s[0]), -s[1]))
sizes = sorted({k[2] for k in data})
print('| rows | one in | ' + ' | '.join('%d' % s for s in sizes) + ' |')
print('|---|---:|' + '---:|' * len(sizes))
worst = 0.0
best = 9.0
for kind, every in shapes:
    cells = []
    for size in sizes:
        b = statistics.median(data[(kind, every, size, base)])
        h = statistics.median(data[(kind, every, size, head)])
        worst = max(worst, h / b)
        best = min(best, h / b)
        cells.append('%.3f → %.3f (%.3f)' % (b, h, h / b))
    print('| %s | %d | ' % (kind, every) + ' | '.join(cells) + ' |')
print()
print('head / base: %.3f to %.3f over %d rows' % (best, worst, len(shapes) * len(sizes)))
