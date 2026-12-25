# uins.py A DRIVER_A B DRIVER_B CORPUS: instructions by function, B less A
import subprocess,sys,re,bisect,collections
S='/tmp/claude-0/s/828884553907/scratchpad/step/'
def load(t,d,u):
    F=[]
    for l in subprocess.run(['nm','-S','--defined-only',d],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==4 and p[2] in 'tT': F.append((int(p[0],16),re.sub(r'\.\d+$','',p[3])))
    F.sort(); A=[f[0] for f in F]; D=collections.Counter()
    for l in open(f'{S}v-{t}-{u}.txt'):
        a,n=l.split()[:2]; i=bisect.bisect_right(A,int(a,16))-1; D[F[i][1] if i>=0 else '?']+=int(n)
    return D
a,da,b,db,u=sys.argv[1:6]; A=load(a,da,u); B=load(b,db,u); ta=sum(A.values()); tb=sum(B.values())
print(u,'instructions',ta,'->',tb,'%+.2f%%'%(100*(tb/ta-1))); k=sorted(set(A)|set(B),key=lambda f:-(B[f]-A[f]))
print('+',' '.join(f'{f}:{B[f]-A[f]:+d}' for f in k[:32])); print('-',' '.join(f'{f}:{B[f]-A[f]:+d}' for f in k[::-1][:24]))
