#!/usr/bin/env python3
"""Cold and warm side by side, all cycles a compile (buster#5673).
usage: floor_all.py FLOORS_COLD.tsv FLOORS_WARM.tsv WARM_ROWS.tsv OUT.tsv"""
import sys, csv
cold_p, warm_p, rows_p, out = sys.argv[1:5]
COPY = 0.48   # a copy into a kept mapping against write() over the file (prices.tsv, 4 MiB)
cold = {}
for r in csv.DictReader(open(cold_p), delimiter='\t'):
    if r['outputs'] == 'over' and r['row'] == 'all cycles':
        cold[r['corpus']] = (float(r['today']), float(r['floor_a']), float(r['floor_b']))
warm = {r['corpus']: r for r in csv.DictReader(open(warm_p), delimiter='\t')}
rows = list(csv.reader(open(rows_p), delimiter='\t'))
write = dict(zip(rows[0][1:], map(float, rows[1][1:])))
assert rows[1][0].startswith('write')
f = open(out, 'w')
f.write('corpus\tcold_today\tcold_floor_a\tcold_floor_b\twarm_today\twarm_floor_source_changed\twarm_floor_header_changed\twarm_floor_no_copy\n')
print('| M cycles a compile | cold today | cold floor A | cold floor B | warm today | warm floor, source changed | warm floor, a header changed | warm floor, object built in the mapping |')
print('|---|---:|---:|---:|---:|---:|---:|---:|')
for c, w in warm.items():
    u, k = float(w['user_today']), float(w['kernel_today'])
    wr = write.get(c, 0.0)
    copy = COPY * wr
    v = (cold[c][0], cold[c][1], cold[c][2], u + k, u + float(w['floor_source_changed']) + copy, u + float(w['floor_header_changed']) + copy, u + float(w['floor_header_changed']))
    f.write(c + '\t' + '\t'.join(f'{x:.0f}' for x in v) + '\n')
    print(f'| {c} | ' + ' | '.join(f'{x / 1e6:.3f}' for x in v) + ' |')
