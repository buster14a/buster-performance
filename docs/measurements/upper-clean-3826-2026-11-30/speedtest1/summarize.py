#!/usr/bin/env python3
# #3826: speedtest1's perf counts by build (results/st-BUILD-PAD-ROUND.perf): instructions (median over placements and
# rounds) and cycles (each placement's median over rounds, then the median over placements); 100 ln(a / b) of cycles
# per placement for each pair compared. Usage: summarize.py [results]
import sys, glob, os, re, math, statistics as st, collections
d = sys.argv[1] if len(sys.argv) > 1 else 'results'
counts = collections.defaultdict(lambda: collections.defaultdict(list))
for path in glob.glob(os.path.join(d, 'st-*.perf')):
    m = re.match(r'st-(\w+-\w+)-(\d+)-(\d+)\.perf$', os.path.basename(path))
    build, pad = m.group(1), int(m.group(2))
    values = {}
    for line in open(path):
        f = line.strip().split(',')
        if len(f) > 2 and f[0].replace('.', '').isdigit():
            values[f[2].split(':')[0]] = float(f[0])
    if 'instructions' in values and 'cycles' in values:
        counts[build][pad].append((values['instructions'], values['cycles']))
builds = ['base-novec', 'base-vec', 'cand-novec', 'cand-vec']
print('build        instructions (M)   cycles (M, median of placements)   rounds')
for b in builds:
    ins = [i for pad in counts[b] for i, _ in counts[b][pad]]
    cyc = [st.median(c for _, c in counts[b][pad]) for pad in sorted(counts[b])]
    print(f'{b:12} {st.median(ins) / 1e6:14.2f}   {st.median(cyc) / 1e6:14.2f}   {min(len(v) for v in counts[b].values())}')
def compare(a, b):
    ia = st.median(i for pad in counts[a] for i, _ in counts[a][pad])
    ib = st.median(i for pad in counts[b] for i, _ in counts[b][pad])
    ratios = [100 * math.log(st.median(c for _, c in counts[a][pad]) / st.median(c for _, c in counts[b][pad])) for pad in sorted(counts[a])]
    print(f'{a} / {b}: instructions {ia / 1e6 - ib / 1e6:+.2f} M ({100 * (ia / ib - 1):+.3f}%), 100 ln cycles mean {st.mean(ratios):+.2f} range {min(ratios):+.2f}..{max(ratios):+.2f}, {a} slower at {sum(r > 0 for r in ratios)} of {len(ratios)}')
for a, b in [('base-vec', 'base-novec'), ('cand-vec', 'cand-novec'), ('cand-vec', 'base-vec'), ('cand-novec', 'base-novec')]:
    compare(a, b)
