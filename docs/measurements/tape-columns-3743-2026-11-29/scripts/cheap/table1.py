# table1.py LOG TOKENS: the dispatch loop's counters by order from run-cheap1.sh's log, less the empty stream's, a token.
import re, sys, collections
tokens = int(sys.argv[2])
rows = collections.defaultdict(lambda: collections.defaultdict(list)); name = None
for l in open(sys.argv[1]):
    m = re.match(r'== d_raw (\S+)', l)
    if m: name = m.group(1); continue
    m = re.match(r'\s+(\d+)\s+(cycles|instructions|branches|branch-misses):u', l)
    if m and name: rows[name][m.group(2)].append(int(m.group(1)))
mean = lambda v: sum(v) / len(v)
e = {k: mean(v) for k, v in rows['empty'].items()}
def order(n):
    n = n.replace('kept-', '')
    m = re.match(r'b(\d+)(?:-k(\d+))?$', n)
    if m: return (1 if m.group(2) is None else 2 + (int(m.group(1)) > 2048), int(m.group(1)), int(m.group(2) or 99))
    return (0 if n == 'source' else 4 if n == 'fn' else 5, 0, 0)
print('%-12s %9s %9s %10s %10s %7s' % ('order', 'cycles', 'misses', 'cyc/token', 'miss/token', 'rounds'))
for n in sorted((x for x in rows if x != 'empty'), key=order):
    c = mean(rows[n]['cycles']) - e['cycles']; b = mean(rows[n]['branch-misses']) - e['branch-misses']
    print('%-12s %9.0f %9.0f %10.2f %10.3f %7d' % (n.replace('kept-', ''), c, b, c / tokens, b / tokens, len(rows[n]['cycles'])))
