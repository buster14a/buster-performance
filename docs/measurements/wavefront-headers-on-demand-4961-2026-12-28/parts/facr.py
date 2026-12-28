# facr.py DESIGN FILE...: each part's effect on cycles from the factorial runs: how much slower without it, with a 90% interval by drawing arms
import sys,collections,random,statistics as st,math
des={}
for l in open(sys.argv[1]): p=l.split(); des[p[0]]={x[5:] for x in p[1:]}
parts=sorted({x for v in des.values() for x in v}); G=collections.OrderedDict()
for fi,f in enumerate(sys.argv[2:]):
    for l in open(f):
        p=l.split()
        if len(p)==11: G.setdefault((fi,p[1],p[0]),[]).append((p[2],(fi,int(p[3])),[float(x) for x in p[4:]]))
F={'cycles':lambda x:x[1]+x[2],'user':lambda x:x[1],'kernel':lambda x:x[2],'wall':lambda x:x[0],'ins':lambda x:x[3],'mispredicts':lambda x:x[4],'l1i':lambda x:x[5]}
corp=list(dict.fromkeys(k[2] for k in G)); D=collections.defaultdict(list)
for (fi,r,c),v in G.items():
    for n,g in F.items():
        m=st.median(g(x[2]) for x in v)
        for a,k,x in v: D[(n,c,a,k)].append(math.log(g(x)/m))
M=collections.defaultdict(list)
for (n,c,a,k),v in D.items(): M[(n,c,a)].append(st.median(v))
arm={k:st.mean(v) for k,v in M.items()}
def solve(A,b):
    n=len(b); A=[r[:]+[b[i]] for i,r in enumerate(A)]
    for i in range(n):
        p=max(range(i,n),key=lambda r:abs(A[r][i])); A[i],A[p]=A[p],A[i]
        for r in range(n):
            if r!=i and A[r][i]: q=A[r][i]/A[i][i]; A[r]=[x-q*y for x,y in zip(A[r],A[i])]
    return [A[i][n]/A[i][i] for i in range(n)]
def fit(y): # least squares: y ~ 1 + parts
    X=[[1.0]+[1.0 if p in des[a] and not (p=='plain' and 'relas' in des[a]) else 0.0 for p in parts] for a in y]; Y=list(y.values()); n=len(X[0])
    return solve([[sum(x[i]*x[j] for x in X) for j in range(n)] for i in range(n)],[sum(x[i]*t for x,t in zip(X,Y)) for i in range(n)]),X,Y
def inv(X):
    n=len(X[0]); A=[[sum(x[i]*x[j] for x in X) for j in range(n)] for i in range(n)]; return [solve(A,[1.0 if i==j else 0.0 for i in range(n)])[j] for j in range(n)]
for n in ('cycles','user','ins','mispredicts','l1i'):
    print('%-9s'%n+''.join('%-15s'%c for c in corp)+'all'); R={}
    for c in corp+['all']:
        y={a:(arm[(n,c,a)] if c!='all' else st.mean(arm[(n,k,a)] for k in corp)) for a in des if (n,corp[0],a) in arm}
        b,X,Y=fit(y); e=[t-sum(p*q for p,q in zip(b,x)) for x,t in zip(X,Y)]; s2=sum(t*t for t in e)/max(1,len(Y)-len(b)); d=inv(X); R[c]=(b,[math.sqrt(s2*v) for v in d])
    for i,p in enumerate(parts): print('%-9s'%p+''.join('%+.2f%% ±%.2f   '%(100*R[c][0][i+1],100*1.7*R[c][1][i+1]) for c in corp+['all']))
    ref=[a for a in dict.fromkeys(k[2] for k in arm) if a not in des]
    for a in ref: print('%-9s'%a+''.join('%+.2f%%         '%(100*((arm[(n,c,a)] if c!='all' else st.mean(arm[(n,k,a)] for k in corp))-R[c][0][0])) for c in corp+['all']))
