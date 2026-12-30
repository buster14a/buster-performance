# litgen.py SEED COUNT DIR...: functions with `const` objects that point into string literals, and `static` ones that get these pointers. Each comparison is
# between two ways to one literal, so C fixes its answer; clang gives it, and the texts are printed, too.
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
seed,count=int(sys.argv[1]),int(sys.argv[2]); dirs=sys.argv[3:]; W='/dev/shm/lit'; os.makedirs(W,exist_ok=True)
PRE='''int printf(const char*, ...);
struct S { const char* a; int n; const char* b; }; struct N { int k; struct S s[2]; const char* z; }; union U { const char* a; long l; };
static unsigned h = 7; static void note(int same, const char* t) { h = h * 31 + (unsigned)same; while (*t) h = h * 31 + (unsigned char)*t++; printf("%d", same); }
static const char* const gp = "global"; static const struct S gs[2] = { { "g0", 1, "g1" }, { "g2", 2, "g3" } }; static const char ga[] = "array";
static const char* pass(const char* p) { return p; }
'''
def lit(r):
    n=r.randint(0,3); t=''.join(r.choice(['a','b','xyz','\\n','\\x41" "','\\101','0123456789','q" "r','long text that takes more than one vector of 64 bytes, which has a path of its own']) for _ in range(n+1))
    return '"%s"'%t
def ptr(r,V,depth=0):
    # an address constant of char: the text, and its least length
    c=r.random()
    if V and c<.35: return r.choice(V)
    if c<.42: return r.choice(['gp','gs[1].a','gs[0].b','ga','&ga[1]'])
    if c<.5 and depth<2: return '(%s ? %s : %s)'%(r.choice(['1','0','sizeof(int) == 4']),ptr(r,V,depth+1),ptr(r,V,depth+1))
    if c<.55: return '(const char*)(%s)'%ptr(r,V,depth+1) if depth<3 else lit(r)
    if c<.62: return '&%s[0]'%lit(r)
    if c<.68: return '__func__'
    if c<.72: return '(%s + 0)'%lit(r)
    return lit(r)
def body(r,V,depth,uid):
    L=[]; V=list(V)
    for _ in range(r.randint(2,5)):
        i=uid[0]; uid[0]+=1; st=r.choice(['','','static ']); c=r.randrange(9); new=[]
        q=r.choice(['const char* const','char const* const'])
        if c<3: L.append('%s%s p%d = %s;'%(st,q,i,ptr(r,V))); new=['p%d'%i]
        elif c==3:
            n=r.randint(1,40) if r.random()<.2 else r.randint(1,4); L.append('%s%s p%d[%s] = { %s };'%(st,q,i,r.choice(['',str(n+1)]),', '.join(ptr(r,V) for _ in range(n)))); new=['p%d[%d]'%(i,r.randrange(n))]
        elif c==4: L.append('%sconst struct S p%d = { %s, %d, %s };'%(st,i,ptr(r,V),r.randrange(9),ptr(r,V))); new=['p%d.a'%i,'p%d.b'%i]
        elif c==5: L.append('%sconst struct S p%d[] = { { %s, 1, %s }, { .b = %s, .a = %s }, };'%(st,i,ptr(r,V),ptr(r,V),ptr(r,V),ptr(r,V))); new=['p%d[1].b'%i,'p%d[0].a'%i,'p%d[1].a'%i]
        elif c==6: L.append('%sconst struct N p%d = { 3, { [1] = { %s, 1, %s }, [0].a = %s, [0].b = %s }, %s };'%(st,i,ptr(r,V),ptr(r,V),ptr(r,V),ptr(r,V),ptr(r,V))); new=['p%d.s[1].b'%i,'p%d.z'%i,'p%d.s[0].a'%i]
        elif c==7: L.append('%sconst union U p%d = { %s };'%(st,i,ptr(r,V))); new=['p%d.a'%i]
        else: L.append('%s%s p%d = %s, * const p%db = %s;'%(st,q,i,ptr(r,V),i,ptr(r,V))); new=['p%d'%i,'p%db'%i]
        V+=new
        if r.random()<.75:
            v=r.choice(V); j=uid[0]; uid[0]+=1
            f=r.randrange(5)
            if f<3: L.append('{ static const char* k%d = %s; note(k%d == %s, k%d); }'%(j,v,j,v,j))
            elif f==3: L.append('static const struct S k%d = { %s, 1, %s }; note(k%d.a == %s, k%d.b); note(k%d.b == %s, k%d.a);'%(j,v,v,j,v,j,j,v,j))
            else: L.append('static const char* const k%d[] = { %s, %s, 0 }; static const char* const m%d = k%d[0]; note(m%d == %s, m%d); note(k%d[1] == k%d[1], k%d[1]);'%(j,v,lit(r),j,j,j,v,j,j,j,j))
        if depth<3 and r.random()<.3:
            k=r.randrange(6); b=body(r,V,depth+1,uid)
            L.append({0:'{ %s }',1:'if (n) { %s }',2:'if (!n) { %s }',3:'for (int i = 0; i < 2; i++) { %s }',4:'if (0) { %s }',5:'n += ({ %s 0; });'}[k]%b)
        if r.random()<.1: L.append('n += pass(%s) == %s;'%(r.choice(V),r.choice(V)) if False else 'n += pass(%s)[0];'%r.choice(V))
    return '\n  '.join(L)
def make(k):
    r=random.Random(seed*100000+k); uid=[0]; F=[]; C=[]
    for f in range(int(os.environ.get('FNS','6'))):
        F.append('%sint f%d(int n)\n{\n  %s\n  return n;\n}\n'%(r.choice(['static ','static inline ','static inline __attribute__((always_inline)) ','','__attribute__((noinline)) static ']),f,body(r,[],0,uid)))
        for _ in range(r.randint(1,2)): C.append('f%d(%d);'%(f,r.randrange(2)))
    return PRE+''.join(F)+'int main(void) { %s printf(" %%u\\n", h); return 0; }\n'%' '.join(C)
def one(k):
    p='%s/l%d_%d'%(W,seed,k); open(p+'.c','w').write(make(k)); R={}
    def run(cmd,o):
        a=subprocess.run(cmd,capture_output=True,text=True)
        if a.returncode: return 'refused %d '%a.returncode+(a.stderr.split('\n')[0] if a.stderr else '')
        b=subprocess.run(['timeout','-s','KILL','5',o],capture_output=True,text=True); return b.stdout+str(b.returncode)
    want=run(['clang','-w','-O0',p+'.c','-o',p+'.c0'],p+'.c0')
    for D in dirs:
        for name,cmd in (('cc',[D+'/buster-cc']),('O1',[D+'/buster-opt','-O1']),('O2',[D+'/buster-opt','-O2'])):
            if not os.path.exists(cmd[0]): continue
            o='%s.%s'%(p,name); a=subprocess.run(['timeout','-s','KILL','20',*cmd,'-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
            key=os.path.basename(D)+' '+name
            R[key]=run(['clang','-no-pie',o+'.o','-o',o],o) if a.returncode==0 else 'refused %d '%a.returncode+a.stderr.split('\n')[0][:140]
    if all(v==want for v in R.values()):
        for e in ('.c','.c0','.cc','.cc.o','.O1','.O1.o','.O2','.O2.o'):
            if os.path.exists(p+e): os.remove(p+e)
    return k,want,R
from collections import Counter
C=Counter(); shown=0
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    for k,want,R in ex.map(one,range(count)):
        if 'refused' in want: C['clang refuses']+=1; continue
        for n,v in R.items():
            C[n+(' right' if v==want else ' crash' if v.startswith('refused -') or v.startswith('refused 139') else ' refused' if 'refused' in v else ' WRONG')]+=1
            if v!=want and shown<int(os.environ.get('SHOW','4')): shown+=1; print(k,n,v[-160:],'| want',want[-60:])
print(dict(C))
