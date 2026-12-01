import sys
from collections import defaultdict
# fncmp.py A.tsv B.tsv: per function, instructions and tag groups, B - A, for functions that changed.
def load(p):
    d = defaultdict(lambda: defaultdict(int))
    for ln in open(p):
        l = ln.rstrip('\n').split('\t')
        if l[0] == '#ins':
            fn, tag, n = l[1], l[3], int(l[5])
            d[fn]['all'] += n
            g = 'SL' if tag in 'SL' else 'ehx' if tag in 'ehx' else 'TtUu' if tag in 'TtUu' else 'CR' if tag in 'CR' else 'other'
            d[fn][g] += n
            if tag == 'S': d[fn]['S'] += n
    return d
a, b = load(sys.argv[1]), load(sys.argv[2])
rows = []
tot = defaultdict(int)
for fn in set(a) | set(b):
    diff = {k: b[fn][k] - a[fn][k] for k in ('all', 'SL', 'S', 'ehx', 'TtUu', 'CR', 'other')}
    for k, v in diff.items(): tot[k] += v
    if any(diff.values()):
        rows.append((diff['all'], fn, diff))
rows.sort()
print('%-40s %10s %10s %10s %10s %10s %10s' % ('function', 'all', 'S+L', 'S', 'e+h+x', 'TtUu', 'C+R'))
sel = rows if len(rows) <= 60 else rows[:30] + rows[-30:]
for d, fn, diff in sel:
    print('%-40s %10d %10d %10d %10d %10d %10d' % (fn[:40], diff['all'], diff['SL'], diff['S'], diff['ehx'], diff['TtUu'], diff['CR']))
print('%-40s %10d %10d %10d %10d %10d %10d' % ('TOTAL (%d changed)' % len(rows), tot['all'], tot['SL'], tot['S'], tot['ehx'], tot['TtUu'], tot['CR']))
