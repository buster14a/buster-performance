#!/usr/bin/env python3
# summarize.py RESULTS [ROUNDS]: the medians of each program's commands over rounds 1..ROUNDS (round 0 is the
# warm-up): wall time (runlist's, from spawn to wait), task-clock, user cycles, user instructions and kernel cycles
# (perf stat's, of the command's processes), and the failed commands; then, for each program and lane count, the
# head's wall time over the base's, with the median of the rounds' paired differences.
import os
import statistics
import sys

results = sys.argv[1]
rounds = int(sys.argv[2]) if len(sys.argv) > 2 else 11
ORDER = {'1': 1, '2': 2, '4': 4, '8': 8, 'd': 9, 'base': 10, 'head': 11}


def median(values):
    return statistics.median(values) if values else float('nan')


def read_round(directory, config, i):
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


def key(config):
    a, b = config.split('.')
    return (0 if a in ('base', 'head') else 1, ORDER.get(b, 0), ORDER.get(a, 0))


table = {}
print('| program | command | wall ms | task-clock ms | user cycles M | user instructions M | kernel cycles M | failed |')
print('|---|---|---:|---:|---:|---:|---:|---:|')
for program in sorted(os.listdir(os.path.join(results, 'files'))):
    directory = os.path.join(results, 'files', program)
    configs = sorted({name.split('.wall.')[0] for name in os.listdir(directory) if '.wall.' in name}, key=key)
    for config in configs:
        walls, clocks, user, instructions, kernel, failures = {}, [], [], [], [], 0
        for i in range(1, rounds + 1):
            try:
                wall, failed, events = read_round(directory, config, i)
            except (OSError, IndexError, ValueError):
                failures += 1
                continue
            walls[i] = wall / 1e6
            failures += failed
            clocks.append(events.get('task-clock', float('nan')))
            user.append(events.get('cycles:u', float('nan')) / 1e6)
            instructions.append(events.get('instructions:u', float('nan')) / 1e6)
            kernel.append(events.get('cycles:k', float('nan')) / 1e6)
        table[(program, config)] = (walls, instructions, user)
        print('| %s | %s | %.3f | %.3f | %.2f | %.3f | %.2f | %d |' % (program, config, median(list(walls.values())), median(clocks), median(user),
                                                                 median(instructions), median(kernel), failures))
print()
print('| program | lanes | base ms | head ms | head / base | paired difference ms (median, min, max) | rounds the head won |')
print('|---|---|---:|---:|---:|---|---:|')
for (program, config) in sorted(table, key=lambda k: (k[0], key(k[1]))):
    a, b = config.split('.')
    if a != 'base' or (program, 'head.' + b) not in table:
        continue
    base = table[(program, config)][0]
    head = table[(program, 'head.' + b)][0]
    shared = sorted(set(base) & set(head))
    differences = [head[i] - base[i] for i in shared]
    print('| %s | %s | %.3f | %.3f | %.3f | %+.3f, %+.3f, %+.3f | %d of %d |' % (
        program, 'default' if b == 'd' else b, median(list(base.values())), median(list(head.values())),
        median(list(head.values())) / median(list(base.values())), median(differences), min(differences), max(differences),
        sum(1 for d in differences if d < 0), len(differences)))
for program in sorted({p for (p, c) in table}):
    if (program, 'plain.base') in table:
        base = table[(program, 'plain.base')]
        head = table[(program, 'plain.head')]
        bi, hi = median(base[1]), median(head[1])
        bc, hc = median(base[2]), median(head[2])
        print()
        print('plain -c sqlite3.c: user instructions %.3f M (base) and %.3f M (head), %+.3f M (%+.3f%%); user cycles %.2f M and %.2f M (%+.2f%%)' % (
            bi, hi, hi - bi, 100 * (hi - bi) / bi, bc, hc, 100 * (hc - bc) / bc))
