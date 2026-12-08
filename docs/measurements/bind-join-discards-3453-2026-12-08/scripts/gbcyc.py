# gbcyc.py DIR BASE HEAD...: bind_end and the discards' rows in cycles and instructions, head/base, the range over the
# five placements, each placement the median of its rounds.
import sys, glob, re, statistics, os
d, base, heads = sys.argv[1], sys.argv[2], sys.argv[3:]
def rows(path):
    out = {}; section = ''
    for line in open(path):
        if not line.startswith(' '):
            section = re.sub(r'^2000 workers, ', '', line.split(':')[0].split(' (')[0].strip()); continue
        m = re.match(r'\s+(.+?)\s+([0-9.]+) µs\s+([0-9.]+) cycles\s+([0-9.]+) instructions', line)
        if m: out[(section, m.group(1).strip())] = (float(m.group(2)), float(m.group(3)), float(m.group(4)))
    return out
def med(name):
    acc = {}
    for path in sorted(glob.glob(os.path.join(d, name + '-*.log'))):
        for k, v in rows(path).items(): acc.setdefault(k, []).append(v)
    return {k: tuple(statistics.median(x[j] for x in v) for j in range(3)) for k, v in acc.items()}
shifts = ['', 's64', 's448', 's1024', 's2560']
B = [med(base + s) for s in shifts]
for h in heads:
    H = [med(h + s) for s in shifts]
    print('==', base, h)
    for k in B[0]:
        if k[1] != 'bind_end' and 'atoms' not in k[1]: continue
        if not all(k in x for x in H): continue
        t = [H[i][k][0] / B[i][k][0] for i in range(5)]; c = [H[i][k][1] / B[i][k][1] for i in range(5)]; n = [H[i][k][2] / B[i][k][2] for i in range(5)]
        name = (k[0] + ' ' + k[1])[:62] if k[1] == 'bind_end' else k[1][-14:]
        print('%-62s cycles %8.0f -> %8.0f  %.3f-%.3f  time %.3f-%.3f  instr %.3f' % (name, B[0][k][1], H[0][k][1], min(c), max(c), min(t), max(t), statistics.median(n)))
