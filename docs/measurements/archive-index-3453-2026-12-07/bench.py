#!/usr/bin/env python3
# bench.py DIR VARIANT...: benchmark-import's archive rows, cycles and instructions an index entry, the median and
# range over the rounds by variant, and each variant's median over the first one's.
import glob, re, statistics, sys
d = sys.argv[1]; variants = sys.argv[2:]
def read(v):
    rows = {}
    for path in sorted(glob.glob(f'{d}/{v}-*.txt')):
        name = None
        for line in open(path):
            m = re.match(r'(\S+\.a): ', line)
            if m: name = m.group(1); continue
            m = re.match(r'  (vector|exact)\s.*?([\d.]+) cycles/entry\s+([\d.]+) instructions/entry', line)
            if m and name: rows.setdefault((name, m.group(1)), []).append((float(m.group(2)), float(m.group(3))))
            elif not line.startswith('  '): name = None
    return rows
data = {v: read(v) for v in variants}
print('| Archive | Path | ' + ' | '.join(f'{v}: cycles an entry (range), instructions' for v in variants) + ' |')
print('| --- | --- |' + ' ---: |' * len(variants))
for key in data[variants[0]]:
    cells = []
    base = statistics.median(c for c, _ in data[variants[0]][key])
    for v in variants:
        c = [x for x, _ in data[v][key]]; i = statistics.median(x for _, x in data[v][key])
        m = statistics.median(c)
        cells.append(f'{m:.2f} ({min(c):.2f} to {max(c):.2f}), {i:.2f}' + ('' if v == variants[0] else f' ({m / base:.3f})'))
    print(f'| `{key[0]}` | {key[1]} | ' + ' | '.join(cells) + ' |')
