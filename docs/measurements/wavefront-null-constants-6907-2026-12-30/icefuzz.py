# icefuzz.py DRV SEED N: zeros made of several folded conditions, with as few parentheses as C allows, converted to a pointer. Which are null pointer constants, against clang.
import sys,os,random,subprocess,glob,re
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/ice{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; R=random.Random(seed)
NUM=['0','0','0','1','1','2','9','31','0x0','0u','1l','E0','E1','(char)0','(int)1','(int)0.0','sizeof(int)','sizeof i','sizeof(s.b2)','sizeof(gi)','_Alignof(long)','(_Bool)3','(unsigned char)256','(T)0','(T)1']
OBJ=['(int){ 0 }','(int){ 0 ? 1 : 0 }','i[1 ? q : q]','q[0 ? 1 : 2]','i','gi','s.b2','q[0]','f()','*q','(0, 1)','(0, 0)','({ 0; })','({ i; 1; })','({ int y = 0 && 1; y; })','(gi = 0)','c0']
PR={'c':0,'?':1,'||':2,'&&':3,'|':4,'^':5,'&':6,'==':7,'<':8,'<<':9,'+':10,'*':11,'u':12}
def ex(n,obj):
    # text and its precedence
    if n==0: return (R.choice(OBJ),12) if R.random()<obj else (R.choice(NUM),12)
    e=lambda: ex(R.randint(0,n-1),obj)
    def at(p):
        t,q=e(); return t if q>=p and R.random()<.9 else f'({t})'
    k=R.random()
    if k<.30:
        a=at(2); m=e()[0]; 
        if R.random()<.12: m=f'{m}, {at(1)}'
        return f'{a} ? {m} : {at(1)}',1
    if k<.45: return f'{at(2)} || {at(3)}',2
    if k<.62: return f'{at(3)} && {at(4)}',3
    if k<.86:
        o=R.choice(['|','^','&','==','==','!=','<','>','<=','>=','+','-','-','*','*']); p={'!=':7,'>':8,'<=':8,'>=':8,'>>':9,'-':10}.get(o,PR.get(o)); return f'{at(p)} {o} {at(p+1)}',p
    if k<.96:
        o=R.choice(['!','-','~','+','(char)','(int)','(unsigned)','(_Bool)','(long)','(T)','__extension__ ']); t=at(12); return (o+(t if t[0] not in '+-&' else f'({t})')),12
    return f'({e()[0]})',12
PRE='typedef int T; enum { E0, E1 }; struct S { int b1; int b2; }; extern struct S s; extern int gi, *gp; extern const int c0; int f(void); void sink(int*); struct P { int* p; int n; };\n'
def fn(k):
    t,p=ex(R.randint(1,4),R.choice([0,0,.08,.2])); a=t if p>0 else f'({t})'; w=f'({t})'
    c=R.choice([f'int* v = {a}; return v;',f'int* v; v = {a}; return v;',f'return {a};',f'sink({a}); return q;',f'if (i) return {w}; return q;',f'i = {R.choice(["0 && 1","0 && gi","1 || i"])}; q = {a}; return q;',
      f'q = {a}; i = 0 && i; return q;',f'return (int*){w};',f'struct P x = {{ {a}, 1 }}; return x.p;',f'return q == {w} ? q : 0;',f'return i ? q : {w};',f'return i ? {w} : q;',f'q = ({{ int* z = {a}; z; }}); return q;',f'for (q = {a}; i; i--) sink(q); return q;',f'gp = q = {a}; return q;'])
    h=R.choice(['int*']*4+['static inline __attribute__((always_inline)) int*'])
    r=f'{h} f{k}(int i, int* q) {{ {c} }}'
    if 'inline' in h: r+=f' int* g{k}(int i, int* q) {{ return f{k}(0 && i, q) == q ? f{k}(1, 0) : f{k}(i, 0 && 1); }}'
    return r
def run(d,f): return subprocess.run([D+'/'+d[0],*d[1:],'-w','-c',f,'-o',f+'.o'],capture_output=True,text=True)
def batch(b):
    F=B[b]; u=f'{W}/a{b}.c'; open(u,'w').write(PRE+'\n'.join(F)+'\n')
    r=subprocess.run([CL,'-w','-std=gnu17','-Wno-everything','-Werror=int-conversion','-Werror=pointer-integer-compare','-Werror=conditional-type-mismatch','-fsyntax-only','-ferror-limit=0',u],capture_output=True,text=True)
    if r.returncode not in (0,1): return [('clang died',b)],0,0,0
    bad={}
    for m in re.finditer(r'^\S+:(\d+):\d+: (?:fatal )?error: (.*)$',r.stderr,re.M): bad.setdefault(int(m[1])-2,[]).append(m[2])
    OK=re.compile('incompatible integer to pointer|pointer/integer type mismatch|comparison between pointer and integer')
    good=[x for i,x in enumerate(F) if i not in bad]; wr=[(x,bad[i][0]) for i,x in enumerate(F) if i in bad and all(OK.search(m) for m in bad[i])]; out=[]
    for d in (['buster-cc'],['buster-opt','-O2']):
        g=f'{W}/g{b}.c'; open(g,'w').write(PRE+'\n'.join(good)+'\n'); r=run(d,g)
        if r.returncode:
            for x in good:
                h=f'{W}/h{b}.c'; open(h,'w').write(PRE+x+'\n'); r=run(d,h)
                if r.returncode: out.append(('REFUSES '+d[0],x,r.stderr.split('\n')[0][:200]))
        for x,m in wr:
            h=f'{W}/h{b}.c'; open(h,'w').write(PRE+x+'\n'); r=run(d,h)
            if r.returncode==0: out.append(('ACCEPTS '+d[0],x,m[:80]))
    return out,len(good),len(wr),len(F)-len(good)-len(wr)
B=[[fn(b*200+k) for k in range(200)] for b in range((N+199)//200)]
with ThreadPoolExecutor(4) as X: A=list(X.map(batch,range(len(B))))
if os.environ.get('NOCALL'): A=[([x for x in a[0] if '{ sink(' not in x[1]],*a[1:]) for a in A]
O=[x for a in A for x in a[0]]; print('good',sum(a[1] for a in A),'bad',sum(a[2] for a in A),'other',sum(a[3] for a in A),'wrong',len(O))
for x in O[:int(sys.argv[4]) if len(sys.argv)>4 else 8]: print(*x,sep=' | ')
