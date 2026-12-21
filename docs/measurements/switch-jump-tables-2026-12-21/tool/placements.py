#!/usr/bin/env python3
"""placements.py OUT: per-placement head/main medians of compile counters (buster#5744 placement sweep)."""
import glob, os, statistics, collections, sys
out = sys.argv[1]
d = collections.defaultdict(lambda: collections.defaultdict(list))
for p in glob.glob(out + '/r*/*.csv'):
    arm, label = os.path.basename(p)[:-4].split('.', 1)
    label = label.split('.')[0]
    for l in open(p):
        f = l.strip().split(',')
        if len(f) > 2 and f[0] and not l.startswith('#'):
            d[(label, f[2])][arm].append(float(f[0]))
for label in ['cc_sqlite', 'cc_raddbg']:
    for k in ['cycles:u', 'instructions:u', 'branch-misses:u']:
        cells = []
        for n in ['0', '16', '32', '48', '1040']:
            b = statistics.median(d[(label, k)]['base-p' + n])
            h = statistics.median(d[(label, k)]['head-p' + n])
            cells.append('p%s %.4f' % (n, h / b))
        base_all = [statistics.median(d[(label, k)]['base-p' + n]) for n in ['0', '16', '32', '48', '1040']]
        print('%-9s %-15s %s   main spread %.4f' % (label, k, '  '.join(cells), max(base_all) / min(base_all)))
