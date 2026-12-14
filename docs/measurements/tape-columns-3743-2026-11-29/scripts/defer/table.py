# table.py LOG: run-defer*.sh's log by variant: the mean of the processes' counters around the compile, the flush's
# parts by the cycle counter read around them, and what is left for the first pass.
import re, sys, collections
rows = collections.OrderedDict(); name = None
for l in open(sys.argv[1]):
    m = re.match(r'== (\S+)', l)
    if m: name = m.group(1); rows.setdefault(name, collections.defaultdict(list)); continue
    if name is None: continue
    m = re.match(r'median (cycles|instructions|misses|branches) (\d+)', l)
    if m: rows[name][m.group(1)].append(int(m.group(2))); continue
    m = re.search(r'cycles: sort (\d+), second pass (\d+), link (\d+)', l)
    if m:
        for k, v in zip(('sort', 'second', 'link'), m.groups()): rows[name][k].append(int(v))
    m = re.match(r'defer: batch.*: (\d+) statements and (\d+) if heads set aside \((\d+) tokens, (\d+) names\), (\d+) statements and (\d+) if heads kept in place, (\d+) flushes', l)
    if m: rows[name]['counts'] = [int(x) for x in m.groups()]
mean = lambda v: sum(v) / len(v) if v else 0.0
def sd(v):
    m = mean(v)
    return (sum((x - m) ** 2 for x in v) / (len(v) - 1)) ** 0.5 if len(v) > 1 else 0.0
base = mean(rows['unchanged']['cycles']) if 'unchanged' in rows else None
print('%-20s %3s %9s %7s %8s %8s %8s | %8s %8s %8s %8s | %s' % ('variant', 'n', 'cycles', '+-', 'against', 'instr', 'misses', 'first', 'sort', 'second', 'link', 'set aside: statements, if heads, tokens, names; kept: statements, if heads; flushes'))
for name, r in rows.items():
    c = mean(r['cycles']); n = len(r['cycles'])
    so, se, li = mean(r['sort']), mean(r['second']), mean(r['link'])
    print('%-20s %3d %9.3f %7.3f %+8.3f %8.3f %8.1f | %8.3f %8.3f %8.3f %8.3f | %s' % (name, n, c / 1e6, sd(r['cycles']) / 1e6 / max(1, n) ** 0.5, (c - base) / 1e6 if base else 0.0, mean(r['instructions']) / 1e6,
          mean(r['misses']) / 1e3, (c - so - se - li) / 1e6 if r['sort'] else c / 1e6, so / 1e6, se / 1e6, li / 1e6, ' '.join(str(x) for x in r.get('counts', []))))
