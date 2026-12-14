# tgate_table.py DIR A B: tables of tgate.sh's lines. For each bin of functions, the tables' checks' TSC ticks a
# function by compiler A, and B's over A's as the median of the rounds' ratios of the bin's sums (and the lowest and
# highest round), for the tables' checks and for the whole vector path; then the functions each compiler's vector
# path took.
import sys, glob, os, statistics
d, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
SIZES = [(0, 3), (4, 7), (8, 15), (16, 31), (32, 63), (64, 127), (128, 1 << 30)]
PARAMS = [(0, 0), (1, 1), (2, 2), (3, 4), (5, 8), (9, 1 << 30)]
def bin_of(v, bins):
    for k, (lo, hi) in enumerate(bins):
        if lo <= v <= hi:
            return k
rounds = {}
taken = {}
for path in sorted(glob.glob(os.path.join(d, '*-*-*-*.txt'))):
    name = os.path.basename(path)[:-4]
    if name in ('status', 'stderr'):
        continue
    parts = name.split('-')
    rnd = int(parts[-1]); who = parts[-2]; inp = parts[-3]; route = '-'.join(parts[:-3])
    for line in open(path):
        f = line.split()
        if len(f) != 10 or f[0] != 'G':
            continue
        count, locals_, params, calls, args, plain, tables, whole, accepted = map(int, f[1:])
        size = locals_ + calls + args
        keys = [('all', 'all', plain, bin_of(size, SIZES)), (route, inp, plain, bin_of(size, SIZES)), ('all', 'all', plain, 'all'), (route, inp, plain, 'all'),
                ('all', 'params', plain, bin_of(params, PARAMS))]
        for key in keys:
            r = rounds.setdefault(key, {}).setdefault(rnd, {}).setdefault(who, [0, 0, 0])
            r[0] += 1; r[1] += tables; r[2] += whole
        t = taken.setdefault((route, inp, who), {}).setdefault(rnd, [0, 0])
        t[0] += 1; t[1] += accepted
def label(bins, k):
    if k == 'all':
        return 'all'
    lo, hi = bins[k]
    return str(lo) if lo == hi else ('%d and more' % lo if hi >= 1 << 30 else '%d to %d' % (lo, hi))
def table(title, select, bins):
    print('### ' + title + '\n')
    print('| tables | %s | functions | %s tables ticks/function | tables, %s / %s | rounds | whole path, %s / %s | rounds |' % (bins[1], a, b, a, b, a))
    print('|---|---|---:|---:|---:|---|---:|---|')
    for plain in (1, 0):
        for k in list(range(len(bins[0]))) + ['all']:
            key = select + (plain, k)
            if key not in rounds:
                continue
            rs = rounds[key]
            tr = []; wr = []; base = []; n = 0
            for rnd in sorted(rs):
                if a in rs[rnd] and b in rs[rnd]:
                    A = rs[rnd][a]; B = rs[rnd][b]
                    n = A[0]
                    if A[1] and A[2]:
                        tr.append(B[1] / A[1]); wr.append(B[2] / A[2]); base.append(A[1] / A[0])
            if tr:
                print('| %s | %s | %d | %.1f | **%.3f** | %.3f to %.3f | %.3f | %.3f to %.3f |' % ('plain' if plain else 'not plain', label(bins[0], k), n, statistics.median(base), statistics.median(tr), min(tr), max(tr), statistics.median(wr), min(wr), max(wr)))
    print()
table('All compiles, by the tables\' items (locals, calls and arguments)', ('all', 'all'), (SIZES, 'items'))
table('All compiles, by parameters', ('all', 'params'), (PARAMS, 'parameters'))
for route in ('tier1', 'no-tape'):
    for inp in ('sqlite', 'lua', 'musl'):
        table('%s, %s' % (route, inp), (route, inp), (SIZES, 'items'))
print('### Functions the vector path took\n')
print('| route | input | compiler | validated | taken (each round) |')
print('|---|---|---|---:|---|')
for key in sorted(taken):
    ts = taken[key]
    print('| %s | %s | %s | %d | %s |' % (key[0], key[1], key[2], ts[min(ts)][0], ', '.join(sorted(set(str(v[1]) for v in ts.values())))))
