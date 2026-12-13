#!/usr/bin/env python3
# summary.py: each form's cells against its run's main, the median over the run's rounds of each compiler's least
# ticks a call: a passing batch of 1 to 7 relocations (pattern 10, the batches that pass on main too, from g4 on;
# before, pattern 0 at 1 and 2 relocations, which pass on main), 4,096 of them, the fixture's first batch (8 relocations, two sections of strings), an
# R_X86_64_NONE alone and a refused relocation first.
import glob, statistics
runs = [('g1', 'main', ['vec']), ('g2', 'main', ['vec2']), ('g3', 'main', ['vec3']), ('g4', 'main4', ['vec3b', 'vec4a', 'vec4c']),
        ('g5', 'main4', ['vec5']), ('g8', 'main6', ['vec6', 'bisA', 'bisB', 'bisC']), ('g9', 'main6', ['vec7']), ('g10', 'main6', ['vec8']),
        ('g11', 'main6', ['vec10']), ('g12', 'main6', ['vec11']), ('g13', 'main6', ['vec10', 'vec12'])]
def read(d, v):
    cells = {}
    for path in sorted(glob.glob(f'{d}/{v}-*.txt')):
        for line in open(path):
            f = line.rstrip('\n').split('\t')
            if f[0] == 'gate':
                cells.setdefault((int(f[1]), int(f[2])), []).append(float(f[3]))
    return {k: statistics.median(x) for k, x in cells.items()}
print('| Run | Form | Passing, 1 to 7 | Passing, 4,096 | Two sections of strings, 8 | R_X86_64_NONE alone | Refused first |')
print('| --- | --- | ---: | ---: | ---: | ---: | ---: |')
for d, base, forms in runs:
    a = read(d, base)
    p = 10 if (1, 10) in a else 0
    for v in forms:
        b = read(d, v)
        small = [b[(n, p)] - a[(n, p)] for n in (range(1, 8) if p == 10 else range(1, 3))]
        refused = [b[(n, 6)] / a[(n, 6)] for n in sorted({k[0] for k in a})]
        print(f'| {d} | {v} | {min(small):+.1f} to {max(small):+.1f} ticks | {a[(4096, p)]:.0f} → {b[(4096, p)]:.0f} ({b[(4096, p)] / a[(4096, p)]:.3f}) | '
              f'{a[(8, 0)]:.0f} → {b[(8, 0)]:.0f} | {a[(1, 1)]:.1f} → {b[(1, 1)]:.1f} | {min(refused):.3f} to {max(refused):.3f} |')
