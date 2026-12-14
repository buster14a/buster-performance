#!/usr/bin/env python3
# table.py DIR BASE HEAD: each configuration's median cycles per function over the rounds (each a 21-pass median) by
# both compilers, the ratio, and whether the two wrote the same bytes.
import re, statistics, sys, glob, os
d, base, head = sys.argv[1], sys.argv[2], sys.argv[3]
def read(v):
    out = {}
    for path in sorted(glob.glob(os.path.join(d, f'writer-{v}-*.txt'))):
        name = None
        for line in open(path):
            m = re.match(r'config (\S+)', line)
            if m:
                name = m.group(1); continue
            m = re.search(r'(\d+) CFI bytes with one CIE, hash ([0-9a-f]+)', line)
            if m:
                out.setdefault(name, {'cycles': [], 'out': set()})['out'].add((m.group(1), m.group(2)))
            m = re.search(r'([\d.]+) cycles/function', line)
            if m:
                out[name]['cycles'].append(float(m.group(1)))
    return out
b, h = read(base), read(head)
names = [l.split()[0] for l in open(os.path.join(d, 'configs.txt'))]
print(f'| Configuration | CFI bytes | {base} cycles/function (range) | {head} cycles/function (range) | Ratio | Same bytes |')
print('| --- | ---: | ---: | ---: | ---: | --- |')
worst = []
for n in names:
    cb, ch = b[n]['cycles'], h[n]['cycles']
    mb, mh = statistics.median(cb), statistics.median(ch)
    same = b[n]['out'] == h[n]['out'] and len(b[n]['out']) == 1
    size = next(iter(b[n]['out']))[0]
    print(f'| `{n}` | {size} | {mb:.2f} ({min(cb):.2f}-{max(cb):.2f}) | {mh:.2f} ({min(ch):.2f}-{max(ch):.2f}) | {mh / mb:.3f} | {"yes" if same else "NO"} |')
    worst.append((mh / mb, n))
worst.sort()
print()
print(f'Ratios from {worst[0][0]:.3f} (`{worst[0][1]}`) to {worst[-1][0]:.3f} (`{worst[-1][1]}`); {sum(1 for r, _ in worst if r > 1.0)} of {len(worst)} above 1.')
