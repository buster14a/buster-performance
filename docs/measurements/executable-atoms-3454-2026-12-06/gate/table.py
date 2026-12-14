#!/usr/bin/env python3
# table.py DIR BASE HEAD: gate.sh's runs: each link's count and layout phases and its whole write (in place; a shared
# library's is a new file), microseconds, the median and range of the rounds by both compilers, and head over base.
import re, statistics, sys, glob
d, base, head = sys.argv[1], sys.argv[2], sys.argv[3]
PHASES = ('count', 'layout', 'total')
def read(v, mode):
    out = {}
    for path in sorted(glob.glob(f'{d}/{mode}-{v}-*.txt')):
        key = None
        for line in open(path):
            m = re.match(r'(\d+) workers', line)
            if m:
                key = line.split(':')[0]
                continue
            m = re.match(r'\s+(?:in place|new file)\s+([\d.]+) us .*count ([\d.]+) layout ([\d.]+)', line)
            if m and key is not None:
                e = out.setdefault(key, {p: [] for p in PHASES})
                e['total'].append(float(m.group(1))); e['count'].append(float(m.group(2))); e['layout'].append(float(m.group(3)))
                key = None
    return out
def cell(xs):
    return f'{statistics.median(xs):.1f} ({min(xs):.1f}-{max(xs):.1f})'
print('| Link | ' + ' | '.join(f'{p}, {base} | {p}, {head} | Ratio' for p in PHASES) + ' |')
print('| --- |' + ' ---: | ---: | ---: |' * len(PHASES))
ratios = {p: [] for p in PHASES}
for mode in ('dynamic', 'static', 'static-pie', 'shared'):
    b, h = read(base, mode), read(head, mode)
    for key in b:
        name = re.sub(r' workers', '', key)
        row = f'| {mode}: {name[:70]} |'
        for p in PHASES:
            mb, mh = statistics.median(b[key][p]), statistics.median(h[key][p])
            row += f' {cell(b[key][p])} | {cell(h[key][p])} | {mh / mb:.3f} |'
            ratios[p].append(mh / mb)
        print(row)
print()
for p in PHASES:
    r = sorted(ratios[p])
    print(f'{p}: {r[0]:.3f} to {r[-1]:.3f}; {sum(1 for x in r if x > 1.0)} of {len(r)} above 1.')
