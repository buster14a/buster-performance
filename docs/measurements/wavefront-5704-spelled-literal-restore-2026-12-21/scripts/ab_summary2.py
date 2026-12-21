# ab_summary.py FILE [BASE]: per arm, the median over rounds of each counter, and of user cycles the median, least and most
# of its per-round ratio to BASE's (default: the first arm), the two measured in the same round.
import sys, statistics, collections
rows = collections.defaultdict(dict)
for l in open(sys.argv[1]):
    f = l.split()
    if len(f) == 6: rows[f[1]][int(f[0])] = [float(x) for x in f[2:]]
arms = list(rows); base = sys.argv[2] if len(sys.argv) > 2 else arms[0]
print('%-5s %3s %11s %25s %11s %11s %8s %10s %8s' % ('arm', 'n', 'cycles:u', 'ratio: median [min, max]', 'cycles:k', 'instr:u', 'ratio', 'l2-rd-miss', 'ratio'))
for a in arms:
    rs = sorted(set(rows[a]) & set(rows[base]))
    m = [statistics.median(rows[a][r][c] for r in rs) for c in range(4)]
    b = [statistics.median(rows[base][r][c] for r in rs) for c in range(4)]
    q = [rows[a][r][0] / rows[base][r][0] for r in rs]
    print('%-5s %3d %11.0f   %6.4f [%6.4f, %6.4f] %11.0f %11.0f %8.4f %10.0f %8.4f' % (a, len(rs), m[0], statistics.median(q), min(q), max(q), m[1], m[2], m[2] / b[2], m[3], m[3] / b[3]))
