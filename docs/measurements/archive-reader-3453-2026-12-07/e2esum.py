#!/usr/bin/env python3
# benchmark-import's rows that read archives, main's build against the change's: python3 e2esum.py DIRECTORY prints the
# median over the rounds of each row's time, cycles and instructions.
import glob, os, re, statistics, sys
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
            key = (title, m.group(1), m.group(4))
            if key not in rows:
                rows[key] = {}
                order.append(key)
            rows[key].setdefault(compiler, []).append((float(m.group(2)), float(m.group(5)), float(m.group(6))))
print('| Row | Per | Main, µs | Head, µs | Ratio | Main, cycles | Head, cycles | Main, instructions | Head, instructions |')
print('| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for key in order:
    med = {c: [statistics.median(v[i] for v in rows[key][c]) for i in range(3)] for c in rows[key]}
    if 'am' in med and 'ah' in med:
        print('| %s | %s | %.2f | %.2f | %.3f | %.2f | %.2f | %.2f | %.2f |' % (key[0], key[2], med['am'][0], med['ah'][0], med['ah'][1] / med['am'][1], med['am'][1], med['ah'][1], med['am'][2], med['ah'][2]))
