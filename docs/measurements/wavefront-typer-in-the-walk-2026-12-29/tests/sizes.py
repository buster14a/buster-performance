import random,subprocess
from concurrent.futures import ThreadPoolExecutor
R=random.Random(7)
D=['sizeof(struct S%d { int x; char y[3]; })','sizeof(enum { A%d = 3 })','sizeof(union U%d { long l; char c; })','(int)sizeof(struct S%d { int a[sizeof(struct T%d { char c; })]; })','_Alignof(struct S%d { long q; })','sizeof(struct { int z%d; })','((struct S%d { int m; }){ 3 }).m','__builtin_offsetof(struct { char c%d; int d; }, d)','sizeof(__typeof__(struct S%d { int x; }))']
L=['n','g(1)','g(n)','3','sizeof(n)','(n ? 1 : 2)','v[n]','*v','st->k','1.5','nowhere','g(nowhere)','v','st','sizeof(nowhere)','(long)n','E','(int)1.5','({ int q = n; q; })','n++','g','s.k']
def term(i): 
    if R.random()<.45:
        d=R.choice(D); return d.replace('%d',str(i))
    return R.choice(L)
def size(k): return R.choice([' + ',' * ',' - ',' , ',' | ']).join(term(k*10+j) for j in range(R.randint(1,3)))
def unit(k):
    F=['int f(int n, int* v, struct K* st, struct K s, int (*p)[%s]) { return sizeof *v; }','int f(int n, int* v, struct K* st, struct K s, int p[3][%s]) { return sizeof *v; }','int f(int n, int* v, struct K* st, struct K s, int (*p)[%s]);','int f(int n, int* v, struct K* st, struct K s, int p[%s]) { return n; }','int f(int n, int* v, struct K* st, struct K s) { int (*p)[%s]; return n; }','int f(int n, int* v, struct K* st, struct K s) { extern int h(int (*p)[%s]); return n; }']
    return 'struct K { int k; }; enum { E = 4 }; int g(int);\n'+R.choice(F)%size(k)+'\n'
U=[unit(k) for k in range(6000)]
def one(a):
    i,s=a; p='/dev/shm/us-%d.c'%(i%64); p='/dev/shm/us-%d.c'%i; open(p,'w').write(s)
    r=[subprocess.run(c+['-w','-c',p,'-o',p+'.o'],capture_output=True,text=True) for c in (['clang','-std=gnu17'],['/dev/shm/cc-ma'],['/dev/shm/cc-us'])]
    subprocess.run(['rm','-f',p,p+'.o']); return s,[x.returncode==0 for x in r],[x.stderr.split('\n')[0][:150] for x in r]
import collections
C=collections.Counter(); ex={}
with ThreadPoolExecutor(4) as e:
    for s,r,m in e.map(one,enumerate(U)): C[tuple(r)]+=1; ex.setdefault(tuple(r),[]).append((s,m))
for k,v in sorted(C.items()): print('clang %s main %s new %s: %d'%(*k,v))
for k in ((True,True,False),(True,False,False),(False,False,True),(True,False,True)):
    for s,m in ex.get(k,[])[:4]: print(k,s.split('\n')[1],m)
for k in ((False,True,True),):
    for s,m in ex.get(k,[])[:14]: print(k,s.split('\n')[1],m[0].split('error:')[-1])
