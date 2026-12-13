#!/usr/bin/env python3
# table.py DIR BASE HEAD: the gate's cells, each the median over the rounds of a compiler's least ticks a call, and
# HEAD's over BASE's.
import glob, statistics, sys
d, base, head = sys.argv[1:4]
names = ['common', 'NONE first', 'NONE last', 'last field first', 'NONE in every batch', 'a field out of order in every batch', 'PC32 first', 'PC32 last', 'symbol past the table, last', 'NONE without a symbol first', 'common from the 9th entry']
def read(v):
    cells = {}
    for path in sorted(glob.glob(f'{d}/{v}-*.txt')):
        for line in open(path):
            f = line.rstrip('\n').split('\t')
            if f[0] == 'gate':
                cells.setdefault((int(f[1]), int(f[2])), []).append((float(f[3]), tuple(f[4:])))
    return cells
a, b = read(base), read(head)
sizes = sorted({k[0] for k in a})
worst = {}
print('| Relocations | ' + ' | '.join(names) + ' |')
print('| ---: |' + ' ---: |' * len(names))
for n in sizes:
    row = []
    for p in range(len(names)):
        x = statistics.median(t for t, _ in a[(n, p)]); y = statistics.median(t for t, _ in b[(n, p)])
        same = {r for _, r in a[(n, p)]} == {r for _, r in b[(n, p)]} or a[(n, p)][0][1][0] != '0'
        ratio = y / x
        worst[p] = max(worst.get(p, 0), ratio)
        row.append(f'{x:.0f} → {y:.0f} ({ratio:.3f}{"" if same else " DIFFERENT"})')
    print(f'| {n} | ' + ' | '.join(row) + ' |')
print()
for p, name in enumerate(names):
    ratios = [statistics.median(t for t, _ in b[(n, p)]) / statistics.median(t for t, _ in a[(n, p)]) for n in sizes]
    print(f'{name}: {min(ratios):.3f} to {max(ratios):.3f}, {sum(r > 1 for r in ratios)} of {len(ratios)} above 1')
