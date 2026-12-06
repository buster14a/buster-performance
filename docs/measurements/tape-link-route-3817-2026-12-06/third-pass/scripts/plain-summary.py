#!/usr/bin/env python3
# plain-summary.py DIRECTORY NAME...: variants-job.sh's counts of a plain -c of sqlite3.c, medians of rounds 1 to 11
# for each build named (the first is the reference), with the instruction count's range and the objects' hashes.
import statistics
import sys

r = sys.argv[1]


def read_round(c, i):
    events = {}
    for line in open('%s/plain.%s.perf.%d' % (r, c, i)):
        p = line.strip().split(',')
        if len(p) > 2:
            try:
                events[p[2]] = float(p[0])
            except ValueError:
                pass
    wall = int(open('%s/plain.%s.wall.%d' % (r, c, i)).read().split()[1])
    return events, wall, open('%s/plain.%s.object.%d' % (r, c, i)).read().strip()


base = None
print('| build | user instructions M | range M | against the base | user cycles M | against the base | wall ms | object |')
print('|---|---:|---|---:|---:|---:|---:|---|')
for c in sys.argv[2:]:
    ins, cyc, walls, objects = [], [], [], set()
    for i in range(1, 12):
        events, wall, obj = read_round(c, i)
        ins.append(events['instructions:u'] / 1e6)
        cyc.append(events['cycles:u'] / 1e6)
        walls.append(wall / 1e6)
        objects.add(obj)
    m, y = statistics.median(ins), statistics.median(cyc)
    if base is None:
        base = (m, y)
    print('| %s | %.3f | %.3f to %.3f | %+.3f M (%+.3f%%) | %.2f | %+.2f%% | %.3f | %s |' % (
        c, m, min(ins), max(ins), m - base[0], 100 * (m - base[0]) / base[0], y, 100 * (y - base[1]) / base[1], statistics.median(walls), ' '.join(sorted(objects))))
