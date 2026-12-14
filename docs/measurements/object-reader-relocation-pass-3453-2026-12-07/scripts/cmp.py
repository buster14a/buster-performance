#!/usr/bin/env python3
# cmp.py BASE.txt HEAD.txt [N]: attr.py outputs compared, by the largest differences.
import collections, sys
def load(p):
    d = collections.Counter()
    for l in open(p):
        v, k = l.split(None, 1); d[k.strip()] += int(v)
    return d
b = load(sys.argv[1]); h = load(sys.argv[2]); n = int(sys.argv[3]) if len(sys.argv) > 3 else 40
keys = sorted(set(b) | set(h), key=lambda k: -(abs(h[k] - b[k])))
print('%-44s %9s %9s %8s' % ('where', 'base', 'head', 'delta'))
for k in keys[:n]:
    print('%-44s %9d %9d %+8d' % (k, b[k], h[k], h[k] - b[k]))
print('total', sum(b.values()), sum(h.values()), sum(h.values()) - sum(b.values()))
