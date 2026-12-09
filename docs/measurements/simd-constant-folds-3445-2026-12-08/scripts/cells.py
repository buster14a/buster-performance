#!/usr/bin/env python3
# cells.py DIR NAME...: per cell, the lowest ticks a fold over the rounds for main (m), its second copy (aa) and each
# NAME; prints the cells where NAME / m is highest, and counts by family.
import sys, glob, collections, re
d = sys.argv[1]; names = sys.argv[2:]
def load(n):
    best = {}; folded = {}
    for p in sorted(glob.glob('%s/%s-*.txt' % (d, n))):
        for l in open(p):
            f = l.split()
            if len(f) == 3:
                v = float(f[1]); best[f[0]] = min(best.get(f[0], v), v); folded[f[0]] = int(f[2])
    return best, folded
m, mf = load('m'); aa, _ = load('aa')
print('cells: %d; A/A (aa / m): lowest %.3f, highest %.3f' % (len(m), min(aa[k] / m[k] for k in m), max(aa[k] / m[k] for k in m)))
for n in names:
    h, hf = load(n)
    bad = [k for k in m if hf[k] != mf[k]]
    print('%s: cells whose fold count differs from main: %d %s' % (n, len(bad), bad[:5]))
    r = sorted(((h[k] / m[k], k) for k in m), reverse=True)
    print('%s / m: lowest %.3f, highest %.3f; cells above 1.000: %d' % (n, r[-1][0], r[0][0], sum(1 for x in r if x[0] > 1.0)))
    for q, k in r[:25]: print('  %.3f %-28s m %8.2f  %s %8.2f  aa %8.2f' % (q, k, m[k], n, h[k], aa[k]))
    fam = collections.defaultdict(list)
    for q, k in r: fam[re.sub(r'-(eq|ne|lt|le|gt|ge|ult|ule|ugt|uge)', '', k.rsplit('-', 1)[0])].append((q, m[k], h[k]))
    print('  family: cells, lowest ratio, highest ratio, main ticks range, %s ticks range' % n)
    for f in sorted(fam): 
        v = fam[f]; print('  %-22s %3d  %.3f  %.3f  %8.2f-%8.2f  %6.2f-%6.2f' % (f, len(v), min(x[0] for x in v), max(x[0] for x in v), min(x[1] for x in v), max(x[1] for x in v), min(x[2] for x in v), max(x[2] for x in v)))
