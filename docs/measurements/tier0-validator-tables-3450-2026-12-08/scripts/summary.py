# summary.py GATES: one line a timing gate from its tables in GATES (tN-all.md, tN.md, tN-rest.md): the two builds,
# the rounds, the tables' and the whole vector path's ticks over every compile (B over A, the median of the rounds'
# ratios), the same for the functions with plain tables and the others, and the lowest and highest of the six routes'
# and inputs' ratios outside the tables.
import sys, os, re, tarfile
g = sys.argv[1]
def row(path, first, second):
    for line in open(path):
        f = [x.strip().strip('*') for x in line.split('|')]
        if len(f) > 3 and f[1] == first and f[2] == second:
            return f
print('| gate | A | B | rounds | tables, B / A | whole path | plain: tables | whole | not plain: tables | whole | outside the tables, by route and input |')
print('|---|---|---|---:|---:|---:|---:|---:|---:|---:|---|')
for n in list(range(1, 19)) + list(range(20, 40)):
    t = 't%d' % n
    if not os.path.exists(os.path.join(g, t + '-all.md')):
        continue
    head = open(os.path.join(g, t + '-all.md')).readline()
    b, a = re.search(r'tables, (\S+) / (\S+) \|', head).groups()
    rounds = max(int(l.split()[0]) for l in open(os.path.join(g, t + '-status.txt')) if l[0].isdigit())
    al = row(os.path.join(g, t + '-all.md'), 'all', 'all')
    pl = row(os.path.join(g, t + '.md'), 'plain', 'all')
    np = row(os.path.join(g, t + '.md'), 'not plain', 'all')
    rest = [float(l.split('|')[6]) for l in open(os.path.join(g, t + '-rest.md')) if '| all |' in l]
    print('| %s | %s | %s | %d | %s | %s | %s | %s | %s | %s | %.3f to %.3f |' % (t, a, b, rounds, al[4], al[6], pl[5], pl[7], np[5], np[7], min(rest), max(rest)))
