import sys, os
from collections import Counter
# variants.py: sqlite3VdbeExec's tags and speedtest1's total for each run directory listed, against main's
def tags(path, fn='sqlite3VdbeExec'):
    c = Counter(); total = 0
    for ln in open(path):
        l = ln.rstrip('\n').split('\t')
        if l[0] == '#total': total = int(l[1])
        if len(l) == 4 and l[0] == fn: c[l[1]] += int(l[3])
    return c, total
rows = [l.split('|') for l in sys.stdin.read().strip().split('\n')]
bc, bt = tags('out-main2/st.tsv')
def fmt(c, t):
    edge = sum(c[k] for k in 'ehxTtUu'); sl = c['S'] + c['L']
    return '%.2f | %.2f | %.2f | %+.2f' % (sum(c.values())/1e6, edge/1e6, sl/1e6, (t - bt)/1e6)
print('| run | what | sqlite3VdbeExec, M | edge tags, M | S+L, M | speedtest1 vs main, M |')
print('| --- | --- | --- | --- | --- | --- |')
print('| main | d1993a4b (tags on 6b4138cd) | %s |' % fmt(bc, bt))
for d, what in rows:
    d = d.strip(); what = what.strip()
    if os.path.exists(d + '/st.tsv'):
        c, t = tags(d + '/st.tsv'); print('| %s | %s | %s |' % (d.replace('out-',''), what, fmt(c, t)))
