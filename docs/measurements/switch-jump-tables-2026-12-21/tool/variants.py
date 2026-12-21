#!/usr/bin/env python3
"""variants.py OUT ARM...: per-workload medians of each arm over base (buster#5744 rule variants)."""
import glob, os, statistics, collections, sys
out = sys.argv[1]
arms = sys.argv[2:]
d = collections.defaultdict(lambda: collections.defaultdict(list))
lua = collections.defaultdict(lambda: collections.defaultdict(float))
for p in glob.glob(out + '/r*/*.csv'):
    arm, label = os.path.basename(p)[:-4].split('.', 1)
    r = p.split('/')[-2]
    for l in open(p):
        f = l.strip().split(',')
        if len(f) > 2 and f[0] and not l.startswith('#') and f[2] in ('cycles:u', 'instructions:u', 'branch-misses:u'):
            d[(label, f[2])][arm].append(float(f[0]))
            if label.startswith('lua_'):
                lua[(arm, f[2])][r] += float(f[0])
for (arm, k), v in lua.items():
    d[('lua', k)][arm] = list(v.values())
for label in ['st', 'lua', 'rad']:
    for k in ['cycles:u', 'instructions:u', 'branch-misses:u']:
        b = statistics.median(d[(label, k)]['base'])
        print('%-4s %-16s' % (label, k), ' '.join('%s %.4f' % (a, statistics.median(d[(label, k)][a]) / b) for a in arms),
              ' base %.1fM n=%d' % (b / 1e6, len(d[(label, k)]['base'])))
