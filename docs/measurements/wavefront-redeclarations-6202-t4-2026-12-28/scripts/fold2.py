import sys,subprocess,bisect,collections
# fold2.py DIR EVENTFILE RUNS N BASE HEAD: averages over the placements of two arms
D,F,runs,N,A,B=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),sys.argv[5],sys.argv[6]
P=[0,1056,2112,3168]; sym={}
t=collections.defaultdict(collections.Counter)
for a in (A,B):
    for p in P:
        l=[]
        for x in subprocess.run(['nm','-n','%s/%s-p%d'%(D,a,p)],capture_output=True,text=True).stdout.split('\n'):
            f=x.split()
            if len(f)==3 and f[1] in 'tTwW': l.append((int(f[0],16),f[2].split('.')[0]))
        sym['%s-p%d'%(a,p)]=([x[0] for x in l],[x[1] for x in l])
for l in open(F):
    c,ip,n=l.split()
    if c not in sym: continue
    ip=int(ip,16); k,v=sym[c]; i=bisect.bisect_right(k,ip)-1
    t[c]['[kernel]' if ip>>47 else v[i]]+=int(n)
S=200.003/runs
for p in P:
    a,b=sum(t['%s-p%d'%(A,p)].values()),sum(t['%s-p%d'%(B,p)].values()); print('p%-5d %9.0f %9.0f  %.4f'%(p,a*S,b*S,b/a))
m={a:collections.Counter() for a in (A,B)}
for a in m:
    for p in P: m[a].update(t['%s-p%d'%(a,p)])
S/=4; ta,tb=sum(m[A].values())*S,sum(m[B].values())*S
print('mean %.0f %.0f ratio %.4f'%(ta,tb,tb/ta))
names=set(sym[A+'-p0'][1]); new=[(m[B][s]*S,s) for s in m[B] if s not in names and s!='[kernel]']
print('new functions %.0f:'%sum(x[0] for x in new),', '.join('%s %.0f'%(s,x) for x,s in sorted(new,reverse=True)[:9]))
for s in sorted(set(m[A])|set(m[B]),key=lambda s:-abs(m[B][s]-m[A][s]))[:N]: print('%9.1f %9.1f %+8.1f  %s'%(m[A][s]*S,m[B][s]*S,(m[B][s]-m[A][s])*S,s))
