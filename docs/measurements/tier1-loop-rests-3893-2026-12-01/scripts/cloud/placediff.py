import sys
sys.path.insert(0,'/home/user/work/bin')
from dump import load, at
# placediff.py A.dump B.dump: per block, the values whose place at the block's start differs
a, b = load(sys.argv[1]), load(sys.argv[2])
B = a['blocks']
for k in sorted(B):
    s = B[k]['start']
    diffs = []
    for v in a['values']:
        if a['values'][v]['info'].get('class') != '0': continue
        x, y = at(a, v, s), at(b, v, s)
        if x != y: diffs.append('v%d:%s>%s' % (v, x, y))
    if diffs: print('B%d [%d,%d) preds %s succs %s: %s' % (k, s, B[k]['end'], B[k]['preds'], B[k]['succs'], ' '.join(diffs)))
