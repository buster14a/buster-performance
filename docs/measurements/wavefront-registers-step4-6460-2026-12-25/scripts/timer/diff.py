# diff.py BASE HEAD: K cycles a round by function of two sampled trees
import sys,subprocess,collections,bisect
def load(n):
    B='/dev/shm/smp-%s/build/smp'%n; L=open('/dev/shm/smp-%s/s.all'%n).read().split('\n'); ms=float(L[0].split()[1]); A=collections.Counter(int(x,16) for x in L[1:] if x); N=sum(A.values())
    syms=sorted((int(a,16),m) for a,t,m in (x.split() for x in subprocess.run(['nm',B],capture_output=True,text=True).stdout.splitlines() if len(x.split())==3) if t in 'tT'); K=[s[0] for s in syms]; C=collections.Counter()
    for a,c in A.items(): C[syms[bisect.bisect_right(K,a)-1][1]]+=c*ms*2600/N
    return C
a,b=load(sys.argv[1]),load(sys.argv[2]); print('%-44s %9.0f %9.0f %+8.0f'%('all, K cycles a round',sum(a.values()),sum(b.values()),sum(b.values())-sum(a.values())))
for n in sorted(set(a)|set(b),key=lambda n:-abs(b[n]-a[n]))[:40]: print('%-44s %9.0f %9.0f %+8.0f'%(n,a[n],b[n],b[n]-a[n]))
