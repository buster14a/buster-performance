# Summarize the matched-entry short-call runs (#3479): per target, variant, kernel and trip count, the median over
# rounds of the variant's time over the scalar control's in the same round, at each entry residue; then the geometric
# mean over the 19 loops clang vectorizes. Usage: python3 summarize.py RESULTS_DIR [VARIANT...]
import sys, statistics, math
from pathlib import Path
from collections import defaultdict
root = Path(sys.argv[1])
controls = {'dot_f32', 'prefix_sum_i32', 'histogram_u8', 'find_u8', 'crc32_table', 'fnv1a'}
for arch in ['znver5', 'x86-64']:
    files = sorted(root.glob(f'{arch}-*.txt'))
    if not files:
        continue
    # data[pad][(variant, round, kernel, n)] = seconds per rep
    ratios = defaultdict(list)
    variants = []
    kernels = []
    ns = []
    digests = {}
    for f in files:
        pad = int(f.stem.split('-')[-1])
        rows = defaultdict(dict)
        for line in f.read_text().splitlines():
            v, r, k, n, reps, el, dg = line.split()
            n = int(n)
            rows[(r, k, n)][v] = float(el) / int(reps)
            key = (k, n)
            assert digests.setdefault(key, dg) == dg, (f, line)
            if v not in variants: variants.append(v)
            if k not in kernels: kernels.append(k)
            if n not in ns: ns.append(n)
        for (r, k, n), d in rows.items():
            for v, t in d.items():
                ratios[(pad, v, k, n)].append(t / d['scalar'])
    pads = sorted({p for p, _, _, _ in ratios})
    show = sys.argv[2:] or [v for v in variants if v != 'scalar']
    ns = sorted(ns)
    print(f'== {arch}: geometric mean over the 19 vectorized loops of the median paired ratio to scalar, min..max over pads {pads}')
    print('%-8s' % 'n' + ''.join('%16s' % v for v in show))
    for n in ns:
        cells = []
        for v in show:
            g = []
            for p in pads:
                vals = [statistics.median(ratios[(p, v, k, n)]) for k in kernels if k not in controls and (p, v, k, n) in ratios]
                if vals:
                    g.append(math.exp(sum(math.log(x) for x in vals) / len(vals)))
            cells.append('%.3f..%.3f' % (min(g), max(g)) if g else '-')
        print('%-8d' % n + ''.join('%16s' % c for c in cells))
    print(f'-- {arch}: per kernel, n <= 17, where some variant is >= 3% slower than scalar at every pad (min over pads shown)')
    for k in kernels:
        for n in ns:
            if n > 17: continue
            row = []
            flag = False
            for v in show:
                vals = [statistics.median(ratios[(p, v, k, n)]) for p in pads if (p, v, k, n) in ratios]
                if not vals:
                    row.append('-'); continue
                lo, hi = min(vals), max(vals)
                flag |= lo >= 1.03
                row.append('%.2f..%.2f' % (lo, hi))
            if flag:
                print('%-16s n=%-3d' % (k, n) + ''.join('%14s' % c for c in row))
