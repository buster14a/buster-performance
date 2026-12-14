#!/usr/bin/env python3
"""Summarize the upstream fixed list and clocks in a replay-primary.sh results tree."""
import csv
import re
import sys
from pathlib import Path
from statistics import median

root = Path(sys.argv[1])
for candidate in sys.argv[2:]:
    revision, run = candidate.split(':')
    directory = root / revision
    fixed = directory / f'fixed-{run}' / 'runs.tsv'
    if fixed.exists():
        rows = list(csv.DictReader(fixed.open(), delimiter='\t'))
        assert all(r['status'] == '0' for r in rows)
        for label in sorted({r['label'] for r in rows}):
            kept = [r for r in rows if r['label'] == label and r['warmup'] == '0']
            assert len(kept) == 31
            print(candidate, label, 'wall-ms', f"{median(int(r['wall_ns']) for r in kept) / 1e6:.4f}", sep='\t')
    for kind in ('dyn','static'):
        data = []
        for file in (directory / f'clocks-{run}').glob(f'*-ts-hello-{kind}-0.0.err'):
            stages = {v[1]: (float(v[2]), int(v[5]), int(v[6])) for line in file.read_text().splitlines() if (v := line.split('\t'))[0] == 'time-stage' and v[1] in ('runtime','executable','write','emit-setup')}
            assert len(stages) == 4
            stages['link'] = tuple(map(sum,zip(*(stages[x] for x in ('runtime','executable','write')))))
            data.append(stages)
        assert len(data) == 11
        for stage in ('runtime','executable','write','link','emit-setup'):
            print(candidate, kind, stage, *(f'{median(row[stage][col] for row in data):.3f}' for col in range(3)), sep='\t')
    warm = directory / f'warm-{run}' / 'direct.txt'
    if warm.exists():
        for kind, us in re.findall(r'1 worker in 4 units,[^\n]*?linked as a (dynamic PIE|static executable):\n\s*direct path\s+([0-9.]+) us', warm.read_text()):
            print(candidate, kind, 'warm-ms', f'{float(us)/1000:.4f}', sep='\t')
