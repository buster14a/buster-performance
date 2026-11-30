# summarize.py RESULTS_DIR: speedtest1 at znver5 with (vec) and without (novec) the loop vectorizer, at 8 placements.
# User instructions (median over rounds, the same at every placement to within a few hundred), and per placement the
# median cycles over the rounds; vec/novec as 100 ln(vec / novec) per placement, its mean, range, and where vec is slower.
import sys, statistics, math
from pathlib import Path
from collections import defaultdict
root = Path(sys.argv[1])
d = defaultdict(lambda: defaultdict(list))
for f in root.glob('st-*.perf'):
    _, side, pad, rnd = f.stem.split('-')
    for line in f.read_text().splitlines():
        p = line.split(',')
        if len(p) > 2 and p[0].strip().isdigit():
            d[(side, int(pad))][p[2].split(':')[0]].append(int(p[0]))
pads = sorted({p for _, p in d})
ins = {s: statistics.median(x for p in pads for x in d[(s, p)]['instructions']) for s in ('vec', 'novec')}
cyc = {s: {p: statistics.median(d[(s, p)]['cycles']) for p in pads} for s in ('vec', 'novec')}
diff = [100 * math.log(cyc['vec'][p] / cyc['novec'][p]) for p in pads]
rounds = len(d[('vec', pads[0])]['cycles'])
print(f'instructions: novec {ins["novec"]/1e6:.2f} M, vec {ins["vec"]/1e6:.2f} M ({100*(ins["vec"]-ins["novec"])/ins["novec"]:+.3f}%, {(ins["vec"]-ins["novec"])/1e6:+.2f} M)')
print(f'cycles: novec {statistics.median(cyc["novec"].values())/1e6:.2f} M, vec {statistics.median(cyc["vec"].values())/1e6:.2f} M; 100 ln(vec/novec) mean {statistics.fmean(diff):+.2f}, range {min(diff):+.2f}..{max(diff):+.2f}, vec slower at {sum(x > 0 for x in diff)}/{len(diff)} ({rounds} rounds)')
for p, x in zip(pads, diff):
    print(f'  placement {p:3d}: {x:+.2f}')
