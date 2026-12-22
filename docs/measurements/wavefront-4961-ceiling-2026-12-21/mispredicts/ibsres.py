import gzip,sys,bisect,collections
base=int(sys.argv[3],16)
syms=[]
for l in gzip.open(sys.argv[2],'rt'):
    a,t,n=l.split(); syms.append((int(a,16),n))
addr=[s[0] for s in syms]
rows=[]
for l in gzip.open(sys.argv[1],'rt'):
    r,b,m,t,t2r,c2r=l.split(); rows.append((int(r,16)-base+0x3000,int(b),int(m),int(t),int(t2r),int(c2r)))
def name(a):
    i=bisect.bisect_right(addr,a)-1
    return syms[i][1] if 0<=i and a<0x110000 else 'kernel/lib'
def q(v,p): v=sorted(v); return v[min(len(v)-1,int(p*len(v)))]
def show(tag,v):
    if v: print('%-34s n %6d  mean %6.1f  p10 %3d p25 %3d p50 %3d p75 %3d p90 %3d p99 %4d'%(tag,len(v),sum(v)/len(v),q(v,.1),q(v,.25),q(v,.5),q(v,.75),q(v,.9),q(v,.99)))
allv=[r for r in rows if r[4]>=r[5]]
show('all ops tag->complete',[r[4]-r[5] for r in allv])
show('correct branches tag->complete',[r[4]-r[5] for r in allv if r[1] and not r[2]])
show('mispredicted tag->complete',[r[4]-r[5] for r in allv if r[2]])
show('mispredicted complete->retire',[r[5] for r in allv if r[2]])
d=collections.defaultdict(list)
for r in allv:
    if r[2]: d[name(r[0])].append(r[4]-r[5])
for n,v in sorted(d.items(),key=lambda x:-len(x[1]))[:22]: show(n,v)
