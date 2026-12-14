#!/usr/bin/env python3
# #3826: the compiles' perf counts (results/WHAT-WHO-ROUND-K.perf): per input and build, the median instructions and
# cycles, and cand / base.
import sys, glob, os, re, statistics as st, collections
d = sys.argv[1] if len(sys.argv) > 1 else 'results'
v = collections.defaultdict(list)
for path in glob.glob(os.path.join(d, '*.perf')):
    what, who = re.match(r'(\w+)-(\w+)-\d+-\d+\.perf$', os.path.basename(path)).groups()
    c = {}
    for line in open(path):
        f = line.strip().split(',')
        if len(f) > 2 and f[0].replace('.', '').isdigit():
            c[f[2].split(':')[0]] = float(f[0])
    v[(what, who)].append((c['instructions'], c['cycles']))
for what in ['main', 'sqlite']:
    b = v[(what, 'base')]; c = v[(what, 'cand')]
    bi, ci = st.median(x for x, _ in b), st.median(x for x, _ in c)
    bc, cc = st.median(y for _, y in b), st.median(y for _, y in c)
    print(f'{what}: runs {len(b)}/{len(c)}; instructions {bi / 1e6:.2f} M -> {ci / 1e6:.2f} M ({100 * (ci / bi - 1):+.3f}%); cycles {bc / 1e6:.2f} M -> {cc / 1e6:.2f} M ({100 * (cc / bc - 1):+.3f}%); cycles range base {min(y for _, y in b) / 1e6:.2f}..{max(y for _, y in b) / 1e6:.2f}, cand {min(y for _, y in c) / 1e6:.2f}..{max(y for _, y in c) / 1e6:.2f}')
