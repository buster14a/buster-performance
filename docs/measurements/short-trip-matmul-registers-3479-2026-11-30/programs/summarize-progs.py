# summarize-progs.py RESULTS_DIR: speedtest1 and Lua's five scripts at znver5, main against the candidate, at 8
# placements. Per workload: user instructions (median), and per placement the median cycles over the rounds;
# cand/main as 100 ln(cand / main) per placement, its mean, range and the placements where cand is slower.
import sys, statistics, math, re
from pathlib import Path
from collections import defaultdict
root = Path(sys.argv[1])
v = defaultdict(list)
for f in root.glob('*.perf'):
    m = re.match(r'(st|lua-\w+)-(main|cand)-(\d+)-(\d+)$', f.stem)
    work, side, pad, rnd = m.group(1), m.group(2), int(m.group(3)), int(m.group(4))
    vals = {}
    for line in f.read_text().splitlines():
        parts = line.split(',')
        if len(parts) > 3 and parts[0].replace('.', '').isdigit():
            vals[parts[2].split(':')[0]] = float(parts[0])
    v[(work, side, pad, 'instructions')].append(vals['instructions'])
    v[(work, side, pad, 'cycles')].append(vals['cycles'])
works = sorted({w for (w, _, _, _) in v})
for w in works:
    pads = sorted({p for (ww, _, p, _) in v if ww == w})
    ins = {s: statistics.median([x for p in pads for x in v[(w, s, p, 'instructions')]]) for s in ['main', 'cand']}
    d = [100 * math.log(statistics.median(v[(w, 'cand', p, 'cycles')]) / statistics.median(v[(w, 'main', p, 'cycles')])) for p in pads]
    cyc = {s: statistics.median([statistics.median(v[(w, s, p, 'cycles')]) for p in pads]) for s in ['main', 'cand']}
    rounds = len(v[(w, 'main', pads[0], 'cycles')])
    print(f'{w:16s} instructions main {ins["main"]/1e6:9.2f} M cand {ins["cand"]/1e6:9.2f} M ({100*(ins["cand"]/ins["main"]-1):+.3f}%)  cycles main {cyc["main"]/1e6:9.2f} M cand {cyc["cand"]/1e6:9.2f} M  100ln(cand/main) mean {statistics.mean(d):+.2f} range {min(d):+.2f}..{max(d):+.2f} slower at {sum(x > 0 for x in d)}/{len(d)} ({rounds} rounds)')
