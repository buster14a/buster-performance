#!/usr/bin/env python3
"""aggregate.py OUT: medians per arm and workload from round.sh's perf stat CSVs (buster#5744)."""
import collections, glob, os, statistics, sys

out = sys.argv[1]
data = collections.defaultdict(lambda: collections.defaultdict(list))
for path in glob.glob(os.path.join(out, 'r*', '*.csv')):
    name = os.path.basename(path)[:-4]
    arm, label = name.split('.', 1)
    if label.startswith('cc_'):
        label = label.split('.')[0]
    vals = {}
    for line in open(path):
        f = line.strip().split(',')
        if len(f) > 2 and f[0] and not line.startswith('#'):
            vals[f[2]] = float(f[0])
    for k, v in vals.items():
        data[(label, k)][arm].append(v)
labels = ['st', 'lua_arithmetic', 'lua_calls', 'lua_closures', 'lua_strings', 'lua_tables', 'lua', 'rad', 'cc_sqlite', 'cc_raddbg']
for (label, k), arms in list(data.items()):
    if label.startswith('lua_'):
        pass
# Lua total: per round, the sum of the five scripts.
for k in ['cycles:u', 'instructions:u', 'branches:u', 'branch-misses:u', 'cycles:k', 'task-clock']:
    for arm in ['base', 'head']:
        per_round = collections.defaultdict(float)
        for path in glob.glob(os.path.join(out, 'r*', arm + '.lua_*.csv')):
            r = path.split('/')[-2]
            for line in open(path):
                f = line.strip().split(',')
                if len(f) > 2 and f[2] == k:
                    per_round[r] += float(f[0])
        data[('lua', k)][arm] = list(per_round.values())
print('| workload | counter | n | main median | head median | head / main | main range | head range |')
print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |')
for label in labels:
    for k in ['cycles:u', 'instructions:u', 'branches:u', 'branch-misses:u', 'cycles:k', 'task-clock']:
        arms = data.get((label, k))
        if not arms:
            continue
        b, h = arms['base'], arms['head']
        mb, mh = statistics.median(b), statistics.median(h)
        scale = 1.0 if k == 'task-clock' else 1e6
        unit = ' ms' if k == 'task-clock' else ' M'
        print('| %s | %s | %d/%d | %.2f%s | %.2f%s | %.4f | %.2f–%.2f | %.2f–%.2f |' % (
            label, k, len(b), len(h), mb / scale, unit, mh / scale, unit, mh / mb,
            min(b) / scale, max(b) / scale, min(h) / scale, max(h) / scale))
