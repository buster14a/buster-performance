# Random pairs and triples of one function's declarations whose lists declare tags: in a parameter's type, or only in an array's size or a __typeof__
# operand. 1 case a unit: exit codes of both drivers where clang and gcc agree. BINDIR N SEED [SHOW]
import random,subprocess,sys,tempfile,collections
from concurrent.futures import ThreadPoolExecutor
D,N,SEED=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); SHOW=int(sys.argv[4]) if len(sys.argv)>4 else 2; random.seed(SEED); W=tempfile.mkdtemp(dir='/dev/shm')
def tag(): return random.choice(['struct Z','struct Z','struct Y','union U','struct Z { int k; }','struct Y { char c[3]; }','struct { int k; }','enum E { A }','enum { B }','enum E { A = -1 }','struct Q { struct Z { int k; } z; }'])
def size():
    t=tag(); 
    if t in('struct Z','struct Y','union U'): t+=' *'
    return random.choice(['sizeof(%s)','sizeof(%s) + 1','(int)sizeof(%s)','_Alignof(%s)','(%s*)0 == 0 ? 2 : 1' if False else 'sizeof(%s)'])%t
KINDS=['int','ptr','tagp','row','fnp','tagv','typeof','pp']
def param(k,b,n):
    nm=random.choice([n,'',n+'x']) if not b else n
    if k=='int': return random.choice(['int %s','int %s','__typeof__(((struct Z { int q; } *)0)->q) %s'])%nm
    if k=='typeof': return random.choice(['unsigned long %s','__typeof__(sizeof(struct Z *)) %s','__typeof__(sizeof(struct Y { int a; })) %s','__typeof__(sizeof(int)) %s'])%nm
    if k=='ptr': return random.choice(['int *%s','int %s[]','int %s[3]','int %s['+size()+']','int %s['+size()+']'])%nm
    if k=='pp': return random.choice(['char **%s','char *%s[2]','char *%s['+size()+']'])%nm
    if k=='row': return random.choice(['int (*%s)[3]','int %s[][3]','int %s['+size()+'][3]','int %s['+size()+'][sizeof(struct Z { char c[3]; })]'])%nm
    if k=='fnp': return random.choice(['int (*%s)(int *)','int %s(int *)','int (*%s)(int ['+size()+'])','int %s(int c['+size()+'])'])%nm
    if k=='tagp': return random.choice(['struct Z *%s','struct Z *%s','struct Y *%s','struct Z { int k; } *%s','enum E { A } *%s','unsigned *%s','struct Z *%s['+size()+']'])%nm
    return random.choice(['enum E { A } %s','unsigned %s','unsigned %s','enum E %s' if False else 'unsigned int %s'])%nm
def case(i):
    n=random.randint(1,4); w=[.2,.32,.08,.12,.1,.06,.1,.1]; ks=random.choices(KINDS,w,k=n); pre=[]
    for t in('struct Z;','struct Y;','struct Z { int k; };','union U { int k; };','enum E { A };'):
        if random.random()<.12: pre.append(t)
    if 'struct Z;' in pre and 'struct Z { int k; };' in pre and random.random()<.5: pre.remove('struct Z;')
    res=random.choice(['int','int','static int','long','extern int','static inline int']); var=random.choice(['','','',', ...']); L=list(pre); m=random.randint(2,3); at=random.randint(0,m)
    for j in range(m):
        b=j==at; kk=ks
        if random.random()<.06: kk=ks[:]; kk[random.randrange(n)]=random.choice(KINDS)
        ps=', '.join(param(k,b,'p%d'%q) for q,k in enumerate(kk)); 
        if b: L.append('%s f(%s%s) { return 0; }'%(res,ps,var))
        elif random.random()<.1: L.append('int b%d(void) { extern int f(%s%s); return f != 0; }'%(j,ps,var) if 'static' not in res and res!='long' else '%s f(%s%s);'%(res,ps,var))
        elif random.random()<.08: L.append('%s f();'%res)
        else: L.append('%s f(%s%s);'%(res,ps,var))
        r=random.random()
        if r<.12: L.append('void *u%d(void) { return (void *)f; }'%j)
        elif r<.2: L.append('struct R%d { int a; struct { int b; } c; }; int s%d(struct R%d *p, struct V%d { int k; } *q);'%(j,j,j,j))
        elif r<.27: L.append('struct Z *z%d;'%j)
        elif r<.32: L.append('int w%d(int a) { struct Z { int a; } z = { a }; return z.a; }'%j)
    if 'static' in res: L.append('void *last(void) { return (void *)f; }')
    return '\n'.join(L)+'\n'
def run(c): return subprocess.run(c,capture_output=True,text=True)
def one(a):
    i,t=a; f=W+'/%d'%i; open(f+'.c','w').write(t); r=[]
    for k,c in enumerate((['clang'],['gcc'],[D+'/buster-cc'],[D+'/buster-opt','--wf-opt','-O2'])):
        q=run(c+['-std=gnu17','-w','-c',f+'.c','-o',f+'.o']); r.append((q.returncode,q.stderr.split('\n')[0][-110:]))
    return t,r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,[(i,case(i)) for i in range(N)]))
c=collections.Counter(); shown=collections.Counter()
for t,r in R:
    a,b=r[0][0],r[1][0]
    if a!=b: c['differ']+=1; continue
    v='valid' if a==0 else 'invalid'; c[v]+=1
    for k,n in((2,'cc'),(3,'opt')):
        if r[k][0]!=a and not(a and r[k][0]==1):
            c['%s wrong on %s'%(n,v)]+=1
            if shown[v]<SHOW and n=='cc': shown[v]+=1; print('---',v,r[0][1],'| ours:',r[k][1]); print(t)
print(N,dict(c)); import shutil; shutil.rmtree(W,True)
