#!/usr/bin/env python3
# gatesum.py DIR BASE HEAD [FIELD]: benchmark-import's rows from gate.sh's logs: for each case and row, the base's and
# the head's time at each placement (the median of the rounds), and the ratio head/base. With FIELD `cycles` or
# `instructions`, that counter of the row instead of its time.
import sys, re, glob, os, statistics, collections
d, base, head = sys.argv[1:4]
field = sys.argv[4] if len(sys.argv) > 4 else ''
rows = collections.defaultdict(lambda: collections.defaultdict(list))
order = []
for path in sorted(glob.glob(os.path.join(d, '*.log'))):
    m = re.match(r'(.+?)(s\d+)?-(\d+)\.log$', os.path.basename(path))
    compiler, place = m.group(1), m.group(2) or 'plain'
    case = ''
    for line in open(path, errors='replace'):
        if line and not line.startswith(' '):
            case = line.strip().rstrip(':')
            continue
        m2 = re.match(r'\s+(.+?)\s+([\d.]+) µs\s+(.*)$', line)
        if not m2:
            continue
        # The one reader's row is the base's vector row.
        label = m2.group(1).strip()
        key = (case, 'vector' if label == 'import_object' else label)
        if key not in order:
            order.append(key)
        value = float(m2.group(2))
        if field:
            m3 = re.search(r'([\d.]+) ' + field + '/', m2.group(3))
            if not m3:
                continue
            value = float(m3.group(1))
        rows[key][(compiler, place)].append(value)
places = ['plain', 's64', 's448', 's1024', 's2560']
print('case | row | ' + ' | '.join(places) + ' | worst')
for key in order:
    cells = []
    worst = 0.0
    for place in places:
        b = rows[key].get((base, place)); h = rows[key].get((head, place))
        if not b or not h:
            cells.append('-'); continue
        mb, mh = statistics.median(b), statistics.median(h)
        ratio = mh / mb if mb else 0
        worst = max(worst, ratio)
        cells.append('%.2f/%.2f=%.3f' % (mh, mb, ratio))
    print('%s | %s | %s | %.3f' % (key[0][:60], key[1], ' | '.join(cells), worst))
