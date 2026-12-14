#!/usr/bin/env python3
# whole4.py RESULTS: user cycles of each build over the base's, by round, and the median; instructions likewise.
import collections, statistics, sys
rows = [l.split() for l in open(sys.argv[1]) if len(l.split()) == 6]
d = collections.defaultdict(dict)
for r, label, mode, group, c, i in rows: d[(mode, group, int(r))][label] = (int(c), int(i))
print('policy corpus build | cycles over base: median (rounds) | instructions over base')
for mode in ('all', 'default'):
    for group in ('sqlite', 'lua'):
        rs = sorted(k[2] for k in d if k[0] == mode and k[1] == group and len(d[k]) == 4)
        for label in ('v6', 'basepad', 'v6pad'):
            c = [d[(mode, group, r)][label][0] / d[(mode, group, r)]['base'][0] for r in rs]
            i = [d[(mode, group, r)][label][1] / d[(mode, group, r)]['base'][1] for r in rs]
            print('%-7s %-6s %-7s | %.4f (%s) | %.6f' % (mode, group, label, statistics.median(c), ' '.join('%.4f' % x for x in c), statistics.median(i)))
