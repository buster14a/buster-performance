#!/usr/bin/env python3
# table.py DIR BASE HEAD: per shape and rows-per-function count, the medians over the rounds of each compiler's ns per
# row (its 21-pass median) and cycles per row, and head over base; then the compiles' user cycles and instructions.
import glob, re, statistics, sys
d, base, head = sys.argv[1:4]
def read(v, shape):
    out = {}
    for path in sorted(p for p in glob.glob('%s/debug-%s-%s-*.txt' % (d, v, shape)) if re.search(r'-%s-\d+\.txt$' % re.escape(shape), p)):
        rows = None
        for line in open(path):
            m = re.match(r'rows (\d+)', line)
            if m:
                rows = int(m.group(1))
            m = re.match(r'\s+([\d.]+) ns/row.*?(?:; ([\d.]+) cycles/row)?$', line)
            if m and rows is not None:
                out.setdefault(rows, []).append((float(m.group(1)), float(m.group(2)) if m.group(2) else float('nan')))
    return out
for shape in ['plain', 'body', 'body-long4', 'body-long6', 'body-long6-other']:
    a, b = read(base, shape), read(head, shape)
    print('## %s\n' % shape)
    print('| Rows per function | %s ns/row | %s ns/row | %s cycles/row (range) | %s cycles/row (range) | %s / %s, cycles |' % (base, head, base, head, head, base))
    print('| ---: | ---: | ---: | ---: | ---: | ---: |')
    for rows in sorted(a):
        an = statistics.median(x[0] for x in a[rows]); bn = statistics.median(x[0] for x in b[rows])
        ac = [x[1] for x in a[rows]]; bc = [x[1] for x in b[rows]]
        print('| %d | %.3f | %.3f | %.3f (%.3f-%.3f) | %.3f (%.3f-%.3f) | %.3f |' % (rows, an, bn, statistics.median(ac), min(ac), max(ac), statistics.median(bc), min(bc), max(bc), statistics.median(bc) / statistics.median(ac)))
    print()
print('## -c -g of sqlite3.c\n')
print('| Tier | Counter | %s (range) | %s (range) | %s / %s |' % (base, head, head, base))
print('| --- | --- | ---: | ---: | ---: |')
for mode in ['tier0', 'tier1']:
    for event in ['cycles', 'instructions']:
        def values(v):
            out = []
            for path in sorted(glob.glob('%s/compile-%s-%s-*.csv' % (d, v, mode))):
                for line in open(path):
                    p = line.split(',')
                    if len(p) > 2 and p[2].startswith(event):
                        out.append(int(p[0]))
            return out
        a, b = values(base), values(head)
        print('| %s | %s | %d (%d-%d) | %d (%d-%d) | %.4f |' % (mode, event, statistics.median(a), min(a), max(a), statistics.median(b), min(b), max(b), statistics.median(b) / statistics.median(a)))
