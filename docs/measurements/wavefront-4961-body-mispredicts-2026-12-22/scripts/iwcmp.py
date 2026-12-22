# iwcmp.py CORPUS BIN...: misses and waits by function for several builds.
import sys,bisect,collections
c=sys.argv[1]; res={}
for b in sys.argv[2:]:
    nm=[l.split() for l in open('out/iw/%s_%s.nm'%(b,c))]; ad=[int(x[0],16) for x in nm]
    d=collections.defaultdict(list)
    for l in open('out/iw/%s_%s.miss'%(b,c)):
        a,w,r=l.split(); i=bisect.bisect_right(ad,int(a,16))-1; d[nm[i][2]].append(int(w))
    res[b]=d
names=sorted(res[sys.argv[2]],key=lambda n:-len(res[sys.argv[2]][n]))[:9]
for b,d in res.items():
    t=sum(len(v) for v in d.values()); print('%-10s all %5d wait %.1f | '%(b,t,sum(map(sum,d.values()))/t)+'  '.join('%s %d %.1f'%(n.replace('wf_','')[:22],len(d[n]),sum(d[n])/max(1,len(d[n]))) for n in names))
