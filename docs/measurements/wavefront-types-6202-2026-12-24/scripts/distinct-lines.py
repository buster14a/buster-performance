import subprocess,re,sys,collections,bisect
S='/tmp/claude-0/s/828884553907/scratchpad'
def load(b,u):
    F=[]
    for l in subprocess.run(['llvm-nm','-S','--defined-only',f'{S}/{b}/buster-wf-cc'],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==4 and p[2] in 'tT': F.append((int(p[0],16),int(p[1],16),re.sub(r'\.\d+$','',p[3])))
    F.sort(); A=[f[0] for f in F]
    L=set(); D=collections.defaultdict(set); n=0
    for l in open(f'{S}/step/s2-{b}-{u}.txt'):
        a=int(l.split()[0],16); L.add(a>>6); i=bisect.bisect_right(A,a)-1
        D[F[i][2] if i>=0 else '?'].add(a>>6)
    return L,D
a,b,u=sys.argv[1:4]
LA,DA=load(a,u); LB,DB=load(b,u)
print(u,'distinct 64-byte code lines',len(LA),'->',len(LB),f'{100*(len(LB)/len(LA)-1):+.2f}%')
k=sorted(set(DA)|set(DB),key=lambda f:-(len(DB[f])-len(DA[f])))
import signal; signal.signal(signal.SIGPIPE,signal.SIG_DFL)
print(' + ',' '.join(f'{f}:{len(DB[f])-len(DA[f]):+d}' for f in k[:40])); print(' - ',' '.join(f'{f}:{len(DB[f])-len(DA[f]):+d}' for f in k[::-1][:30]))
