# join.py WT... -- EXE CG... : executed counts of each block (callgrind, by instruction) against B2's static weights
import sys,subprocess,collections,math
a=sys.argv[1:]; k=a.index('--'); wts=a[:k]; exe=a[k+1]; cgs=a[k+2:]
sym={}
for l in subprocess.run(['nm',exe],capture_output=True,text=True).stdout.split('\n'):
    f=l.split()
    if len(f)==3 and f[1] in 'tT': sym.setdefault(f[2],[]).append(int(f[0],16))
count=collections.Counter()
for cg in cgs:
    addr=0; skip=False
    for l in open(cg):
        if l.startswith('calls='): skip=True; continue
        c=l[0]
        if c=='0' or c in '+-*':
            f=l.split()
            t=f[0]
            if t=='*': pass
            elif t[0]=='+': addr+=int(t[1:],0)
            elif t[0]=='-': addr-=int(t[1:],0)
            else: addr=int(t,0)
            if skip: skip=False; continue
            count[addr]+=int(f[-1])
fn={}; cur=None
for w in wts:
    for l in open(w):
        f=l.split()
        if f[0]=='F': cur=(f[1],int(f[2]),[]); fn.setdefault(f[1],cur) ; cur=cur
        else: cur[2].append([int(x) for x in f[1:]])
def spear(x,y):
    def rk(v):
        s=sorted(range(len(v)),key=lambda i:v[i]); r=[0]*len(v); i=0
        while i<len(s):
            j=i
            while j+1<len(s) and v[s[j+1]]==v[s[i]]: j+=1
            for q in range(i,j+1): r[s[q]]=(i+j)/2
            i=j+1
        return r
    a,b=rk(x),rk(y); n=len(x); ma=sum(a)/n; mb=sum(b)/n
    c=sum((p-ma)*(q-mb) for p,q in zip(a,b)); d=math.sqrt(sum((p-ma)**2 for p in a)*sum((q-mb)**2 for q in b))
    return c/d if d else float('nan')
rows=[]
for name,(n,size,blocks) in fn.items():
    if name not in sym or len(sym[name])!=1 or len(blocks)<3: continue
    base=sym[name][0]
    ex=[]; ord_=sorted(blocks,key=lambda b:b[1]); 
    tot=0
    for i,b in enumerate(blocks):
        ex.append(count.get(base+b[1],0))
    for o in range(size): pass
    ins=sum(e*b[6] for e,b in zip(ex,blocks))
    if ins==0: continue
    depth=[10**min(b[2],4) for b in blocks]
    fan=[d*b[3]/65536 for d,b in zip(depth,blocks)]
    dynsp=sum(e*(b[4]+b[5]) for e,b in zip(ex,blocks))
    # pairs ordered as executed, each pair weighed by how much its counts differ
    good=[0,0,0]; allw=0
    idx=[i for i in range(len(blocks))]
    if len(idx)>1500: idx=sorted(idx,key=lambda i:-ex[i])[:1500]
    for x in range(len(idx)):
        for y in range(x):
            i,j=idx[x],idx[y]; d=ex[i]-ex[j]
            if d==0: continue
            w=abs(d); allw+=w
            for q,s in enumerate((depth,fan)):
                v=s[i]-s[j]; good[q]+= w if v*d>0 else w/2 if v==0 else 0
    rows.append((ins,name,len(blocks),max(b[2] for b in blocks),spear(depth,ex),spear(fan,ex),good[0]/allw if allw else 1,good[1]/allw if allw else 1,dynsp/ins))
rows.sort(reverse=True); T=sum(r[0] for r in rows)
print('function blocks depth  rank corr: depth fan-out  pairs right: depth fan-out  spill ops/ops  share')
for r in rows[:14]: print(f"{r[1]:28s} {r[2]:5d} {r[3]:2d}   {r[4]:6.2f} {r[5]:6.2f}   {r[6]:6.3f} {r[7]:6.3f}   {r[8]:6.3f}  {r[0]/T:6.3f}")
print('all, by executed ops:', ' '.join('%.3f'%(sum(r[0]*r[q] for r in rows if r[q]==r[q])/sum(r[0] for r in rows if r[q]==r[q])) for q in (4,5,6,7,8)), len(rows))
