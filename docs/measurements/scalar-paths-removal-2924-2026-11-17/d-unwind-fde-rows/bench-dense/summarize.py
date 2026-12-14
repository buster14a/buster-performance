#!/usr/bin/env python3
import csv
import statistics
import sys
from collections import defaultdict

curves = defaultdict(list)
for path in sys.argv[1:]:
    with open(path) as stream:
        for row in csv.DictReader(stream):
            cell = tuple(int(row[x]) for x in ('shape', 'output', 'rows'))
            base = float(row['base_ticks'])
            head = float(row['head_ticks'])
            curves[cell].append((float(row['head_over_base']), float(row['control_over_base']), head - base))
assert len(curves) == 912 and all(len(r) == 3 * len(sys.argv[1:]) for r in curves.values())
curves = {cell: tuple(statistics.median(x) for x in zip(*reads)) for cell, reads in curves.items()}
print(f'Paired pass by size: {sum(values[0] <= 1 for values in curves.values())}/{len(curves)}')
for shape in range(4):
    for output in range(2):
        reads = [values for cell, values in curves.items() if cell[:2] == (shape, output)]
        med = statistics.median(values[0] for values in reads)
        n = sum(values[0] <= 1 for values in reads)
        print(f'shape {shape}, emit {output}: {n}/{len(reads)} at parity, median {(med - 1) * 100:+.2f}%')
controls = [values[1] for values in curves.values()]
print(f'Same-binary control range {(min(controls) - 1) * 100:+.2f}% to {(max(controls) - 1) * 100:+.2f}%')
for cell, (ratio, control, delta) in curves.items():
    if ratio > 1:
        print(f'miss {cell}: {(ratio - 1) * 100:+.2f}% ({delta:+.3f} paired TSC ticks), paired control {(control - 1) * 100:+.2f}%')
