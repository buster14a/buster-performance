# ubytes.py A DRIVER_A B DRIVER_B CORPUS: 8-byte pieces of code that run in a unit, in 64-byte lines' worth, by function
import subprocess,sys,re,bisect,collections
S='/tmp/claude-0/s/828884553907/scratchpad/step/'
def load(t,d,u):
    F=[]
    for l in subprocess.run(['nm','-S','--defined-only',d],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==4 and p[2] in 'tT': F.append((int(p[0],16),re.sub(r'\.\d+$','',p[3])))
    F.sort(); A=[f[0] for f in F]; D=collections.Counter(); m=0
    for l in open(f'{S}v-{t}-{u}.txt.lines'):
        a,n=l.split(); i=bisect.bisect_right(A,int(a,16)*8+7)-1; D[F[i][1] if i>=0 else '?']+=int(n)/8; m=max(m,int(n))
    return D,m
a,da,b,db,u=sys.argv[1:6]; (A,N),(B,_)=load(a,da,u),load(b,db,u); ta=sum(A.values()); tb=sum(B.values())
print(u,'units',N,'lines worth a unit %.1f -> %.1f (%+.2f%%)'%(ta/N,tb/N,100*(tb/ta-1))); k=sorted(set(A)|set(B),key=lambda f:-(B[f]-A[f]))
print('+',' '.join(f'{f}:{(B[f]-A[f])/N:+.2f}' for f in k[:60])); print('-',' '.join(f'{f}:{(B[f]-A[f])/N:+.2f}' for f in k[::-1][:36]))
