#!/usr/bin/env python3
# hotset.py COUNTS SYMS [FUNCTIONS]: the compile's code by how often it runs: distinct instructions and their bytes that
# hold given shares of the executed instructions, in all and by part; and the simulator's per-function columns by part.
import sys, bisect, collections
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
syms = []
for l in open(sys.argv[2]):
    a = l.split()
    if len(a) == 4: syms.append((int(a[0], 16), int(a[1], 16), a[3]))
starts = [s[0] for s in syms]
def find(ip):
    i = bisect.bisect_right(starts, ip) - 1
    return syms[i][2] if i >= 0 and ip < syms[i][0] + max(syms[i][1], 1) else '?'
groups = collections.defaultdict(list)
for l in open(sys.argv[1]):
    a = l.split(); ip = int(a[0], 16); c = int(a[1]); n = int(a[2])
    p = part(find(ip))
    g = 'the generator' if p.startswith('generator') else 'the front' if p.startswith('front') else 'the rest'
    for k in ('all', g, p): groups[k].append((c, n or 4))
print('%-46s %12s %9s %9s | distinct instructions (and KB) holding 50%%, 80%%, 90%%, 95%%, 99%%, 99.9%% of the executed' % ('', 'executed', 'distinct', 'KB'))
for k in ['all', 'the generator', 'the front', 'the rest'] + sorted(g for g in groups if ':' in g):
    v = sorted(groups[k], reverse=True); t = sum(c for c, n in v); acc = 0; b = 0; res = []; marks = [0.5, 0.8, 0.9, 0.95, 0.99, 0.999]; m = 0
    for i, (c, n) in enumerate(v):
        acc += c; b += n
        while m < len(marks) and acc >= marks[m] * t: res.append('%6d (%5.1f)' % (i + 1, b / 1024)); m += 1
    print('%-46s %12d %9d %9.1f | %s' % (k, t, len(v), sum(n for c, n in v) / 1024, ' '.join(res)))
if len(sys.argv) > 3:
    rows = collections.defaultdict(lambda: [0] * 10)
    head = None
    for l in open(sys.argv[3]):
        a = l.split()
        if head is None: head = a; continue
        p = part(a[0]); g = 'the generator' if p.startswith('generator') else 'the front' if p.startswith('front') else 'the rest'
        for k in ('all', g, p):
            for i in range(10): rows[k][i] += int(a[1 + i])
    print()
    print('%-46s %12s %9s %10s %10s %9s %11s %9s | packed: %9s %11s %9s' % ('the model, by part', 'instructions', 'distinct', 'taken', 'lookups', 'misses', 'decoded', 'ic misses', 'misses', 'decoded', 'ic misses'))
    for k in ['all', 'the generator', 'the front', 'the rest'] + sorted(g for g in rows if ':' in g):
        r = rows[k]
        print('%-46s %12d %9d %10d %10d %9d %11d %9d | %17d %11d %9d' % (k, r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7], r[8], r[9]))
