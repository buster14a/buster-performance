# perk.py DIR KERNEL...: per kernel, trip count and pad, the median ratio to scalar of each variant, plus scalar ns/call
import sys, statistics
from pathlib import Path
from collections import defaultdict
root = Path(sys.argv[1]); ks = sys.argv[2:]
for arch in ['znver5', 'x86-64']:
    r = defaultdict(list); t = defaultdict(list)
    for f in sorted(root.glob(f'{arch}-*.txt')):
        pad = int(f.stem.split('-')[-1]); rows = defaultdict(dict)
        for line in f.read_text().splitlines():
            v, rd, k, n, reps, el, dg = line.split()
            if k in ks: rows[(rd, k, int(n))][v] = float(el) / int(reps)
        for (rd, k, n), d in rows.items():
            for v, x in d.items():
                r[(k, n, pad, v)].append(x / d['scalar']); t[(k, n, pad, v)].append(x * 1e9)
    vs = sorted({v for (_, _, _, v) in r if v != 'scalar'})
    for k in ks:
        for n in sorted({n for (kk, n, _, _) in r if kk == k}):
            if n > 17: continue
            pads = sorted({p for (kk, nn, p, _) in r if kk == k and nn == n})
            cells = ' | '.join(f'{p}: ' + ' '.join(f'{v}={statistics.median(r[(k,n,p,v)]):.2f}' for v in vs) + f' s={statistics.median(t[(k,n,p,"scalar")]):.2f}ns' for p in pads)
            print(f'{arch} {k:12s} n={n:<3d} {cells}')
