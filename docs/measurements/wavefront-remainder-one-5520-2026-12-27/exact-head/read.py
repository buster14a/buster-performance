# Medians of the interleaved pairs in data/, unit over base: wall time, user cycles and instructions, and the pairs that the change lost.
import statistics as T,glob,math
from collections import defaultdict
d=defaultdict(dict)
for f in glob.glob('data/*.tsv'):
    for l in open(f):
        c=l.rstrip().split('\t'); assert len(c)==21
        for i in(9,12,15,18): assert int(c[i+2])==int(c[i+1])
        k=(c[1],int(c[2]),c[0]); assert int(c[3]) not in d[k]; d[k][int(c[3])]=(int(c[4])/1e6,int(c[9]),int(c[12]))
for w,ks in(('rad',range(8)),('link',(0,3,6))):
    for m,n in enumerate(('wall ms','cycles','instructions')):
        q=[]
        for k in ks:
            u,b=d[w,k,'unit'],d[w,k,'base']; assert len(u)==len(b)==25
            x,y=T.median(v[m] for v in u.values()),T.median(v[m] for v in b.values()); q.append(x/y)
            print(w,n,k,f'base {y:.2f} unit {x:.2f} ratio {x/y:.4f} lost {sum(u[r][m]>b[r][m] for r in u)}')
        print(w,n,f'geomean {math.exp(T.mean(map(math.log,q))):.4f} median {T.median(q):.4f}')
