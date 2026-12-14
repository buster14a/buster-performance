# versus.py DIR A B: per target, kernel and trip count (n <= 17), the median over rounds of A's time over B's in the same
# round, min..max over the entry residues; prints the cases where A is >= 3% slower at every residue, or faster.
import sys, statistics
from pathlib import Path
from collections import defaultdict
root, a, b = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
for arch in ['znver5', 'x86-64']:
    r = defaultdict(list)
    for f in sorted(root.glob(f'{arch}-*.txt')):
        pad = int(f.stem.split('-')[-1]); rows = defaultdict(dict)
        for line in f.read_text().splitlines():
            v, rd, k, n, reps, el, dg = line.split()
            rows[(rd, k, int(n))][v] = float(el) / int(reps)
        for (rd, k, n), d in rows.items():
            if a in d and b in d: r[(k, n, pad)].append(d[a] / d[b])
    cells = defaultdict(list)
    for (k, n, pad), v in r.items(): cells[(k, n)].append(statistics.median(v))
    slower = [(k, n, min(v), max(v)) for (k, n), v in sorted(cells.items()) if n <= 17 and min(v) >= 1.03]
    faster = [(k, n, min(v), max(v)) for (k, n), v in sorted(cells.items()) if n <= 17 and max(v) <= 0.97]
    print(f'== {arch}: {a}/{b}, n <= 17: {len(slower)} cases >= 1.03 at every residue, {len(faster)} <= 0.97 at every residue')
    for k, n, lo, hi in slower: print(f'  slower {k:14s} n={n:<3d} {lo:.3f}..{hi:.3f}')
    for k, n, lo, hi in faster: print(f'  faster {k:14s} n={n:<3d} {lo:.3f}..{hi:.3f}')
