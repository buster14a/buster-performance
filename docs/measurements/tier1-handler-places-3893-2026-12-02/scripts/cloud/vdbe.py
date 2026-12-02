import sys
from collections import Counter
# vdbe.py TSV [FUNCTION]: a function's tag totals
fn = sys.argv[2] if len(sys.argv) > 2 else 'sqlite3VdbeExec'
c = Counter()
for ln in open(sys.argv[1]):
    l = ln.rstrip('\n').split('\t')
    if len(l) == 4 and l[0] == fn: c[l[1]] += int(l[3])
edge = sum(c[k] for k in 'ehxTtUu')
print(fn, 'total %.2f M' % (sum(c.values())/1e6), 'edge %.2f M' % (edge/1e6), 'S+L %.2f M' % ((c['S']+c['L'])/1e6), ' '.join('%s=%.2f' % (k, c[k]/1e6) for k in 'ehxTtUuSLCRrnaf'))
