#!/usr/bin/env python3
# benchmark-import's rows that read archives at four placements of import_benchmark.c, main's build (am) against the
# change's (an3): python3 e2e2sum.py DIRECTORY prints each row's mean and range over the placements and rounds.
import glob, os, re, sys
rows = {}
order = []
for path in sorted(glob.glob(os.path.join(sys.argv[1], '*.log'))):
    compiler = os.path.basename(path).split('-')[0]
    title = None
    for line in open(path):
        if not line.startswith(' '):
            title = line.split(':')[0].strip()
            continue
        m = re.match(r'\s+(\S+)\s+([0-9.]+) µs\s+([0-9.]+) ns/(\S+)\s+([0-9.]+) cycles/\S+\s+([0-9.]+) instructions', line)
        if m and (m.group(1) == 'import_archive' or 'end to end' in title):
            key = (title, m.group(4))
            if key not in rows:
                rows[key] = {}
                order.append(key)
            rows[key].setdefault(compiler, []).append((float(m.group(2)), float(m.group(5)), float(m.group(6))))
print('| Row | Per | Main, µs: mean (range) | Change, µs | Main, cycles: mean (range) | Change, cycles | Cycles, change / main | Instructions, main | Change |')
print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
def cell(values, digits):
    return '%.*f (%.*f–%.*f)' % (digits, sum(values) / len(values), digits, min(values), digits, max(values))
for key in order:
    a = rows[key].get('am')
    b = rows[key].get('an3')
    if a and b:
        ca = sum(v[1] for v in a) / len(a)
        cb = sum(v[1] for v in b) / len(b)
        print('| %s | %s | %s | %s | %s | %s | %.3f | %.2f | %.2f |' % (key[0], key[1], cell([v[0] for v in a], 2), cell([v[0] for v in b], 2), cell([v[1] for v in a], 2), cell([v[1] for v in b], 2), cb / ca, sorted(v[2] for v in a)[len(a) // 2], sorted(v[2] for v in b)[len(b) // 2]))
