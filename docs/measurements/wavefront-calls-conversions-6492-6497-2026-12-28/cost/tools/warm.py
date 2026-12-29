# warm.py DIR FILE RUNS BASE [N ARM]: thousands of cycles a run of each arm by placement, over BASE's, and ARM's functions against BASE's
import sys,subprocess,bisect,collections,re,statistics as st
D,F,runs,base=sys.argv[1],sys.argv[2],int(sys.argv[3]),sys.argv[4]; t=collections.defaultdict(collections.Counter)
for l in open(F):
    c,ip,n=l.split()
    if re.search(r'-p\d+$',c): t[c][int(ip,16)]+=int(n)
K=200.003/runs; names=sorted({c.rsplit('-p',1)[0] for c in t}); ps=sorted({int(c.rsplit('-p',1)[1]) for c in t})
tot=lambda c:sum(t[c].values())*K
for a in names: r=[tot(f'{a}-p{p}')/tot(f'{base}-p{p}') for p in ps]; print(f'{a:9s}',' '.join(f'{tot(f"{a}-p{p}"):9.0f}' for p in ps),' ',' '.join(f'{x:.4f}' for x in r),f' mean {st.mean(r):.4f}')
def fold(a):
    m=collections.Counter()
    for p in ps:
        c=f'{a}-p{p}'; s=[]
        for x in subprocess.run(['nm','-n',f'{D}/{c}'],capture_output=True,text=True).stdout.split('\n'):
            f=x.split()
            if len(f)==3 and f[1] in 'tTwW': s.append((int(f[0],16),f[2].split('.')[0]))
        k=[x[0] for x in s]
        for ip,n in t[c].items(): m['[kernel]' if ip>>47 else s[bisect.bisect_right(k,ip)-1][1]]+=n*K/len(ps)
    return m
if len(sys.argv)>5:
    A,B=fold(base),fold(sys.argv[6])
    for f in sorted(set(A)|set(B),key=lambda f:-abs(B[f]-A[f]))[:int(sys.argv[5])]: print(f'{A[f]:9.1f} {B[f]:9.1f} {B[f]-A[f]:+8.1f}  {f}')
