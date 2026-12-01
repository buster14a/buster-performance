import sys, bisect
sys.path.insert(0, '/home/user/work/bin')
from dump import load, at
f = load(sys.argv[1])
lo, hi = int(sys.argv[2]), int(sys.argv[3])
vals = [int(x) for x in sys.argv[4].split(',')]
B = f['blocks']
disp = max((k for k, b in B.items() if len(b['succs']) >= 8), key=lambda k: len(B[k]['succs']))
for b in range(lo, hi + 1):
    blk = B[b]
    locs = ' '.join('v%d=%s' % (v, at(f, v, blk['start'])) for v in vals)
    mark = 'H' if disp in blk['preds'] else ' '
    print('%s B%d [%d,%d) preds %s succs %s phis %d | %s' % (mark, b, blk['start'], blk['end'], blk['preds'][:6], blk['succs'][:6], len(blk['phis']), locs))
