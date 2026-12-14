#!/usr/bin/env python3
# final-summary.py DIR: the final round's compile cost and run times (resultsF), as the record's README gives them.
import sys, glob, os, statistics, math
d = sys.argv[1]
def read(path):
    r = {}
    for line in open(path):
        p = line.strip().split(',')
        if len(p) > 3 and p[0] and p[0][0].isdigit():
            r[p[2].split(':')[0] if ':' in p[2] else p[2]] = float(p[0])
    return r
print('== the Tier 1 compile of sqlite3.c, 12 alternating pairs')
for ev in ('instructions', 'cycles'):
    b = [read(f)[ev] for f in sorted(glob.glob(f'{d}/compile-base-*.csv'))]
    h = [read(f)[ev] for f in sorted(glob.glob(f'{d}/compile-head-*.csv'))]
    pairs = [read(f'{d}/compile-head-{i}.csv')[ev] / read(f'{d}/compile-base-{i}.csv')[ev] for i in range(1, 13)]
    print(f'{ev}: base median {statistics.median(b)/1e6:,.1f} M (sd {statistics.stdev(b)/1e6:.2f}), head median {statistics.median(h)/1e6:,.1f} M (sd {statistics.stdev(h)/1e6:.2f}); '
          f'medians {statistics.median(h)/statistics.median(b):.5f} ({(statistics.median(h)-statistics.median(b))/1e6:+.1f} M); pairs median {statistics.median(pairs):.5f}, range {min(pairs):.5f} to {max(pairs):.5f}')
print('== run times: head/base, per padding the median of five rounds')
pads = sorted({int(os.path.basename(f).split('-')[2]) for f in glob.glob(f'{d}/run-base-*.csv')})
for w in ('speedtest1', 'tables', 'arithmetic', 'calls', 'strings', 'closures'):
    for ev in ('instructions', 'cycles'):
        ratios = []
        for pad in pads:
            b = [read(f)[ev] for f in glob.glob(f'{d}/run-base-{pad}-*-{w}.csv')]
            h = [read(f)[ev] for f in glob.glob(f'{d}/run-head-{pad}-*-{w}.csv')]
            ratios.append(statistics.median(h) / statistics.median(b))
        geo = math.exp(sum(math.log(r) for r in ratios) / len(ratios))
        print(f'{w:10s} {ev:12s} median {statistics.median(ratios):.4f} geomean {geo:.4f} range {min(ratios):.4f} to {max(ratios):.4f}  ' + ' '.join(f'{r:.4f}' for r in ratios))
