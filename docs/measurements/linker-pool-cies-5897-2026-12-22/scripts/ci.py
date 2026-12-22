# ci.py RESULTS: for each input and lane count, medians and 95% intervals (bootstrap over rounds; within a round every
# configuration ran once, in a new order, and the output files were dealt out by that order), from the holds `dealt*` and, for pooled links on one lane, `more*`. The
# default links' ratio is head's median over base's at each of the four offsets, averaged in the logarithm; the pooled
# links' cost is over head's default links at the same offset. (The earlier holds waited on the link's own CPU, `final`
# and before, and gave each configuration one output file for the whole hold.)
import sys, os, collections, random, math, statistics as st
root = sys.argv[1]; random.seed(5897); P = ('16', '32', '48', '64')
data = collections.defaultdict(lambda: collections.defaultdict(dict))
for d in sorted(os.listdir(root)):
    inp, hold = d.rsplit('-', 1)
    for lanes in ('1t', 'mt'):
        f = os.path.join(root, d, lanes + '.raw.tsv')
        if hold.startswith(('dealt', 'more')) and os.path.exists(f):
            for l in open(f):
                c, r, k, v = l.rstrip('\n').split('\t')
                if k == 'wall': data[inp, lanes][c][hold, int(r)] = float(v)
def boot(f, n, times=4000):
    v = sorted(f([random.randrange(n) for _ in range(n)]) for _ in range(times)); return v[int(times * .025)], v[int(times * .975)]
def table(c, names):
    keys = sorted(set.intersection(*(set(c[x]) for x in names))); return {x: [c[x][k] for k in keys] for x in names}, len(keys)
print('input lanes | default: rounds base head ratio [95%] (each offset) | pooled over default: rounds ms [95%]')
for (inp, lanes), c in sorted(data.items()):
    med = lambda A, x, s: st.median([A[x][i] for i in s])
    D, n = table(c, [a + '-' + p for a in ('base', 'head') for p in P])
    ratio = lambda s: math.exp(sum(math.log(med(D, 'head-' + p, s) / med(D, 'base-' + p, s)) for p in P) / len(P))
    lo, hi = boot(ratio, n); al = range(n)
    each = ' '.join('%+.1f' % (100 * (med(D, 'head-' + p, al) / med(D, 'base-' + p, al) - 1)) for p in P)
    b = st.mean(med(D, 'base-' + p, al) for p in P); h = st.mean(med(D, 'head-' + p, al) for p in P); left = ''
    if 'pool-16' in c:
        F, m = table(c, [a + '-' + p for a in ('head', 'pool') for p in P]); every = range(m)
        cost = lambda s: sum(med(F, 'pool-' + p, s) - med(F, 'head-' + p, s) for p in P) / len(P)
        clo, chi = boot(cost, m); left = ' | %3d %+.3f [%+.3f, %+.3f]' % (m, cost(every), clo, chi)
    print('%-11s %s | %4d %7.2f %7.2f %+.2f%% [%+.2f, %+.2f] (%s)%s' % (inp, lanes, n, b, h, 100 * (ratio(al) - 1), 100 * (lo - 1), 100 * (hi - 1), each, left))
