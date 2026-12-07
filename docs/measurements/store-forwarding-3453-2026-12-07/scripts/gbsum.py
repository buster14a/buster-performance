import sys, glob, re, statistics, os
d, base, head = sys.argv[1], sys.argv[2], sys.argv[3]
def rows(path):
    out = {}
    section = ''
    for line in open(path):
        if not line.startswith(' '):
            section = line.split(':')[0].split(' (')[0].strip()
            section = re.sub(r'^2000 workers, ', '', section)
            continue
        m = re.match(r'\s+(.+?)\s+([0-9.]+) µs', line)
        if m:
            out[(section, m.group(1).strip())] = float(m.group(2))
    return out
def med(name):
    acc = {}
    for path in sorted(glob.glob(os.path.join(d, name + '-*.log'))):
        for k, v in rows(path).items():
            acc.setdefault(k, []).append(v)
    return {k: statistics.median(v) for k, v in acc.items()}
shifts = ['', 's64', 's448', 's1024', 's2560']
table = {}
for s in shifts:
    b, h = med(base + s), med(head + s)
    for k in b:
        if k in h:
            table.setdefault(k, []).append((b[k], h[k]))
want = sys.argv[4:] or None
for k, v in table.items():
    if k[1] not in ('bind_end',) and 'atoms' not in k[1]:
        continue
    r = [h / b for b, h in v]
    print('%-55s %-10s base %9.2f head %9.2f  ratios %s' % (k[0][:55], k[1], v[0][0], v[0][1], ' '.join('%.3f' % x for x in r)))
