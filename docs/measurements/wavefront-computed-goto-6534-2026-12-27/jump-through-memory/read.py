import statistics as T,glob,math
from collections import defaultdict
d=defaultdict(dict);cov=1
for f in glob.glob('data/*.tsv'):
    for l in open(f):
        c=l.rstrip().split('\t'); assert len(c)==21,(f,len(c)); r=int(c[3]); k=(c[1],int(c[2]),c[0]); assert r not in d[k]
        d[k][r]=(int(c[4])/1e6,int(c[9])); cov=min(cov,*(int(c[i+2])/int(c[i+1]) for i in(9,12,15,18)))
print('coverage',cov)
L='arithmetic calls closures strings tables'.split(); med=lambda w,k,a,m=0:T.median(v[m] for v in d[w,k,a].values())
for w,arm,ks in [(x,'head',range(8)) for x in L]:
  for m in (0,1):
    print(f'{w:10} {"wall" if m==0 else "cyc "}',' '.join(f"{k}:{med(w,k,arm,m)/med(w,k,'base',m):.4f}({sum(d[w,k,arm][r][m]>d[w,k,'base'][r][m] for r in d[w,k,arm])}/{len(d[w,k,arm])})" for k in ks))
s=[sum(med(w,k,'head') for w in L)/sum(med(w,k,'base') for w in L) for k in range(8)]; print('lua sum',' '.join('%.4f'%x for x in s),'geo %.4f'%math.exp(T.mean(map(math.log,s))))
R=range(100,148); s=[sum(med(w,k,'head') for w in L)/sum(med(w,k,'base') for w in L) for k in R]
print('random: mean ratio %.4f se %.4f  min %.4f max %.4f  over 1: %d of 48'%(T.mean(s),T.stdev(s)/48**.5,min(s),max(s),sum(x>1 for x in s)))
only=[0,0]
for w in L:
    t={a:[med(w,k,a) for k in R] for a in('base','head')}; g={a:T.median(t[a]) for a in t}; q=[x/y for x,y in zip(t['head'],t['base'])]
    sl={a:[x>1.03*g[a] for x in t[a]] for a in t}
    for x,y in zip(sl['base'],sl['head']): only[0]+=x and not y; only[1]+=y and not x
    print(f"{w:10} ratio {T.mean(q):.4f} se {T.stdev(q)/48**.5:.4f} max {max(q):.4f} min {min(q):.4f} | slow base {sum(sl['base'])} head {sum(sl['head'])} | worst/median base {max(t['base'])/g['base']:.4f} head {max(t['head'])/g['head']:.4f} | medians {g['base']:.2f} {g['head']:.2f}")
n=sum(only); p=min(1,2*sum(math.comb(n,i) for i in range(min(only)+1))/2**n) if n else 1
print('slow in one arm only: base',only[0],'head',only[1],'p %.3f'%p)
