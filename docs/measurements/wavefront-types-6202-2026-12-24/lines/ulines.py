# ulines.py A DRIVER_A B DRIVER_B CORPUS: distinct 64-byte code lines per unit, summed over the units, by function
import subprocess,sys,re,bisect,collections
S='/tmp/claude-0/s/828884553907/scratchpad/step/'
def load(t,d,u):
    F=[]
    for l in subprocess.run(['nm','-S','--defined-only',d],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==4 and p[2] in 'tT': F.append((int(p[0],16),int(p[1],16),re.sub(r'\.\d+$','',p[3])))
    F.sort(); A=[f[0] for f in F]; L={}
    for l in open(f'{S}u-{t}-{u}.txt.lines'): a,n=l.split(); L[int(a,16)]=int(n)
    at=collections.defaultdict(set)
    for l in open(f'{S}u-{t}-{u}.txt'):
        a=int(l.split()[0],16); i=bisect.bisect_right(A,a)-1; at[a>>6].add(F[i][2] if i>=0 else '?')
    D=collections.Counter()
    for k,n in L.items():
        for f in at[k]: D[f]+=n/len(at[k])
    return L,D
a,da,b,db,u=sys.argv[1:6]; LA,DA=load(a,da,u); LB,DB=load(b,db,u); N=max(LA.values())
print(u,'units',N,'lines a unit %.1f -> %.1f (%+.2f%%)'%(sum(LA.values())/N,sum(LB.values())/N,100*(sum(LB.values())/sum(LA.values())-1)))
k=sorted(set(DA)|set(DB),key=lambda f:-(DB[f]-DA[f]))
print('+',' '.join(f'{f}:{(DB[f]-DA[f])/N:+.1f}' for f in k[:45])); print('-',' '.join(f'{f}:{(DB[f]-DA[f])/N:+.1f}' for f in k[::-1][:35]))
