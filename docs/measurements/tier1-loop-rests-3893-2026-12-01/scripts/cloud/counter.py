import sys
sys.path.insert(0, '/home/user/work/bin')
from dump import load, at
f = load(sys.argv[1])
v = int(sys.argv[2]) if len(sys.argv) > 2 else 7998
B = f['blocks']
starts = sorted((b['start'], k) for k, b in B.items())
import bisect
bs = [s for s, _ in starts]
def block_of(pos):
    return starts[bisect.bisect_right(bs, pos) - 1][1]
disp = [k for k, b in B.items() if len(b['succs']) >= 8 and any(s <= k for s in b['succs'])]
print('dispatches', disp, [len(B[d]['succs']) for d in disp])
d = max(disp, key=lambda k: len(B[k]['succs']))
handlers = sorted(set(B[d]['succs']))
ins = []
for h in handlers:
    l = at(f, v, B[h]['start'])
    ins.append((h, l))
from collections import Counter
print(Counter(l for _, l in ins))
# Evictions: fragment transitions r->s within an interval
for (i, s, e, frags) in f['values'][v]['ivs']:
    for k in range(1, len(frags)):
        if frags[k-1][1].startswith('r') and frags[k][1].startswith('s'):
            p = frags[k][0]
            b = block_of(p)
            # who takes r13 there
            takers = []
            for w, val in f['values'].items():
                for (j, s2, e2, fr2) in val['ivs']:
                    if s2 <= p < e2:
                        for (q, x) in fr2:
                            if q == p and x == frags[k-1][1]:
                                takers.append((w, j, s2, e2, val['info'].get('op')))
            print('evict I%d [%d,%d) at %d block %d [%d,%d) by %s' % (i, s, e, p, b, B[b]['start'], B[b]['end'], takers))
