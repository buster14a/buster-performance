# identical.py OBJECTS R1_DIR: the short-call harness's resolution where code doesn't differ. For each target, the kernels
# whose function is byte for byte the same (addresses aside) in all four variants' objects, and for each trip count up
# to 17 and entry residue, the variants' median times over the rounds against the scalar control's: the largest ratio and
# the smallest. Identical code at the same residue modulo 64 differs only in where else it lies (its address past 64 bytes,
# its neighbours), so every spread printed is the harness's own. Usage from the short-trip-matmul-registers record:
#   python3 identical.py OBJECTS ../short-trip-matmul-registers-3479-2026-11-30/results/r1  (r1.tar.xz unpacked)
import re, sys, statistics, subprocess
from pathlib import Path
from collections import defaultdict
objects, root = Path(sys.argv[1]), Path(sys.argv[2])
def functions(path):
    text = subprocess.run(['objdump', '-d', '--no-show-raw-insn', '-M', 'intel', str(path)], capture_output=True, text=True).stdout
    d = {}; name = None
    for line in text.splitlines():
        m = re.match(r'[0-9a-f]+ <(k_\w+)>:', line)
        if m: name = m.group(1); d[name] = []; continue
        if name and line.strip():
            line = re.sub(r'^\s*[0-9a-f]+:\s+', '', line); line = re.sub(r'[0-9a-f]+ <(k_\w+\+0x[0-9a-f]+)>', r'<\1>', line)
            d[name].append(line.strip())
    return d
variants = ['scalar', 'main', 'cand', 'cscalar']
for arch in ['znver5', 'x86-64']:
    code = {v: functions(objects / f'{v}-{arch}.o') for v in variants}
    same = sorted(k[2:] for k in code['scalar'] if all(code[v].get(k) == code['scalar'][k] for v in variants))
    times = defaultdict(list)
    for f in sorted(root.glob(f'{arch}-*.txt')):
        pad = int(f.stem.split('-')[-1])
        for line in f.read_text().splitlines():
            v, rd, k, n, reps, el, dg = line.split()
            times[(k, int(n), pad, v, rd)] = float(el) / int(reps)
    worst = []
    for k in same:
        for n in sorted({n for (kk, n, _, _, _) in times if kk == k and n <= 17}):
            for pad in [0, 16, 32, 48]:
                ratios = {}
                for v in variants[1:]:
                    rs = [times[(k, n, pad, v, rd)] / times[(k, n, pad, 'scalar', rd)] for rd in {r for (kk, nn, p, vv, r) in times if kk == k and nn == n and p == pad and vv == v}]
                    ratios[v] = statistics.median(rs)
                worst.append((max(ratios.values()), min(ratios.values()), k, n, pad, ratios))
    worst.sort(reverse=True)
    print(f'== {arch}: {len(same)} kernels identical in all four variants: {" ".join(same)}')
    above = [w for w in worst if w[0] >= 1.05]
    below = [w for w in worst if w[1] <= 0.95]
    print(f'   cells (kernel, n <= 17, residue): {len(worst)}; a variant >= 1.05 of scalar in {len(above)}, <= 0.95 in {len(below)}')
    for hi, lo, k, n, pad, r in worst[:12]:
        print(f'   {k:14s} n={n:<3d} residue {pad:<2d}  ' + ' '.join(f'{v}={r[v]:.3f}' for v in variants[1:]))
