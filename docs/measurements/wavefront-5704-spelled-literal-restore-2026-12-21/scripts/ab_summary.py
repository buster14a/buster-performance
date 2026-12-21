# ab_summary.py FILE [BASE]: per arm, the median over rounds of each counter and its ratio to BASE's (default: the first arm).
import sys, statistics, collections
rows = collections.defaultdict(list)
for l in open(sys.argv[1]):
    f = l.split()
    if len(f) == 6: rows[f[1]].append([float(x) for x in f[2:]])
arms = list(rows); base = sys.argv[2] if len(sys.argv) > 2 else arms[0]
med = {a: [statistics.median(c) for c in zip(*rows[a])] for a in arms}
spread = {a: [(max(c) - min(c)) / statistics.median(c) for c in zip(*rows[a])] for a in arms}
print('%-8s %3s %12s %7s %7s %12s %7s %12s %7s %10s %7s' % ('arm', 'n', 'cycles:u', 'ratio', 'spread', 'cycles:k', 'ratio', 'instr:u', 'ratio', 'l2-rd-miss', 'ratio'))
for a in sorted(arms):
    m = med[a]; b = med[base]
    print('%-8s %3d %12.0f %7.4f %6.2f%% %12.0f %7.4f %12.0f %7.4f %10.0f %7.4f' % (a, len(rows[a]), m[0], m[0] / b[0], 100 * spread[a][0], m[1], m[1] / b[1], m[2], m[2] / b[2], m[3], m[3] / b[3]))
