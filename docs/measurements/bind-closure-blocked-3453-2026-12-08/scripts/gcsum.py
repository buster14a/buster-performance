import sys, glob, re, statistics, os
d, base = sys.argv[1], sys.argv[2]
heads = sys.argv[3:]
def rows(path):
    out = {}
    section = ''
    for line in open(path):
        if line.startswith('the closure of main'):
            section = 'PIE' if 'static PIE' in line else 'static'
            continue
        if not line.startswith(' '):
            section = ''
            continue
        m = re.match(r'\s+(\d+ (?:names|referred to|of other members))\s+([0-9.]+) µs\s+([0-9.]+) ns/closure\s+([0-9.]+) cycles/closure\s+([0-9.]+) instructions/closure', line)
        if m and section:
            out[(section, m.group(1))] = (float(m.group(3)), float(m.group(4)), float(m.group(5)))
    return out
def med(name):
    acc = {}
    for path in sorted(glob.glob(os.path.join(d, name + '-*.log'))):
        for k, v in rows(path).items():
            acc.setdefault(k, []).append(v)
    return {k: tuple(statistics.median(x[i] for x in v) for i in range(3)) for k, v in acc.items()}
shifts = ['', 's64', 's448', 's1024', 's2560']
for h in heads:
    print('==', h, 'against', base, '(ns a closure at the first placement; ratio range over placements: time, cycles; instructions)')
    table = {}
    for s in shifts:
        b, x = med(base + s), med(h + s)
        for k in b:
            if k in x:
                table.setdefault(k, []).append((b[k], x[k]))
    for k, v in table.items():
        rt = [x[0] / b[0] for b, x in v]
        rc = [x[1] / b[1] for b, x in v]
        ri = v[0][1][2] / v[0][0][2]
        flag = ' <<' if max(rc) > 1.0 else ''
        print('%-7s %-22s %8.1f %8.1f  time %.3f-%.3f  cycles %.3f-%.3f  instr %.3f (%d placements)%s' % (k[0], k[1], v[0][0][0], v[0][1][0], min(rt), max(rt), min(rc), max(rc), ri, len(v), flag))
