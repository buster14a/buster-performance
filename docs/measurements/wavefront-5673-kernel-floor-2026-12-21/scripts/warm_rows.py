#!/usr/bin/env python3
"""What a warm compile's kernel cycles are spent on (buster#5673). The whole-core profile of buster-wf --bench-warm N
holds the process's start, one warm-up compile and N timed ones, so a row that recurs in every compile is its sampled
cycles over N + 1 compiles; the total is the counters' (21 compiles - 1 compile) / 20.
A source of 64 KiB or more is mapped again in every compile (CORPUS:N:m); elsewhere the mmap and file-fault samples are the
first compile's big headers and are left out.
usage: warm_rows.py RES WARM.tsv OUT.tsv CORPUS:N[:m]..."""
import sys, csv
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import cw_sum
res, warm_p, out = sys.argv[1:4]
warm = {r['corpus']: r for r in csv.DictReader(open(warm_p), delimiter='\t')}
PERIOD = 100003
ROWS = [
    ('write of the object over the old one', lambda k: k.startswith('sys write')),
    ('source of 64 KiB or more mapped again: mmap', lambda k: k.startswith('sys mmap')),
    ('source mapped again: its pages faulted in', lambda k: 'file pages' in k or 'fault: entry' in k),
    ('2 MiB page faulted by the first read of the source, then discarded', lambda k: k.startswith('sys read') and 'anon-huge' in k),
    ('faccessat', lambda k: 'access' in k),
]
cols = {}
for spec in sys.argv[4:]:
    c, n, *m = spec.split(':'); n = int(n); mapped = bool(m)
    cats, _, _, _ = cw_sum.load(f'{res}/{c}/cw_buckets_warm.tsv')
    w = warm[c]
    total = float(w['core_kernel'])
    d = {}
    for name, pred in ROWS:
        d[name] = sum(v for k, v in cats.items() if pred(k)) * PERIOD / (n + 1) if mapped or 'source' not in name else 0.0
    d['everything else (source open, read, close; output open, fstat, close; ticks)'] = total - sum(d.values())
    d['kernel, all (counted)'] = total
    cols[c] = d
names = list(next(iter(cols.values())).keys())
with open(out, 'w') as f:
    f.write('row\t' + '\t'.join(cols) + '\n')
    for nme in names: f.write(nme + '\t' + '\t'.join(f'{cols[c][nme]:.0f}' for c in cols) + '\n')
print('| kernel K cycles a warm compile | ' + ' | '.join(cols) + ' |'); print('|---|' + '---:|' * len(cols))
for nme in names: print(f'| {nme} | ' + ' | '.join(f'{cols[c][nme] / 1e3:,.0f}' for c in cols) + ' |')
