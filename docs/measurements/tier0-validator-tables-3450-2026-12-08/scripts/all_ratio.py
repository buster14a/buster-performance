# all_ratio.py DIR A B: every function's ticks together (the tables' and the whole vector path's), B's over A's: the
# median of the rounds' ratios of the sums, and the lowest and highest round, over every compile and by route and input.
import sys, glob, os, statistics
d, a, b = sys.argv[1:4]
sums = {}
for path in sorted(glob.glob(os.path.join(d, '*-*-*-*.txt'))):
    parts = os.path.basename(path)[:-4].split('-')
    rnd = int(parts[-1]); who = parts[-2]; inp = parts[-3]; route = '-'.join(parts[:-3])
    for line in open(path):
        f = line.split()
        if len(f) == 10 and f[0] == 'G':
            for key in (('all', 'all'), (route, inp)):
                s = sums.setdefault(key, {}).setdefault(rnd, {}).setdefault(who, [0, 0, 0])
                s[0] += 1; s[1] += int(f[7]); s[2] += int(f[8])
print('| route | input | functions | tables, %s / %s | rounds | whole path, %s / %s | rounds | the tables\' share of %s\'s path |' % (b, a, b, a, a))
print('|---|---|---:|---:|---|---:|---|---:|')
for key in [('all', 'all')] + [(r, i) for r in ('tier1', 'no-tape') for i in ('sqlite', 'lua', 'musl')]:
    rs = sums[key]
    t = [rs[r][b][1] / rs[r][a][1] for r in sorted(rs) if a in rs[r] and b in rs[r]]
    w = [rs[r][b][2] / rs[r][a][2] for r in sorted(rs) if a in rs[r] and b in rs[r]]
    share = [rs[r][a][1] / rs[r][a][2] for r in sorted(rs) if a in rs[r]]
    print('| %s | %s | %d | **%.3f** | %.3f to %.3f | %.3f | %.3f to %.3f | %.3f |' % (key[0], key[1], rs[min(rs)][a][0], statistics.median(t), min(t), max(t), statistics.median(w), min(w), max(w), statistics.median(share)))
