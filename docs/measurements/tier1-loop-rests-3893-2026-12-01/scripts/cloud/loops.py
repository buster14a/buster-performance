import sys, bisect
sys.path.insert(0, '/home/user/work/bin')
from dump import load, at
f = load(sys.argv[1])
B = f['blocks']
starts = sorted((b['start'], k) for k, b in B.items()); bs = [s for s, _ in starts]
def block_of(pos): return starts[bisect.bisect_right(bs, pos) - 1][1]
disp = max((k for k, b in B.items() if len(b['succs']) >= 8), key=lambda k: len(B[k]['succs']))
# inner loops: back edges b->h, h<=b, b != dispatch, not to the dispatch loop's header
loops = {}
for b, blk in B.items():
    if b == disp: continue
    for s in blk['succs']:
        if s <= b and len(B[s]['preds']) < 50:
            loops[s] = max(loops.get(s, s), b)
print('inner loops', len(loops))
for v in map(int, sys.argv[2].split(',')):
    for (i, s, e, frags) in f['values'][v]['ivs']:
        for k in range(1, len(frags)):
            if frags[k-1][1].startswith('r') and frags[k][1].startswith('s'):
                p = frags[k][0]; b = block_of(p)
                inl = [(h, l) for h, l in loops.items() if h <= b <= l]
                if inl:
                    print('v%d I%d [%d,%d) evicted at %d block %d in loops %s' % (v, i, s, e, p, b, inl))
