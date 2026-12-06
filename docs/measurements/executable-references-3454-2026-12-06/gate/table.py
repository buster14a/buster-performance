#!/usr/bin/env python3
# table.py DIR BASE HEAD: gate.sh's runs: each link's symbols phase and whole write (in place), microseconds, the
# median and range of the rounds by both compilers, and head over base. A shared library's write is a new file.
import re, statistics, sys, glob
d, base, head = sys.argv[1], sys.argv[2], sys.argv[3]
def read(v, mode):
    out = {}
    for path in sorted(glob.glob(f'{d}/{mode}-{v}-*.txt')):
        workers = None
        for line in open(path):
            m = re.match(r'(\d+) workers', line)
            if m:
                workers = int(m.group(1)); probe = line.split(':')[0]
                key = probe
                continue
            m = re.match(r'\s+(?:in place|new file)\s+([\d.]+) us .*symbols ([\d.]+)', line)
            if m and workers is not None:
                e = out.setdefault(key, {'total': [], 'symbols': []})
                e['total'].append(float(m.group(1))); e['symbols'].append(float(m.group(2)))
                workers = None
    return out
def cell(xs):
    return f'{statistics.median(xs):.1f} ({min(xs):.1f}-{max(xs):.1f})'
print(f'| Link | symbols, {base} | symbols, {head} | Ratio | whole write, {base} | whole write, {head} | Ratio |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: |')
ratios = []
for mode in ('dynamic', 'static', 'static-pie', 'shared'):
    b, h = read(base, mode), read(head, mode)
    for key in b:
        sb, sh = statistics.median(b[key]['symbols']), statistics.median(h[key]['symbols'])
        tb, th = statistics.median(b[key]['total']), statistics.median(h[key]['total'])
        name = re.sub(r' workers', '', key)
        print(f"| {mode}: {name[:70]} | {cell(b[key]['symbols'])} | {cell(h[key]['symbols'])} | {sh / sb:.3f} | {cell(b[key]['total'])} | {cell(h[key]['total'])} | {th / tb:.3f} |")
        ratios.append((sh / sb, mode, name[:40]))
ratios.sort()
print()
print(f'Symbols phase: {ratios[0][0]:.3f} to {ratios[-1][0]:.3f}; {sum(1 for r in ratios if r[0] > 1.0)} of {len(ratios)} above 1.')
