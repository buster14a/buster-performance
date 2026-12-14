#!/usr/bin/env python3
# phases.py DIR BASE HEAD [WORKERS]: every phase of the links of WORKERS workers (default 180000): the median of the
# rounds by both compilers and head over base.
import re, statistics, sys, glob
d, base, head = sys.argv[1], sys.argv[2], sys.argv[3]
workers = sys.argv[4] if len(sys.argv) > 4 else '180000'
def read(v, mode):
    out = {}
    for path in sorted(glob.glob(f'{d}/{mode}-{v}-*.txt')):
        key = None
        for line in open(path):
            if re.match(r'(\d+) workers', line):
                key = line.split(':')[0]
                continue
            m = re.match(r'\s+(?:in place|new file)\s+([\d.]+) us [^:]*: (.*)', line)
            if m and key is not None:
                e = out.setdefault(key, {})
                e.setdefault('total', []).append(float(m.group(1)))
                for name, value in re.findall(r'([a-z]+) ([\d.]+)', m.group(2)):
                    e.setdefault(name, []).append(float(value))
                key = None
    return out
for mode in ('dynamic', 'static', 'static-pie', 'shared'):
    b, h = read(base, mode), read(head, mode)
    for key in b:
        if not key.startswith(workers + ' workers'):
            continue
        print(f'{mode}: {key[:60]}')
        for p in b[key]:
            mb, mh = statistics.median(b[key][p]), statistics.median(h[key][p])
            print(f'  {p:8} {mb:9.1f} ({min(b[key][p]):.1f}-{max(b[key][p]):.1f}) {mh:9.1f} ({min(h[key][p]):.1f}-{max(h[key][p]):.1f}) {mh / mb if mb else 0:.3f}')
