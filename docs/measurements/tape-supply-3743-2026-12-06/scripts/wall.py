#!/usr/bin/env python3
# wall.py LOG...: wall.sh's logs as a table: a variant's median wall time over the rounds, and against the first variant.
import re, sys, statistics, collections
vals = collections.defaultdict(list); order = []
for p in sys.argv[1:]:
    for l in open(p):
        m = re.match(r'(\S+) (\S+) (\S+) (\d+) (\S+) T ([0-9.]+) \+- ([0-9.]+)', l)
        if not m: continue
        k = (m.group(2), m.group(3))
        if k not in order: order.append(k)
        vals[k + (m.group(5),)].append(float(m.group(6)) * 1e3)
for mode, unit in order:
    vs = [k[2] for k in vals if k[:2] == (mode, unit)]
    vs.sort(key=lambda v: (not v.startswith('main'), v))
    base = statistics.median(vals[(mode, unit, vs[0])])
    print('%-12s %-7s ' % (unit, mode) + '  '.join('%s %.3f ms (%.3f..%.3f, x%d)%s' % (v, statistics.median(vals[(mode, unit, v)]), min(vals[(mode, unit, v)]), max(vals[(mode, unit, v)]), len(vals[(mode, unit, v)]), '' if v == vs[0] else ' %+.1f%%' % (100 * (statistics.median(vals[(mode, unit, v)]) - base) / base)) for v in vs))
