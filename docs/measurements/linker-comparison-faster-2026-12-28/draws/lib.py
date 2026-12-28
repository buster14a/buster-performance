import re,glob,os,math,numpy as np
INPUT_BLOCK={'hello_pie':10,'hello_static':10,'sqlite_o':10,'sqlite_g':10,'raddbg':10}
LONG=set("sqlite_g-default synth_o-default synth_g-default buster_self-default synthcpp_o-default synthcpp_g-default text-buster_self text-synthcpp_g fde-buster_self letter-synth_o letter-buster_self letter-synthcpp_g shared-synth_o grown-synth_o".split())
def is_relink(row): return row.split('-')[0] in ('text','fde','letter','shared','constant','grown')
def block(row): return 4 if is_relink(row) else INPUT_BLOCK.get(row.split('-')[0],1)
def interval(v):
    v=np.sort(np.asarray(v,float)); n=len(v)
    if n<2: return v[0],-np.inf,np.inf
    cut=n//5; left=n-2*cut; lo=v[cut]; hi=v[n-1-cut]; mid=v[cut:cut+left]
    s=mid.sum(); mean=(s+cut*(lo+hi))/n
    sq=cut*((lo-mean)**2+(hi-mean)**2)+((mid-mean)**2).sum()
    f=left-1
    reach=(1.96+2.4/f+3/(f*f))*math.sqrt(sq/(n-1))*math.sqrt(n)/left if f>0 else np.inf
    m=s/left
    return m,m-reach,m+reach
def read(path,relink):
    r={}
    for l in open(path):
        if l.startswith('sample'):
            a=re.findall(r'=(\d+)',l); r.setdefault(int(a[0]),{})[int(a[1])]=int(a[2])
        elif l.startswith('daemon'):
            m=re.match(r'daemon round=(\d+) run=(\d+) .*wall_ns=(.*)',l)
            w=np.log([int(x) for x in m.group(3).split(',')]); r.setdefault(int(m.group(1)),{})[int(m.group(2))]=interval(w)[0]
    n=len(r); 
    if n==0: return None
    if relink: arms=np.array([[r[i][a] for a in range(4)] for i in range(n)])
    else: arms=np.array([[np.mean([math.log(r[i][a*4+p]) for p in range(4)]) for a in range(4)] for i in range(n)])
    return arms # log times, rounds x arms (main, head, main, head)
def load(d):
    out={}
    for f in glob.glob(d+'/raw/*.raw'):
        b=os.path.basename(f)[:-4]; row,h=b.rsplit('-',1)
        a=read(f,is_relink(row))
        if a is not None: out.setdefault(row,{})[int(h)]=a
    return {k:[v[i] for i in sorted(v)] for k,v in out.items()}
HEAD=lambda a:.5*(a[:,1]+a[:,3])-.5*(a[:,0]+a[:,2])
MA=lambda a:a[:,2]-a[:,0]
HA=lambda a:a[:,3]-a[:,1]
T={2:12.706,3:4.303,4:3.182,5:2.776,6:2.571,7:2.447,8:2.365,9:2.306,10:2.262,11:2.228,12:2.201,13:2.179,14:2.160,15:2.145,16:2.131,18:2.110,20:2.093,24:2.069}
def blocks(vals,b):
    n=len(vals); out=[]; i=0
    while i<n:
        j=i+b if n-i>=2*b else n
        out.append(interval(vals[i:j])[0]); i=j
    return out
def ask(cells,b,f=HEAD):
    vs=[f(c) for c in cells]
    m,lo,hi=interval(np.concatenate(vs))
    bl=[x for v in vs for x in blocks(v,b)]
    m2,lo2,hi2=interval(bl); lo=min(lo,lo2); hi=max(hi,hi2)
    k=len(vs)
    if k>1:
        h=np.array([interval(v)[0] for v in vs]); q=T[k]*h.std(ddof=1)/math.sqrt(k)
        lo=min(lo,h.mean()-q); hi=max(hi,h.mean()+q)
    else: lo,hi=-np.inf,np.inf
    return m,lo,hi,len(bl)
