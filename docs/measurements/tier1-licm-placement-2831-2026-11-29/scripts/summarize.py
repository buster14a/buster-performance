#!/usr/bin/env python3
# Summarizes #2831's 9700X compile runs: perf stat -x, CSVs named stat-TAG-TREE-ROUND.csv, medians and ranges of user
# instructions and cycles, and head against base by medians and by the per-round paired ratio's median.
import glob, os, re, statistics, sys
d = sys.argv[1]
runs = {}
for path in glob.glob(os.path.join(d, 'stat-*.csv')):
    m = re.match(r'stat-(.+)-(base|head)-(\d+)\.csv$', os.path.basename(path))
    if not m:
        continue
    tag, tree, rnd = m.group(1), m.group(2), int(m.group(3))
    values = {}
    for line in open(path):
        parts = line.strip().split(',')
        if len(parts) > 3 and parts[0] and parts[0][0].isdigit():
            values[parts[2]] = int(parts[0])
    runs.setdefault(tag, {}).setdefault(tree, {})[rnd] = values
print('| Configuration | Event | base median | head median | head − base | paired ratio median | base range | head range | runs |')
print('| --- | --- | ---: | ---: | ---: | ---: | --- | --- | ---: |')
for tag in sorted(runs):
    for event in ('instructions:u', 'cycles:u'):
        b = runs[tag].get('base', {})
        h = runs[tag].get('head', {})
        rounds = sorted(set(b) & set(h))
        bv = [b[r][event] for r in rounds if event in b[r]]
        hv = [h[r][event] for r in rounds if event in h[r]]
        ratios = [h[r][event] / b[r][event] for r in rounds if event in b[r] and event in h[r]]
        if not bv:
            continue
        bm, hm = statistics.median(bv), statistics.median(hv)
        print('| %s | %s | %.1f M | %.1f M | %+.1f M (%+.2f%%) | %.4f | %.1f–%.1f M | %.1f–%.1f M | %d |' % (
            tag.replace('_', ' ').strip(), event, bm / 1e6, hm / 1e6, (hm - bm) / 1e6, 100 * (hm - bm) / bm,
            statistics.median(ratios), min(bv) / 1e6, max(bv) / 1e6, min(hv) / 1e6, max(hv) / 1e6, len(rounds)))
