import sys,re,collections
D='/tmp/is/isamp.'; a,b=sys.argv[1:3]; N=int(sys.argv[3]) if len(sys.argv)>3 else 16
def load(x,u):
    d=collections.Counter()
    for l in open('%s%s.%s.txt'%(D,x,u)):
        m=re.match(r'\s*[\d.]+%\s+(\d+)\s+\[(.)\]\s+(\S+)',l)
        if m and m.group(2)=='.': d[m.group(3)]+=int(m.group(1))
    return d
for u in ('musl','sqlite3','lua'):
    x,y=load(a,u),load(b,u); T=sum(x.values()); print('==',u,T,sum(y.values()),'%+.3f%%'%((sum(y.values())/T-1)*100))
    for k in sorted(set(x)|set(y),key=lambda k:-abs(y[k]-x[k]))[:N]:
        d=y[k]-x[k]; print('  %+.3f%% (±%.3f) %6d %6d %s'%(d/T*100,((x[k]+y[k])**.5)/T*100,x[k],y[k],k))
