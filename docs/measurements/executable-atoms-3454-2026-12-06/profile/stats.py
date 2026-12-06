#!/usr/bin/env python3
# stats.py DIR VARIANT...: perf stat's three runs' medians (millions) and the profile's shares of the layout's functions.
import glob, re, statistics, sys
d = sys.argv[1]
for v in sys.argv[2:]:
    counts = {}
    for path in sorted(glob.glob(f'{d}/stat-{v}-*.csv')):
        for line in open(path):
            f = line.split(',')
            if len(f) > 2 and f[0].isdigit():
                counts.setdefault(f[2], []).append(int(f[0]))
    shares = []
    for line in open(f'{d}/{v}.report'):
        m = re.match(r'\s*([\d.]+)%\s+\S+\s+\S+\s+\[\.\] (\S+)', line)
        if m and m.group(2) in ('executable_count', 'executable_count_atoms', 'executable_place', 'executable_lay_out', 'lane_wait'):
            shares.append(f'{m.group(2)} {m.group(1)}%')
    print(f'{d} {v}: ' + ', '.join(f'{k} {statistics.median(x) / 1e6:.1f}M' for k, x in counts.items()) + '; ' + ', '.join(shares))
