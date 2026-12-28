#!/usr/bin/env python3
# cntab.py BASE:TAG0 BIN:TAG1 ... CORPUS,CORPUS: totals against the first.
import sys, os
sys.path.insert(0, '/tmp/claude-0/s/744440734721/scratchpad/tools')
os.environ.setdefault('WF_SCRATCH', '/tmp/claude-0/s/744440734721/scratchpad')
import spmu
S = os.environ['WF_SCRATCH']
def tot(t, c):
    v = [0] * 8
    for l in open(f'{S}/cnt/{t}.{c}'):
        a, n, nl, ns, x, bm, im, dm, l2 = l.split(); x = int(x)
        for k, y in enumerate((int(n) * x, int(nl) * x, int(ns) * x, x, int(bm), int(im), int(dm), int(l2))):
            v[k] += y
    return v
tags = sys.argv[1:-1]; cs = sys.argv[-1].split(',')
print(f'{"":14}' + ''.join(f'{c:>26}' for c in cs))
for t in tags:
    r = f'{t:14}'
    for c in cs:
        if not os.path.exists(f'{S}/cnt/{t}.{c}'):
            r += f'{"-":>26}'; continue
        v = tot(t, c); b = tot(tags[0], c)
        r += f'{v[0]/1e6:9.2f}M {v[0]/b[0]:.4f} m{spmu.cost(v)/spmu.cost(b):.3f}'.rjust(26) if t != tags[0] else f'{v[0]/1e6:9.2f}M b{v[4]/1e3:.0f}K i{v[5]/1e3:.0f}K'.rjust(26)
    print(r)
