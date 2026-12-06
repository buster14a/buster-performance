#!/usr/bin/env python3
# stat-table.py DIR VARIANT...: stat.sh's counters by each compiler, the median of the runs, in millions.
import statistics, sys, glob
d = sys.argv[1]
events = ['cycles:u', 'instructions:u', 'ls_stlf:u', 'bp_redirects.resync:u']
names = ['User cycles', 'User instructions', 'Loads forwarded from a store (`ls_stlf`)', 'Resyncs (`bp_redirects.resync`)']
table = {}
for v in sys.argv[2:]:
    for path in glob.glob(f'{d}/stat-{v}-*.csv'):
        for line in open(path):
            p = line.strip().split(',')
            if len(p) > 3 and p[2] in events:
                table.setdefault((v, p[2]), []).append(float(p[0]) / 1e6)
print('| Millions | ' + ' | '.join(sys.argv[2:]) + ' |')
print('| --- |' + ' ---: |' * len(sys.argv[2:]))
for e, n in zip(events, names):
    print(f'| {n} | ' + ' | '.join(f'{statistics.median(table[(v, e)]):,.1f}' for v in sys.argv[2:]) + ' |')
