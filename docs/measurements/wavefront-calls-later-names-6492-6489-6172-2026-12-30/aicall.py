# aicall.py DRV SEED N: calls in always_inline bodies, nested in each other and in arguments, with string literals of all widths and pragmas between functions; against clang
import sys,os,random,subprocess,glob,re
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/ai{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
PRE='int w(int*); int s(const char*); int u8(const unsigned short*); int i2(int, int); int ip(int*); int cp(char*); int v(const void*); int n(void); int d(double); extern int gi; extern int* gp; extern char* gc; '
def unit(k):
    R=random.Random(seed*1000003+k); names=[]; out=[]
    bad=R.random()<.4; left=[1 if bad else 0]
    def arg(t,n):
        if left[0] and R.random()<.12: left[0]=0; return {'w':'"n"','s':'L"w"','u':'"n"','i':'gp','p':'gc','c':'gp','v':'1','d':'gp'}[t]
        q=R.random()
        if t=='i': return call(n-1) if n and q<.6 else R.choice(['a','gi','1','a + 1'])
        if t=='d': return R.choice(['1.5','a','gi']) if q<.6 or not n else call(n-1)
        return {'w':'L"%s"','s':'"%s"','u':'u"%s"','p':'gp','c':'gc','v':'gp'}[t].replace('%s','x'*R.randrange(4)) if t!='v' else R.choice(['gp','gc','"v"','L"v"','0'])
    def call(n):
        c=R.random()
        if names and c<.45: return f'{R.choice(names)}({arg("i",n)})'
        f,t=R.choice([('w','w'),('s','s'),('u8','u'),('i2','ii'),('ip','p'),('cp','c'),('v','v'),('n',''),('d','d'),('s','s'),('w','w')])
        return f'{f}({", ".join(arg(x,n) for x in t)})'
    for j in range(R.randint(2,7)):
        a=R.choice(['static inline __attribute__((always_inline))']*3+['static inline','static']); 
        b=R.choice([lambda: f'return {call(2)};',lambda: f'int x = {call(2)}; return x + {call(1)};',lambda: f'if (a) return {call(1)}; return {call(2)} + {call(1)};',lambda: f'{call(2)}; {call(1)}; return {call(2)};',lambda: f'for (int i = 0; i < 2; i++) a += {call(2)}; return a;'])()
        out.append(f'{a} int f{j}(int a) {{ {b} }}'); names.append(f'f{j}')
        if R.random()<.15: out.append('extern char* z%d; char y%d[] = "abc"; int q%d[] = L"de";'%(j,j,j))
    out.append(f'int t(int a) {{ return {call(3)} + {call(3)}; }}'); u=f'{W}/u{k}.c'; open(u,'w').write(PRE+'\n'+'\n'.join(out)+'\n')
    c=subprocess.run([CL,'-std=gnu17','-w','-fsyntax-only',u],capture_output=True,text=True).returncode; r=[]
    for x in (['buster-cc'],['buster-opt','-O2']): r.append(subprocess.run([D+'/'+x[0],*x[1:],'-w','-c',u,'-o',u+'.o'],capture_output=True,text=True))
    e=[1 if y.returncode==1 else y.returncode for y in r]
    if e==[c,c]: os.unlink(u); return None
    # an invalid one in a function that nothing calls may stay (#6501)
    return (k,c,e,r[0].stderr[:120],r[1].stderr[:120])
with ThreadPoolExecutor(4) as X: A=[x for x in X.map(unit,range(N)) if x]
print(N,'units; false refusals',sum(1 for a in A if a[1]==0),'accepted',sum(1 for a in A if a[1]==1))
for a in [a for a in A if a[1]==0][:6]+[a for a in A if a[1]==1][:3]: print(a)
