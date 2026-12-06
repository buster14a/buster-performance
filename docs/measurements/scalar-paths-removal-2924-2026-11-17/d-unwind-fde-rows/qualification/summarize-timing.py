#!/usr/bin/env python3
import re
import statistics
import sys
from collections import defaultdict
from pathlib import Path

run_line = re.compile(
    r'^run (\d+) list 1 (\S+) copy (\d+): ([0-9.]+) ms wall, .*?, '
    r'(\d+) user cycles, (\d+) instructions, status (\d+)$'
)
labels = ('base', 'head', 'base-again', 'head-again')
for path in map(Path, sys.argv[1:]):
    groups = defaultdict(list)
    for line in path.read_text().splitlines():
        match = run_line.match(line)
        if match is None:
            continue
        run, label, copy, wall, cycles, instructions, status = match.groups()
        assert label in labels and status == '0', line
        groups[label].append((int(run), int(copy), float(wall), int(cycles), int(instructions)))
    assert all(len(groups[label]) == 33 for label in labels), (path, {x: len(y) for x, y in groups.items()})
    assert all(len({run[:2] for run in groups[label]}) == 33 for label in labels), path
    print(path)
    for column, metric in enumerate(('Wall (ms)', 'Cycles', 'Instructions'), start=2):
        medians = {label: statistics.median(run[column] for run in groups[label]) for label in labels}
        base = medians['base']
        print(f'  {metric}')
        for label in labels:
            copies = [statistics.median(run[column] for run in groups[label] if run[1] == copy) for copy in (1, 2, 3)]
            value = medians[label]
            print(f'    {label:10s} {value:12.3f} ({(value / base - 1) * 100:+.3f}%); per-copy medians {copies}')
        pool_base = statistics.median(run[column] for label in ('base', 'base-again') for run in groups[label])
        pool_head = statistics.median(run[column] for label in ('head', 'head-again') for run in groups[label])
        print(f'    pooled head vs base {(pool_head / pool_base - 1) * 100:+.3f}%')
        print(f'    same-head control {(medians["head-again"] / medians["head"] - 1) * 100:+.3f}%')
