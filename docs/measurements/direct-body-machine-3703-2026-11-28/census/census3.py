import sys, collections
sys.path.insert(0, '/home/user/work/census')
from rec import *
import numpy as np
r = Rec(sys.argv[1]); g = r.g
eb = g[g['tag']==DG['EXPR_BEGIN']]; ee = g[g['tag']==DG['EXPR_END']]
n = (ee['pos']-eb['pos']).astype(np.int64)
tot = n.sum()
for lim in (16, 32, 48, 64, 96, 128):
    print('expressions longer than %3d tokens: %5d, %6d tokens, %.2f%%' % (lim, (n>lim).sum(), n[n>lim].sum(), 100.0*n[n>lim].sum()/tot))
bb = g[g['tag']==DG['BODY_BEGIN']]; be = g[g['tag']==DG['BODY_END']]
bt = (be['pos']-bb['pos']).astype(np.int64)
print('bodies', len(bt), 'tokens', bt.sum(), 'median', int(np.median(bt)), 'under 64 tokens:', (bt<64).sum(), 'under 128:', (bt<128).sum(), 'over 65536:', (bt>65536).sum(), 'max', bt.max())
# expressions straddling a 64-token block of their body
