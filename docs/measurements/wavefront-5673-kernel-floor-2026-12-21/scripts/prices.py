#!/usr/bin/env python3
"""Medians of the unit-price runs (buster#5673). usage: prices.py KPRICE_DIR > prices.tsv"""
import glob, statistics, collections, sys, os
rows = collections.OrderedDict()
for f in sorted(glob.glob(os.path.join(sys.argv[1], 'run*.tsv'))) + sorted(glob.glob(os.path.join(sys.argv[1], 'more*.tsv'))):
    for l in open(f):
        if l.startswith('#'):
            continue
        p = [x.strip() for x in l.rstrip('\n').split('\t')]
        if len(p) < 6 or p[0].startswith('the same, an entry'):
            continue
        rows.setdefault((p[0], p[2]), []).append((float(p[3]), float(p[4]), float(p[5])))
print('operation\tunit\tsamples\tuser_cycles\tkernel_cycles\tcycles\tcycles_min\tcycles_max')
for (name, unit), v in rows.items():
    med = lambda i: statistics.median(x[i] for x in v)
    print(f'{name}\t{unit}\t{len(v)}\t{med(0):.1f}\t{med(1):.1f}\t{med(2):.1f}\t{min(x[2] for x in v):.1f}\t{max(x[2] for x in v):.1f}')
