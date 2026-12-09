#!/usr/bin/env python3
# place.py RESULTS: user cycles of whole compiles by side and placement (median over rounds), each over the base's
# ordinary link, and the range each side's placements span.
import collections, statistics, sys
rows = [l.split() for l in open(sys.argv[1]) if len(l.split()) == 7]
d = collections.defaultdict(list); ins = collections.defaultdict(list)
for r, side, shift, mode, group, c, i in rows:
    d[(mode, group, side, int(shift))].append(int(c)); ins[(mode, group, side, int(shift))].append(int(i))
shifts = sorted({k[3] for k in d})
print('rounds:', len({l[0] for l in rows}))
for mode in ('default', 'all'):
    for group in ('sqlite', 'lua'):
        ref = statistics.median(d[(mode, group, 'base', 0)])
        for side in ('base', 'head'):
            m = [statistics.median(d[(mode, group, side, s)]) / ref for s in shifts]
            print('%-7s %-6s %-4s | %s | min %.4f median %.4f max %.4f' % (mode, group, side, ' '.join('%.4f' % x for x in m), min(m), statistics.median(m), max(m)))
        pair = [statistics.median(d[(mode, group, 'head', s)]) / statistics.median(d[(mode, group, 'base', s)]) for s in shifts]
        print('%-7s %-6s h/b  | %s | instructions head/base %.6f' % (mode, group, ' '.join('%.4f' % x for x in pair), statistics.median(ins[(mode, group, 'head', 0)]) / statistics.median(ins[(mode, group, 'base', 0)])))
print('placements:', ' '.join(str(s) for s in shifts))
