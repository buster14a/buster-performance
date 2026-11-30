# averaged.py R1_DIR: per target, kernel and trip count up to 17, each variant's geometric mean over the four entry
# residues of its median time over the scalar control's; prints the cells at or past 1.03 for any variant, and counts
# the single-residue cells at or past 1.05 per variant. Usage: python3 averaged.py R1_DIR
import sys, statistics, math
from pathlib import Path
from collections import defaultdict
root = Path(sys.argv[1])
for arch in ['znver5', 'x86-64']:
    r = defaultdict(list)
    for f in sorted(root.glob(f'{arch}-*.txt')):
        pad = int(f.stem.split('-')[-1]); rows = defaultdict(dict)
        for line in f.read_text().splitlines():
            v, rd, k, n, reps, el, dg = line.split(); rows[(rd, k, int(n))][v] = float(el) / int(reps)
        for (rd, k, n), d in rows.items():
            for v in ('main', 'cand', 'cscalar'): r[(k, n, v, pad)].append(d[v] / d['scalar'])
    med = {key: statistics.median(x) for key, x in r.items()}
    cells = sorted({(k, n) for (k, n, v, p) in med if n <= 17})
    single = {v: sum(1 for (k, n, vv, p), x in med.items() if vv == v and n <= 17 and x >= 1.05) for v in ('main', 'cand', 'cscalar')}
    total = sum(1 for (k, n, vv, p) in med if vv == 'cand' and n <= 17)
    print(f'== {arch}: single-residue cells >= 1.05 of scalar, of {total}: ' + ', '.join(f'{v} {c}' for v, c in single.items()))
    flagged = 0
    for k, n in cells:
        g = {v: math.exp(statistics.fmean(math.log(med[(k, n, v, p)]) for p in (0, 16, 32, 48))) for v in ('main', 'cand', 'cscalar')}
        if max(g.values()) >= 1.03:
            flagged += 1
            print(f'   {k:14s} n={n:<3d} over residues: ' + ' '.join(f'{v}={g[v]:.3f}' for v in g))
    print(f'   cells where some variant averages >= 1.03 over residues: {flagged}')
