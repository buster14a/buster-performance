#!/usr/bin/env python3
# sum.py GATE.md: the rows part's medians per bin and the benchmarks' medians per variant and size.
import re, statistics, sys
lines = open(sys.argv[1]).read().split('\n')
out = []
section = None
head = None
bench = {}
source = {}
for l in lines:
    if l.startswith('## '):
        section = l[3:]
        continue
    if section == 'all inputs' and l.startswith('| kind'):
        head = [c.strip() for c in l.split('|')[1:-1]]
        names = [h.split(' / ')[0] for h in head if ' / base' in h]
        out.append('rows part, variant / base (medians): ' + ' '.join(names))
    elif section == 'all inputs' and l.startswith('| rows'):
        c = [x.strip() for x in l.split('|')[1:-1]]
        out.append('  %-6s base %6s  ' % (c[1], c[4]) + '  '.join(x.strip('*') for x in c[6::2]))
    elif section == 'benchmark-ir' and l.strip():
        f = l.split()
        bench.setdefault(f[0], []).append(float(f[4]))
    elif section == 'benchmark-ir-source' and l.strip():
        f = l.split()
        source.setdefault(f[0], []).append(float(f[3]))
print('\n'.join(out))
sizes = [32, 128, 512, 2048, 8192, 32768, 262144]
print('benchmark-ir --only verify, ns per instruction (medians; each run of a size also runs 32 first):')
print('  %-6s' % '' + ' '.join('%7d' % x for x in sizes))
for v, values in bench.items():
    rounds = len(values) // 13
    small = [values[r * 13 + k] for r in range(rounds) for k in (0, 1, 3, 5, 7, 9, 11)]
    print('  %-6s' % v + '%7.3f ' % statistics.median(small) + ' '.join('%7.3f' % statistics.median(values[r * 13 + k] for r in range(rounds)) for k in (2, 4, 6, 8, 10, 12)))
print('benchmark-ir-source --only verify, ms (medians):')
for v, values in source.items():
    print('  %-6s %.2f' % (v, statistics.median(values)))
