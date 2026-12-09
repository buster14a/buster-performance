#!/usr/bin/env python3
# whole.py RESULTS: per policy and corpus, head / base and base-again / base (the A/A control) of whole compiles' user
# cycles and instructions: each round's ratio and the median.
import collections, statistics, sys
rows = [l.split() for l in open(sys.argv[1]) if len(l.split()) == 6]
d = collections.defaultdict(dict)
for mode, r, label, group, c, i in rows: d[(mode, group, int(r))][label] = (int(c), int(i))
print('policy corpus rounds | base cycles (median) | cycles head/base median (rounds) | cycles A/A median (rounds) | instructions head/base | instructions A/A')
for mode in ('default', 'all'):
    for group in ('sqlite', 'lua', 'musl'):
        rs = sorted(k[2] for k in d if k[0] == mode and k[1] == group and len(d[k]) == 3)
        if not rs: continue
        hc = [d[(mode, group, r)]['head'][0] / d[(mode, group, r)]['base'][0] for r in rs]
        ac = [d[(mode, group, r)]['base-again'][0] / d[(mode, group, r)]['base'][0] for r in rs]
        hi = [d[(mode, group, r)]['head'][1] / d[(mode, group, r)]['base'][1] for r in rs]
        ai = [d[(mode, group, r)]['base-again'][1] / d[(mode, group, r)]['base'][1] for r in rs]
        b = statistics.median(d[(mode, group, r)]['base'][0] for r in rs)
        print('%-7s %-6s %d | %.4g | %.4f (%s) | %.4f (%s) | %.6f | %.6f' % (mode, group, len(rs), b, statistics.median(hc), ' '.join('%.4f' % x for x in hc), statistics.median(ac), ' '.join('%.4f' % x for x in ac), statistics.median(hi), statistics.median(ai)))
