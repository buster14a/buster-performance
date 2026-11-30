# summarize-full.py RESULTS_DIR: the 8 KB harness at four placements. Per target and placement, the geometric mean over
# the 19 loops clang vectorizes of each side's median time per element over the rounds, over clang's; then the same
# with each kernel's time its median over the placements. Every side's digests must match clang's.
import sys, statistics, math
from pathlib import Path
from collections import defaultdict
controls = {'dot_f32', 'prefix_sum_i32', 'histogram_u8', 'find_u8', 'crc32_table', 'fnv1a'}
root = Path(sys.argv[1])
t = defaultdict(list); digests = {}
for f in root.glob('*.txt'):
    parts = f.stem.split('-')
    side, arch, pad = parts[0], '-'.join(parts[1:-2]), parts[-2]
    for line in f.read_text().splitlines():
        k, elements, reps, seconds, per, h = line.split()
        t[(arch, int(pad), side, k)].append(float(per))
        assert digests.setdefault((arch, k), h) == h, (f, line)
gm = lambda xs: math.exp(sum(math.log(x) for x in xs) / len(xs))
for arch in ['znver5', 'x86-64']:
    pads = sorted({p for (a, p, _, _) in t if a == arch})
    kernels = sorted({k for (a, _, _, k) in t if a == arch and k not in controls})
    print(f'== {arch}: {len(kernels)} loops; geometric mean of side / clang (and cand / main) per placement')
    med = {key: statistics.median(v) for key, v in t.items()}
    for p in pads:
        row = {s: gm([med[(arch, p, s, k)] / med[(arch, p, 'clang', k)] for k in kernels]) for s in ['main', 'cand']}
        cm = gm([med[(arch, p, 'cand', k)] / med[(arch, p, 'main', k)] for k in kernels])
        print(f'  placement {p:2d}: main/clang {row["main"]:.4f}  cand/clang {row["cand"]:.4f}  cand/main {cm:.4f}')
    over = {s: {k: statistics.median([med[(arch, p, s, k)] for p in pads]) for k in kernels} for s in ['main', 'cand', 'clang']}
    print(f'  median over placements: main/clang {gm([over["main"][k] / over["clang"][k] for k in kernels]):.4f}  cand/clang {gm([over["cand"][k] / over["clang"][k] for k in kernels]):.4f}  cand/main {gm([over["cand"][k] / over["main"][k] for k in kernels]):.4f}')
    for k in kernels:
        r = over['cand'][k] / over['main'][k]
        if abs(r - 1) > 0.03: print(f'    {k:14s} cand/main {r:.3f} (' + ' '.join(f'{med[(arch, p, "cand", k)] / med[(arch, p, "main", k)]:.3f}' for p in pads) + ')')
