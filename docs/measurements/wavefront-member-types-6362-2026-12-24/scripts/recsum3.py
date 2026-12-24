import gzip,sys,subprocess,bisect,re,collections
D=sys.argv[2]
def syms(b):
    t=[]
    for l in subprocess.run(['nm','-n',b],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==3 and p[1] in 'tTwWi': t.append((int(p[0],16),re.sub(r'\.(llvm\.)?\d+$','',p[2])))
    return [x[0] for x in t],[x[1] for x in t]
arms=sys.argv[4].split(','); sy={a.split('=')[0]:syms(a.split('=')[1]) for a in arms}; arms=[a.split('=')[0] for a in arms]
c=collections.defaultdict(lambda:collections.defaultdict(float)); q=collections.defaultdict(lambda:collections.defaultdict(float)); runs=collections.defaultdict(set)
for l in gzip.open(sys.argv[1],'rt'):
    if l[0]=='=': f=l.split(); k=(f[1],f[2]); P=int(f[4]); runs[k].add(f[3]); A,N=sy[k[0]]; continue
    n,ip=l.split(); i=bisect.bisect_right(A,int(ip,16))-1; f=N[i] if i>=0 and int(ip,16)<0x1000000 else 'outside'
    c[k][f]+=int(n)*P; q[k][f]+=int(n)*P*P
for corp in sys.argv[3].split(','):
    m=c[(arms[0],corp)]; n=len(runs[(arms[0],corp)])
    print(corp,n,'runs, total M insns',*(f'{sum(c[(a,corp)].values())/n/1e6:.3f}' for a in arms))
    for a in arms[1:]:
        h=c[(a,corp)]; print('--',a)
        for f in sorted(set(m)|set(h),key=lambda f:-abs(h.get(f,0)-m.get(f,0)))[:int(sys.argv[5])]:
            e=(q[(arms[0],corp)].get(f,0)+q[(a,corp)].get(f,0))**.5
            print(f'  {f:44}{m.get(f,0)/n/1e3:10.0f}k {(h.get(f,0)-m.get(f,0))/n/1e3:+8.0f}k  +-{e/n/1e3:.0f}k')
