import sys
from collections import Counter
# ehx.py A.tsv B.tsv FUNCTION TAGS: per (count) bucket of TAGS instructions, what A has that B lacks and vice versa
def load(p, fn, tags):
    c = Counter()
    for ln in open(p):
        l = ln.rstrip('\n').split('\t')
        if l[0] == '#ins' and l[1] == fn and l[3] in tags and int(l[5]) > 0:
            c[(int(l[5]), l[3])] += 1
    return c
a, b = load(sys.argv[1], sys.argv[3], sys.argv[4]), load(sys.argv[2], sys.argv[3], sys.argv[4])
rows = []
for k in set(a) | set(b):
    d = b[k] - a[k]
    if d: rows.append((d * k[0], k[0], k[1], a[k], b[k]))
rows.sort()
for r in rows[:15]: print('%10d count=%d tag=%s  A=%d B=%d' % r)
print('...')
for r in rows[-15:]: print('%10d count=%d tag=%s  A=%d B=%d' % r)
