#!/usr/bin/env python3
# summarize.py RESULTS [ROUNDS]: the medians of each program's commands over rounds 1..ROUNDS (round 0 is the
# warm-up), as a table: wall time (runlist's, from spawn to wait, the list's commands summed), task-clock, user
# cycles, user instructions and kernel cycles (perf stat's, of the list's processes), and the failed commands.
import os
import statistics
import sys

results = sys.argv[1]
rounds = int(sys.argv[2]) if len(sys.argv) > 2 else 11


def median(values):
    return statistics.median(values) if values else float('nan')


def read_round(directory, config, i):
    wall = None
    failed = None
    with open(os.path.join(directory, '%s.wall.%d' % (config, i))) as f:
        fields = f.read().split()
        wall = int(fields[1])
        failed = int(fields[3])
    events = {}
    with open(os.path.join(directory, '%s.perf.%d' % (config, i))) as f:
        for line in f:
            parts = line.strip().split(',')
            if len(parts) > 2 and parts[0] not in ('', '<not counted>', '<not supported>'):
                try:
                    events[parts[2]] = float(parts[0])
                except ValueError:
                    pass
    return wall, failed, events


print('| program | command | wall ms | task-clock ms | user cycles M | user instructions M | kernel cycles M | failed |')
print('|---|---|---:|---:|---:|---:|---:|---:|')
for program in sorted(os.listdir(os.path.join(results, 'link'))):
    directory = os.path.join(results, 'link', program)
    configs = sorted({name.split('.wall.')[0] for name in os.listdir(directory) if '.wall.' in name},
                     key=lambda c: (c.split('.')[0], int(c.split('.')[1]) if '.' in c else 0))
    for config in configs:
        walls, clocks, user, instructions, kernel, failures = [], [], [], [], [], 0
        for i in range(1, rounds + 1):
            try:
                wall, failed, events = read_round(directory, config, i)
            except (OSError, IndexError, ValueError):
                failures += 1
                continue
            walls.append(wall / 1e6)
            failures += failed
            clocks.append(events.get('task-clock', float('nan')))
            user.append(events.get('cycles:u', float('nan')) / 1e6)
            instructions.append(events.get('instructions:u', float('nan')) / 1e6)
            kernel.append(events.get('cycles:k', float('nan')) / 1e6)
        print('| %s | %s | %.3f | %.3f | %.2f | %.2f | %.2f | %d |' % (program, config, median(walls), median(clocks), median(user), median(instructions),
                                                                 median(kernel), failures))
