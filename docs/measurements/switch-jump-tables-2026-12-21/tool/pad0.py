#!/usr/bin/env python3
"""pad0.py OUT: buster#5744's pre-registered pad-0 compile rerun - pooled median ratios to main, and the verdict."""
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
verdicts = []
for label in ['cc_sqlite', 'cc_raddbg']:
    for k in ['cycles:u', 'instructions:u', 'branch-misses:u', 'cycles:k', 'task-clock']:
        a = d[(label, k)]
        b = statistics.median(a['base-p0'])
        s = statistics.median(a['same-p0']) / b
        h = statistics.median(a['head-p0']) / b
        print('%-9s %-15s n=%d/%d/%d  main %.3f  same %.4f  head %.4f' % (label, k, len(a['base-p0']), len(a['same-p0']), len(a['head-p0']), b / (1 if k == 'task-clock' else 1e6), s, h))
        if k == 'cycles:u':
            verdicts.append((label, h, s))
noisy = any(abs(s - 1.0) > 0.003 for _, _, s in verdicts)
fail = any(h > 1.003 for _, h, _ in verdicts)
print('verdict:', 'inconclusive (control off by > 0.003)' if noisy else ('fail' if fail else 'pass'))
