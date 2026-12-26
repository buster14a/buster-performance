# places.py A B [CORPUS,...]: for each integer or pointer over a call its prices and its place, from two drivers. A and B: DRIVER or 'NAME=VALUE ... DRIVER'
import sys,os,subprocess,collections,concurrent.futures as cf
from units import units
F=['slot','loads back','last loads','stores','place']
def split(x):
    p=x.split(); return p[-1],dict(q.split('=',1) for q in p[:-1])
A,B=split(sys.argv[1]),split(sys.argv[2]); which=set(sys.argv[3].split(',')) if len(sys.argv)>3 else None
def run(d,u):
    c,cwd,fl,f=u; e=dict(os.environ,WF_PROTO_PLACES='1',**d[1])
    r=subprocess.run([d[0],'-O2','--opt-verify']+fl+['-c',f,'-o','/dev/null'],cwd=cwd,capture_output=True,text=True,env=e,errors='replace')
    out={}
    for l in r.stderr.split('\n'):
        p=l.split()
        if len(p)>1 and p[0]=='X': X.append((f,l))
        if len(p)==8 and p[0]=='P' and p[6]!='0': out[(int(p[1]),int(p[2]))]=[int(x) for x in p[3:]]
    return r.returncode,out,r.stderr
def one(u):
    a,b=run(A,u),run(B,u); return u,a,b
X=[]; T=collections.Counter(); D=collections.Counter(); shown=0; bad=0; fn=set()
with cf.ThreadPoolExecutor(4) as ex:
    for u,(ra,a,ea),(rb,b,eb) in ex.map(one,units(which)):
        T[u[0]+' units']+=1; T[u[0]+' values']+=len(a); 
        if ra!=rb: bad+=1; print('exit',ra,rb,u[3],(ea if ra else eb)[:200])
        if ra or rb: T[u[0]+' refused']+=1
        for k in sorted(set(a)|set(b)):
            x,y=a.get(k),b.get(k)
            if x!=y:
                T[u[0]+' differ']+=1; fn.add((u[3],k[0]))
                if x is None or y is None: D['only in one']+=1
                else:
                    for i in range(5): D[F[i]]+=x[i]!=y[i]
                if shown<12: shown+=1; print(u[3].split('/')[-1],'function',k[0],'value',k[1],'A',x,'B',y)
print('pass and walk differ:',len(X),X[:4]); print(dict(T)); print('differences by field:',dict(D),'in functions:',len(fn)); sys.exit(1 if D or bad else 0)
