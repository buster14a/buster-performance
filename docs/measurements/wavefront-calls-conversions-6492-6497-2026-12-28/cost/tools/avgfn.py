# avgfn.py DIR FILE RUNS BASE N ARMS... : average over ARMS of each function's change
import sys,re,subprocess,bisect,collections
D,F,R,base,N=sys.argv[1:6]; arms=sys.argv[6:]
t=collections.defaultdict(collections.Counter)
for l in open(F):
    c,ip,n=l.split()
    if re.search(r'-p\d+$',c): t[c][int(ip,16)]+=int(n)
K=200.003/int(R); ps=sorted({int(c.rsplit('-p',1)[1]) for c in t})
def fold(a):
    m=collections.Counter()
    for p in ps:
        c=f'{a}-p{p}'; s=[]
        for l in subprocess.run(['nm','-n',f'{D}/{c}'],capture_output=True,text=True).stdout.split('\n'):
            f=l.split()
            if len(f)==3 and f[1] in 'tTwW': s.append((int(f[0],16),f[2].split('.')[0]))
        k=[x[0] for x in s]
        for ip,n in t[c].items(): m['[kernel]' if ip>>47 else s[bisect.bisect_right(k,ip)-1][1]]+=n*K/len(ps)
    return m
B=fold(base); A=collections.Counter()
per=[fold(a) for a in arms]
for x in per:
    for f,v in x.items(): A[f]+=v/len(arms)
import statistics as st
for f in sorted(set(A)|set(B),key=lambda f:-abs(A[f]-B[f]))[:int(N)]: print(f'{B[f]:8.1f} {A[f]:8.1f} {A[f]-B[f]:+7.1f}  {" ".join(f"{x[f]-B[f]:+5.0f}" for x in per)}  {f}')
print('total',round(sum(A.values())-sum(B.values())))
