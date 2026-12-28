# krs.py BINDIR N SEED: old-style definitions with 0 to 14 parameters beside prototypes, in both orders, with at most one mismatch at any place.
# Verdicts of clang and gcc against both drivers'.
import random,subprocess,sys,os,tempfile
from concurrent.futures import ThreadPoolExecutor
B,N,S=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); R=random.Random(S)
T=[('int','int'),('char','int'),('short','int'),('float','double'),('double','double'),('long','long'),('char *','char *'),('unsigned char','int'),('unsigned','unsigned')]
def case():
    n=R.choice([0,1,2,6,7,7,8,8,9,10,14]); ts=[R.choice(T) for _ in range(n)]
    ps=[t[1] for t in ts]; kind=R.choice(['same','same','one','one','one','count','raw'])
    if kind=='one' and n: i=R.randrange(n) if R.random()<.5 else n-1; ps[i]=R.choice([t[1] for t in T if t[1]!=ps[i]])
    if kind=='count': ps=ps[:-1] if n and R.random()<.5 else ps+['int']
    if kind=='raw' and n: i=R.randrange(n); ps[i]=ts[i][0]
    names=['p%d'%i for i in range(n)]
    st=R.choice(['','','static ','static inline ']); res=R.choice(['int','int','double','char *'])
    d='%s%s f(%s) %s{ return 0; }'%(st,res,', '.join(names),''.join('%s %s; '%(t[0],a) for t,a in zip(ts,names)))
    p='%s%s f(%s);'%(st,res,', '.join(ps) or 'void'); mid=R.choice(['','','','%s%s f(); '%(st,res)])
    return (d+' '+mid+p) if R.random()<.6 else (p+' '+mid+d)
D=tempfile.mkdtemp(dir='/dev/shm')
def run(k):
    i,s=k; f='%s/%d.c'%(D,i); open(f,'w').write(s+'\n')
    v=[subprocess.run(c+[f],capture_output=True).returncode for c in (['clang','-std=gnu17','-w','-fsyntax-only'],['gcc','-std=gnu17','-w','-fsyntax-only'],
       [B+'/buster-cc','-w','-o',f+'.o','-c'],[B+'/buster-opt','--wf-opt','-O2','-w','-o',f+'2.o','-c'])]
    return s,[x!=0 for x in v]
bad=n=no=split=0
with ThreadPoolExecutor(4) as ex:
    for s,v in ex.map(run,enumerate(case() for _ in range(N))):
        n+=1
        if v[0]!=v[1]:
            split+=1
            if v[2]!=v[3]: bad+=1; print('DRIVERS',v,s)
            continue
        no+=v[0]
        if v[2]!=v[0] or v[3]!=v[0]: bad+=1; print('BAD',v,s) if bad<12 else None
print(n,'cases,',split,'where clang and gcc differ,',no,'refused by both,',bad,'bad')
