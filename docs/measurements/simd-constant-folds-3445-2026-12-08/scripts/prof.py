#!/usr/bin/env python3
# prof.py BASE HEAD: samples by symbol for each side (all runs added) and the symbols whose counts differ most.
import collections, re, sys
def load(p):
    d = collections.Counter()
    for l in open(p):
        m = re.match(r'\s*(\d+)\s+\[.\]\s+(\S+)', l)
        if m: d[m.group(2)] += int(m.group(1))
    return d
b = load(sys.argv[1]); h = load(sys.argv[2])
tb = sum(b.values()); th = sum(h.values())
print('samples: base %d, head %d, head/base %.4f (%+d)' % (tb, th, th / tb, th - tb))
rows = sorted(set(b) | set(h), key=lambda s: -abs(h[s] - b[s]))
print('    base     head    diff  sigma  symbol')
for s in rows[:int(sys.argv[3]) if len(sys.argv) > 3 else 30]: print('%8d %8d %+7d %6.1f  %s' % (b[s], h[s], h[s] - b[s], (h[s] - b[s]) / max(1, (b[s] + h[s])) ** 0.5, s))
