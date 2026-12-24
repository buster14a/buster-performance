# stats.py RESULTS: the unchanged relinks (warm-*) and the ordinary links (whole-*) of main's build and this branch's: medians at
# each of four code offsets, averaged; the difference or the ratio, with a 95% interval from resampling the rounds.
import collections, glob, gzip, math, os, random, statistics as st, sys
root = sys.argv[1]; rng = random.Random(6107); P = ('16', '32', '48', '64')
N = {'synth_o': '512 C objects (543 arguments)', 'synthcpp_o': '128 C++ objects', 'hello': 'one small object', 'thin': '512 C objects in a thin archive'}
def table(D, f, boots=2000):
    # D[arm][key] = value: every key has every arm.
    keys = sorted(set.intersection(*(set(v) for v in D.values()))); n = len(keys)
    V = {a: [D[a][k] for k in keys] for a in D}
    med = lambda b, s: st.mean(st.median([V[b + '-' + p][j] for j in s]) for p in P)
    v = sorted(f(med('base', s), med('head', s)) for s in ([rng.randrange(n) for _ in range(n)] for _ in range(boots)))
    s = range(n); return med('base', s), med('head', s), f(med('base', s), med('head', s)), v[int(boots * .025)], v[int(boots * .975)], n
W = collections.defaultdict(lambda: collections.defaultdict(dict))
for d in sorted(glob.glob(root + '/warm-*')):
    for x in sorted(glob.glob(d + '/*.tsv*')):
        i, r = os.path.basename(x).split('.')[0].rsplit('-', 1)
        for l in (gzip.open(x, 'rt') if x.endswith('.gz') else open(x)):
            a, m, k, us = l.split('\t'); W[i, m][a][d, r, int(k)] = float(us)
print('| Unchanged relink | Timed | main, us | here, us | here - main, us, 95% | rounds |\n| --- | --- | ---: | ---: | ---: | ---: |')
for i in N:
    for m, t in (('daemon', "the daemon's answer"), ('client', 'the client, start to exit')):
        if (i, m) in W: b, h, d, lo, hi, n = table(W[i, m], lambda b, h: h - b, 400); print('| %s | %s | %.1f | %.1f | %+.1f [%+.1f, %+.1f] | %d |' % (N[i], t, b, h, d, lo, hi, n))
B = collections.defaultdict(lambda: collections.defaultdict(dict))
for d in sorted(glob.glob(root + '/whole-*')):
    for x in sorted(glob.glob(d + '/*.raw.tsv.gz')):
        i, l = os.path.basename(x).split('.')[0].rsplit('-', 1)
        for y in gzip.open(x, 'rt'):
            a, r, k, v = y.rstrip('\n').split('\t')
            if k == 'wall': B[i, l][a][d, int(r)] = float(v)
print('\n| Ordinary link | Lanes | main, ms | here, ms | here / main - 1, 95% | rounds |\n| --- | --- | ---: | ---: | ---: | ---: |')
for i in N:
    for l in ('one', 'default'):
        if (i, l) in B: b, h, d, lo, hi, n = table(B[i, l], lambda b, h: 100 * (h / b - 1)); print('| %s | %s | %.3f | %.3f | %+.2f%% [%+.2f, %+.2f] | %d |' % (N[i], l, b, h, d, lo, hi, n))
