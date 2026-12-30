# vecfuzz.py SEED SECONDS BASE NEW [-O2]: vector expressions, one function each, 40 a file: which are refused, against base and clang, and the objects of the rest
import sys,random,subprocess,re,time,os,hashlib,collections,tempfile
S='/tmp/claude-0/s/848741719886/scratchpad/'; R=random.Random(int(sys.argv[1])); secs=float(sys.argv[2]); base,new=sys.argv[3:5]; O2='-O2' in sys.argv
T=tempfile.mkdtemp(dir='/dev/shm',prefix='vf-')
HEAD='typedef int V __attribute__((vector_size(16)));\ntypedef signed char B __attribute__((vector_size(16)));\ntypedef float F __attribute__((vector_size(16)));\ntypedef unsigned long L __attribute__((vector_size(16)));\nstruct K { V v; int n; B b; }; enum { E = 7, BIG = 100000 }; int g(int); V gv(V, int); extern V ge;\n'
n=[0]
def scalar(d):
    n[0]+=1; k=n[0]
    return R.choice(['3','300','-1','1.5','0.5f','100000','5000000000l','E','BIG','i','c','d',"'a'",'(int)sizeof(struct S%d { int x; char y[3]; })'%k,'(char)sizeof(enum { Q%d = 3 })'%k,'({ int t = 3; t; })','({ struct W%d { int w; } s = { 4 }; s.w; })'%k,'(1 ? 3 : 4)','(i ? 2 : 300)','k->n','g(i)','sizeof(int)','(__typeof__(i))3','((struct X%d { int m; }){ 5 }).m'%k,'({ V w = a; w = w + 1; w[0]; })','a[i & 3]','__builtin_inf()','(i, 3)','__builtin_choose_expr(1, 3, a)','(signed char)300','+3','~0','!i','-(-3)','(__typeof__(a + 1)){ 1 }[0]'] if d<3 else ['3','i','300'])
def vec(d):
    if d>2 or R.random()<.35: return R.choice(['a','b','k->v','(*p)','(V){ 1, i, 3 }','gv(a, i)','ge','({ V w = b; w; })','(__typeof__(a))b','*(__typeof__(a)*)(void*)p','*(V*)p','(a)','gv(b, 1)[0] ? a : b' if 0 else 'a','(V)(L)a','((struct Z%d { V z; }){ a }).z'%(n.__setitem__(0,n[0]+1) or n[0]),'__builtin_choose_expr(1, a, 0)','-a','~b','p[1]','(p + i)[0]'])
    op=R.choice(['+','-','*','/','%','&','|','^','<<','>>','==','<','>=','!='])
    m=R.random(); x,y=(vec(d+1),scalar(d+1)) if m<.45 else (scalar(d+1),vec(d+1)) if m<.7 else (vec(d+1),vec(d+1))
    return '(%s %s %s)'%(x,op,y) if R.random()<.6 else '%s %s %s'%(x,op,y)
def fn(j):
    e=vec(0); s=scalar(1); sh=R.randrange(12); q='V f%d(V a, V b, V* p, struct K* k, int i, char c, double d) { '%j
    return q+['return %s;'%e,'V r = %s; return r;'%e,'V r; r = %s; return r;'%e,'a = %s, b = b + 1; return a;'%e,'for (V w = %s; i < 3; i++, w = w + 2) { a = w; } return a;'%e,'if (i) return %s; return a;'%e,'*p = %s; return *p;'%e,'return gv(%s, %s);'%(e,s),'a += %s; return a;'%s,'*(__typeof__(%s)*)(void*)p = %s; return a;'%(e,e) if 'struct' not in e and 'enum' not in e else 'return %s;'%e,'__typeof__(%s) r = a; return r;'%e,'{ V r[2] = { %s, a }; return r[i]; }'%e][sh]+' }\n'
F=T+'/u.c'
def lines(cmd): 
    r=subprocess.run(cmd+['-w','-c',F,'-o',T+'/o.o'],capture_output=True,text=True,errors='replace'); return r
def refused(drv,fns):
    # each function alone behind the head, in one batch run per function
    out=[]
    for f in fns:
        open(F,'w').write(HEAD+f); r=lines(drv); out.append((r.returncode,r.stderr.split('\n')[0][-110:],hashlib.md5(open(T+'/o.o','rb').read()).hexdigest() if r.returncode==0 else ''))
    return out
drv=lambda d:[S+d+'/buster-opt','--wf-opt','-O2'] if O2 else [S+d+'/buster-cc']
C=collections.Counter(); t=time.time(); shown=0; N=0
while time.time()-t<secs:
    fns=[fn(j) for j in range(40)]; N+=40
    b,x=refused(drv(base),fns),refused(drv(new),fns)
    for f,p,q in zip(fns,b,x):
        if (p[0]==0)!=(q[0]==0) or p[2]!=q[2]:
            open(F,'w').write(HEAD+f); c=subprocess.run(['clang','-std=gnu17','-w','-c',F,'-o',T+'/c.o'],capture_output=True).returncode==0
            key='clang %s base %s new %s%s'%('ok' if c else 'refuses',p[0],q[0],' OBJECT' if p[0]==q[0]==0 else ''); C[key]+=1
            if C[key]<=5: print(key,'|',f.strip()[62:],'|',p[1] or q[1])
        else: C['same, rc %d'%(q[0])]+=1
print(sys.argv[1],N,dict(C)); subprocess.run(['rm','-rf',T])
