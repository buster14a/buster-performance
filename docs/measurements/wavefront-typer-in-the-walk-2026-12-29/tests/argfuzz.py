# argfuzz.py SEED SECONDS BASE NEW: calls and assignments in operands of sizeof, __typeof__ and _Generic: verdicts against base and clang
import sys,random,subprocess,time,collections,tempfile
S='/tmp/claude-0/s/848741719886/scratchpad/'; R=random.Random(int(sys.argv[1])); secs=float(sys.argv[2]); base,new=sys.argv[3:5]; T=tempfile.mkdtemp(dir='/dev/shm',prefix='af-')
HEAD='struct S { int a; char *p; }; struct U { int a; }; union X { int i; float f; }; enum E { K0, K1 }; typedef int V __attribute__((vector_size(16)));\nint fi(int); int fp(int *); int fv(void *); int fs(struct S); int fc(const char *); int ff(int (*)(int)); double fd(double, int *); int fn(void); int fo(); int fe(int, ...); int fb(_Bool); int fV(V); void vv(int); int *rp(int);\n'
ARG=['i','ip','cp','vp','d','s','&s','sp','u','x','0','1','K0','K1','1 - 1','(void *)0','(int *)0','fi','&fi','fn','arr','"str"','1.5','v','b','&i','*ip','ip + 1','(char *)ip','c ? ip : 0','c ? 0 : 0','fi(1)','rp(2)','sizeof i','({ i; })','({ ip; })','(i, ip)','cip','l','sp->p','s.a','(struct S){ 1 }','ip == 0','!ip','-0','(int)1.5','ip = 0','i = 2','vv(1)','fpp','(long)ip']
FN=['fi','fp','fv','fs','fc','ff','fn','fo','fe','fb','fV','rp','fpp','(*fpp)','(fi)','(c ? fi : fi)']
LV=['i','ip','cp','vp','d','s','sp','u','c','b','fpp','v','x','*ip','s.p','sp->a','cip','l']
def expr():
    k=R.random()
    if k<.45: return '%s(%s)'%(R.choice(FN),', '.join(R.choice(ARG) for _ in range(R.choice([0,1,1,1,1,1,1,2]))))
    if k<.5: return 'fd(%s, %s)'%(R.choice(ARG),R.choice(ARG))
    if k<.9: return '%s = %s'%(R.choice(LV),R.choice(ARG))
    return '%s %s %s'%(R.choice(LV),R.choice(['+=','-=','*=','|=']),R.choice(ARG))
def fn():
    e=expr(); w=R.choice(['(int)sizeof((%s, 1))','(int)sizeof(__typeof__((%s, 1)))','_Generic((%s, 1), int: 1, default: 2)','(int)sizeof(char[sizeof((%s, 1))])','(int)_Alignof(__typeof__((%s, 1)))'])
    return 'int f(int i, int *ip, const char *cp, void *vp, double d, struct S s, struct S *sp, struct U u, union X x, char c, _Bool b, int (*fpp)(int), V v, const int *cip, long l) { int arr[3]; return %s; }\n'%(w%e),e
F=T+'/u.c'; C=collections.Counter(); t=time.time(); ex={}
def ok(c): return subprocess.run(c+['-w','-c',F,'-o',T+'/o.o'],capture_output=True,text=True)
while time.time()-t<secs:
    s,e=fn(); open(F,'w').write(HEAD+s); a,b=ok([S+base+'/buster-cc']),ok([S+new+'/buster-cc'])
    if a.returncode==b.returncode: C['same rc %d'%a.returncode]+=1; continue
    c=ok(['clang','-std=gnu17','-Wno-error','-Werror=int-conversion','-Werror=incompatible-pointer-types']) if False else subprocess.run(['clang','-std=gnu17','-pedantic-errors','-Wno-gnu','-Wno-pedantic','-fsyntax-only',F],capture_output=True,text=True)
    k='clang %s base %d new %d'%('ok' if c.returncode==0 else 'refuses',a.returncode,b.returncode); C[k]+=1; ex.setdefault(k,{}).setdefault((b.stderr or a.stderr).split('error:')[-1].strip()[:70],e)
print(sys.argv[1],dict(C))
for k in ex:
    for m,e in list(ex[k].items())[:9]: print('  ',k,'|',e,'|',m)
subprocess.run(['rm','-rf',T])
