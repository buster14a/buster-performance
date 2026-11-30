# sum-probe.py DIR: per kernel, n, pad: per variant median cycles/call and counters per call, relative to scalar
import sys, re, statistics
from pathlib import Path
from collections import defaultdict
names = ['scalar', 'main', 'nl', 'nopush', 'candR']
v = defaultdict(list)
for f in Path(sys.argv[1]).glob('*.perf'):
    m = re.match(r'(\w+?)-(\d+)-(\d)-(\d+)-(\d+)$', f.stem)
    k, n, var, pad, rnd = m.group(1), int(m.group(2)), int(m.group(3)), int(m.group(4)), int(m.group(5))
    vals = {}
    for line in f.read_text().splitlines():
        p = line.split(',')
        if len(p) > 3 and p[0].replace('.', '').isdigit(): vals[p[2].split(':')[0]] = float(p[0])
    v[(k, n, pad, var)].append(vals)
reps = lambda k: 200000 if k == 'matmul_f32' else 20000000
for (k, n) in sorted({(k, n) for (k, n, _, _) in v}):
    print(f'== {k} n={n}: cycles/call (ratio to scalar)   [instr, misp, fe-slots, be-slots per call]')
    for pad in sorted({p for (kk, nn, p, _) in v if kk == k and nn == n}):
        row = []
        base = None
        for var in range(5):
            xs = v.get((k, n, pad, var))
            if not xs: row.append('-'); continue
            c = statistics.median(x['cycles'] for x in xs) / reps(k)
            ins = statistics.median(x['instructions'] for x in xs) / reps(k)
            mis = statistics.median(x['ex_ret_brn_misp'] for x in xs) / reps(k)
            fe = statistics.median(x['de_no_dispatch_per_slot.no_ops_from_frontend'] for x in xs) / reps(k)
            be = statistics.median(x['de_no_dispatch_per_slot.backend_stalls'] for x in xs) / reps(k)
            base = c if var == 0 else base
            row.append(f'{names[var]} {c:.2f} ({c/base:.3f}) [{ins:.0f} {mis:.3f} {fe:.1f} {be:.1f}]')
        print(f'  pad {pad:2d}: ' + ' | '.join(row))
