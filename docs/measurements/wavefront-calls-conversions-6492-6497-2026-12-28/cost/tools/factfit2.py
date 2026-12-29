# factfit2.py FILE RUNS FACT.TXT ON=FLAG,... OFF=FLAG,... : as factfit.py; ON parts are there with -DFLAG, OFF parts without -DNO_FLAG. main's arms join with all parts at 0 as MAIN
import sys,re,math,collections
F,R,T=sys.argv[1],int(sys.argv[2]),sys.argv[3]; opt=dict(a.split('=') for a in sys.argv[4:]); on=[x for x in opt.get('ON','').split(',') if x]; off=[x for x in opt.get('OFF','').split(',') if x]; base=opt.get('BASE','main')
rows=[]
for l in open(T):
    f=l.split(); rows.append((f[0],f[1],set(f[2:])))
tot=collections.Counter()
for l in open(F):
    c,ip,n=l.split(); m=re.match(r'(.*)-p(\d+)-?$',c)
    if m: tot[m[1],m[2]]+=int(n)
K=200.003/R; P=('1056','2112','3168')
A=[];b=[]
for n,p,fl in rows:
    A.append([1.0]+[1.0 if '-D'+x in fl else 0.0 for x in on]+[0.0 if '-DNO_'+x in fl else 1.0 for x in off]+[float(p==q) for q in P]+[0.0]); b.append(math.log(tot[n,p]*K))
for p in ('0',)+P:
    if tot[base,p]: A.append([1.0]+[0.0]*(len(on)+len(off))+[float(p==q) for q in P]+[1.0]); b.append(math.log(tot[base,p]*K))
n=len(A[0]); G=[[sum(r[i]*r[j] for r in A) for j in range(n)] for i in range(n)]; M=[G[i][:]+[float(i==j) for j in range(n)] for i in range(n)]
for i in range(n):
    p=max(range(i,n),key=lambda r:abs(M[r][i])); M[i],M[p]=M[p],M[i]; d=M[i][i]; M[i]=[v/d for v in M[i]]
    for r in range(n):
        if r!=i: q=M[r][i]; M[r]=[a-q*c for a,c in zip(M[r],M[i])]
I=[r[n:] for r in M]; v=[sum(A[k][i]*b[k] for k in range(len(A))) for i in range(n)]; x=[sum(I[i][j]*v[j] for j in range(n)) for i in range(n)]
s=math.sqrt(sum((b[k]-sum(A[k][i]*x[i] for i in range(n)))**2 for k in range(len(A)))/(len(A)-n))
print(f'residual {s*100:.2f}%  dof {len(A)-n}  without any part {math.exp(x[0]):.0f} kcycles')
for i,q in enumerate(on+off): print(f'  {q:9s} {x[i+1]*100:+.2f}% +- {s*math.sqrt(I[i+1][i+1])*100:.2f}')
print(f'  {base:9s} {x[-1]*100:+.2f}% +- {s*math.sqrt(I[-1][-1])*100:.2f}  against the code without any part')
