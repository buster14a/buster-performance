#!/usr/bin/env python3
# Medians of the 9700X runs: the speedtest1 rounds (round 0 is the warm-up) and each compile's stages.
import glob, os, re, statistics, sys
root = sys.argv[1]
print('## speedtest1, 11 rounds after a warm-up, CPU 2')
for c in ['tape', 'direct', 'tier0', 'tier0-no-inline', 'tier1', 'tier1-no-inline']:
    walls = []; cyc = []; ins = []
    for r in range(1, 12):
        f = f'{root}/quality/{c}.{r}.perf'
        if not os.path.exists(f): continue
        for line in open(f):
            p = line.strip().split(',')
            if len(p) > 2 and p[2] == 'task-clock': walls.append(float(p[0]))
            if len(p) > 2 and p[2] == 'cycles:u': cyc.append(float(p[0]))
            if len(p) > 2 and p[2] == 'instructions:u': ins.append(float(p[0]))
    if walls:
        print(f'{c:18s} rounds {len(walls):2d}  task-clock ms median {statistics.median(walls):8.2f} (min {min(walls):.2f} max {max(walls):.2f})  user cycles {statistics.median(cyc)/1e6:8.1f} M  instructions {statistics.median(ins)/1e6:8.1f} M')
print()
print('## sqlite3.c, stages: medians of 5 --time-stages runs, ms')
groups = {
    'front': ['setup', 'lanes-start', 'preprocess', 'parse', 'type-table', 'check-input', 'check-expressions', 'check-declarations', 'static-data', 'check-program', 'select', 'backend-setup', 'lower'],
}
for c in ['tape', 'direct', 'tier0-1', 'tier0-n', 'tier1-1', 'tier1-n']:
    stages = {}
    order = []
    for i in range(1, 6):
        f = f'{root}/compile/{c}/stages.{i}.txt'
        if not os.path.exists(f): continue
        for line in open(f, errors='replace'):
            p = line.rstrip('\n').split('\t')
            if p[0] == 'time-stage' and len(p) >= 3 and p[1] != 'stage':
                try: v = float(p[2])
                except ValueError: continue
                if p[1] not in stages: stages[p[1]] = []; order.append(p[1])
                stages[p[1]].append(v)
    med = {k: statistics.median(v) for k, v in stages.items()}
    top = [k for k in order if '.' not in k and k != 'total']
    front = sum(med.get(k, 0) for k in groups['front'])
    rest = sum(med[k] for k in top if k not in groups['front'])
    print(f'{c:8s} total {med.get("total", 0):8.2f}  front (setup to lower) {front:8.2f}  the rest {rest:8.2f}')
    print('   ' + '  '.join(f'{k} {med[k]:.2f}' for k in top if med[k] >= 0.5))
