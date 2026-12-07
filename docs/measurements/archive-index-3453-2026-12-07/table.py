#!/usr/bin/env python3
# table.py DIR BASE HEAD: the gate's cells, each the median over the rounds of a compiler's least ticks a call, and
# HEAD's over BASE's; DIFFERENT where the two compilers' results (error, counts, checksum) differ.
import glob, statistics, sys
d, base, head = sys.argv[1:4]
names = ['own members, in order', 'three a member, in order', 'descending', 'last two swapped', 'first two swapped', 'at random, few members', 'at random, many members', 'the magic alone', 'an index of no symbols', 'a member and no index']
def read(v):
    cells = {}
    for path in sorted(glob.glob(f'{d}/{v}-*.txt')):
        for line in open(path):
            f = line.rstrip('\n').split('\t')
            if f[0] == 'gate':
                cells.setdefault((int(f[1]), int(f[2])), []).append((float(f[3]), tuple(f[4:])))
    return cells
a, b = read(base), read(head)
sizes = sorted({k[0] for k in a if k[0] != 0})
def cell(n, p):
    x = statistics.median(t for t, _ in a[(n, p)]); y = statistics.median(t for t, _ in b[(n, p)])
    same = {r for _, r in a[(n, p)]} == {r for _, r in b[(n, p)]}
    return x, y, y / x, same
print('| Symbols | ' + ' | '.join(names[:7]) + ' |')
print('| ---: |' + ' ---: |' * 7)
for n in sizes:
    row = []
    for p in range(7):
        x, y, r, same = cell(n, p)
        row.append(f'{x:.0f} → {y:.0f} ({r:.3f}{"" if same else " DIFFERENT"})')
    print(f'| {n} | ' + ' | '.join(row) + ' |')
print()
for p in range(7, 10):
    x, y, r, same = cell(0, p)
    print(f'{names[p]}: {x:.1f} → {y:.1f} ({r:.3f}{"" if same else " DIFFERENT"})')
print()
for p in range(7):
    ratios = [cell(n, p)[2] for n in sizes]
    print(f'{names[p]}: {min(ratios):.3f} to {max(ratios):.3f}, {sum(r > 1 for r in ratios)} of {len(ratios)} above 1')
