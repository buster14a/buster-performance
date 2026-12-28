import sys,statistics as S,math
from collections import defaultdict
W=5; L='arithmetic calls closures strings tables'.split()
for f in ('head','ctrl'):
    d=defaultdict(dict)
    for l in open(f+'.tsv'):
        c=l.rstrip().split('\t'); a,w,k,r=c[0],c[1],int(c[2]),int(c[3]); d[w,k,a][r]=(int(c[4])/1e6,int(c[10]),int(c[13]),int(c[16]),int(c[19]))
    arm='head' if f=='head' else 'ctrl'
    for m,name in ((0,'wall'),(1,'cycles')):
        print(f,name,'ratio of medians, arm/base; (pairs the arm lost of 25)')
        ws=[w for w in dict.fromkeys(k[0] for k in d)]
        for w in ws:
            out=[]
            for k in range(8):
                if (w,k,arm) in d:
                    x,y=d[w,k,arm],d[w,k,'base']; assert len(x)==len(y)==25
                    out.append(f"{k}:{S.median(v[m] for v in x.values())/S.median(v[m] for v in y.values()):.4f}({sum(x[r][m]>y[r][m] for r in x)})")
            print('  %-11s'%w,' '.join(out))
        su=[]
        for k in range(8):
            t=[sum(S.median(v[m] for v in d[w,k,a].values()) for w in L) for a in (arm,'base')]; su.append(t[0]/t[1])
        print('  lua sum    ',' '.join(f"{k}:{v:.4f}" for k,v in enumerate(su)),' geomean %.4f'%math.exp(sum(map(math.log,su))/8))
