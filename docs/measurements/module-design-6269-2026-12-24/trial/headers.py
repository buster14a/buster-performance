# what each module's header has to hold, and which headers that needs
import sys,collections,fnmatch
sys.path.insert(0,'/work')
from design import *
def full_table(path='/work/buster/tools/ci/modules.txt'):
    t=open(path).read().replace('\\\n',' ').split('\n'); files={}; order=[]; area={}; moves=[]; owners=[]; outside=set(); a=None
    for l in t:
        w=l.split('#')[0].split()
        if not w: continue
        if w[0]=='area': a=w[1]
        elif w[0]=='module':
            order.append(w[1]); area[w[1]]=a
            for f in w[2:]: files[f]=w[1]
        elif w[0]=='outside': outside|=set(w[1:])
        elif w[0]=='moves':
            for x in w[3:]: moves.append((w[2],x,w[1]))
        elif w[0]=='owner':
            for x in w[2:]: owners.append((x,w[1]))
    return files,order,area,moves,owners,outside
files,order,area,moves,owners,outside=full_table()
mv=collections.defaultdict(list)
for f,p,m in moves: mv[f].append((p,m))
cache={}
def home(f,n):
    k=(f,n)
    if k not in cache:
        m=files.get(f)
        for p,x in mv.get(f,()):
            if n!='-' and fnmatch.fnmatchcase(n,p): m=x
        cache[k]=m
    return cache[k]
def analyse(programs):
    R=[r for r in load() if r[0] in programs]
    # nodes: definitions (file,name); an edge for each use inside a definition
    E=collections.defaultdict(set); K={}
    for (p,uf,ln,uk,ui,tf,ik,it,k,a,n) in R:
        t=(tf,it if it!='-' else n); u=(uf,ui)
        K[t]=ik if ik!='-' else k; K.setdefault(u,uk)
        if t!=u: E[u].add((t,k))
    # a function's declaration is enough for its users; everything else has to be in the header with all that it needs
    H=collections.defaultdict(set)
    work=[]
    for u,ts in E.items():
        mu=home(*u)
        for t,k in ts:
            mt=home(*t)
            if mu!=mt and mt: work.append(t)
    seen=set()
    while work:
        t=work.pop()
        if t in seen: continue
        seen.add(t); H[home(*t)].add(t)
        if K.get(t) in('type','macro','inline'):
            for x,k in E.get(t,()):
                if x not in seen: work.append(x)
    return R,E,K,H
if __name__=='__main__':
    for ps in (['buster-wf-cc'],['buster-wf-opt'],['buster-wf-cxx'],['buster-ld'],['buster-wf']):
        R,E,K,H=analyse(ps); dep=collections.defaultdict(lambda: collections.defaultdict(set))
        for m,ts in H.items():
            for t in ts:
                ins=E.get(t,()) if K.get(t) in('type','macro','inline') else ()
                for x,k in ins:
                    mx=home(*x)
                    if mx and mx!=m: dep[m][mx].add((t[1],x[1]))
        pos={m:i for i,m in enumerate(order)}
        print('==',ps[0],{m:len(H[m]) for m in order if m in H})
        for m in order:
            for x in dep[m]:
                if pos[x]>pos[m]: print('   header of %s needs %s: %s'%(m,x,sorted(dep[m][x])[:4]))
