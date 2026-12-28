import re,glob,os,numpy as np,collections
from lib import *
D=['x/6411','x/6412','x/6462','x/three-1','x/three-2/results','x/fifth/q6-equal-relinks','x/fourth/q5/q5-equal-relinks']
S=collections.defaultdict(list)
for d in D:
    for f in glob.glob(d+'/raw/*.raw'):
        row=os.path.basename(f)[:-4].rsplit('-',1)[0]
        if is_relink(row): S[row].append(np.log(np.array([[int(x) for x in re.search(r'wall_ns=(.*)',l).group(1).split(',')] for l in open(f) if l.startswith('daemon')],float)))
print('covariance of two relinks of one daemon by distance (its share of one relink\'s variance); mean by position, % from the last')
for r,v in sorted(S.items()):
    a=np.concatenate([np.clip(x-np.median(x,axis=0),-.4,.4) for x in v]); m=np.mean(np.concatenate([x-np.median(x) for x in v]),axis=0)
    C=np.cov(a.T); t=np.trace(C)/5
    print('%-20s daemons %5d  1: %.2f  2: %.2f  3: %.2f  4: %.2f   positions %s'%(r,len(a),*[np.mean([C[i,i+k] for i in range(5-k)])/t for k in(1,2,3,4)],' '.join('%+.1f'%(100*(x-m[-1])) for x in m)))
