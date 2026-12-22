# find minimal failing single expressions: many expressions per file, each printed on its own line
import random,re,sys,subprocess,importlib.util,concurrent.futures as cf
src=open('ixfz.py').read().split("for seed in range(")[0]; g={}; exec(src,g)
S=g['S'];W=g['W']
code=src[src.index('def gen(R,n):'):src.index('    L=[PRE]; names=[]')]+"""    d=R.choice([1,2,2,3])
    x=R.choice([lambda:sub(d),lambda:"("+ptr(d)+")["+idx(1)+"]",lambda:idx(1)+"["+ptr(d)+"]",lambda:"*("+ptr(d)+")",lambda:"*(short*)"+ptr(0),lambda:"-(char)"+ie(0),lambda:"("+idx(1)+"[sa2]).m",lambda:"(ps(1))->m["+idx(1)+"]",lambda:"(*ps(2)).h",lambda:"(S){1}.m["+idx(1)+"]",lambda:"&"+sub(1),lambda:"(sa2)["+idx(1)+"]",lambda:"(call)("+ie(1)+")",lambda:"((da))["+idx(1)+"]"])()
    return "sizeof "+x+R.choice([""," + 1"," * 3"," - 2"," == 4"," > 2 ? 3 : 4"])+R.choice([""," + sizeof "+sub(1)])
"""
exec(code.replace('def gen(R,n)','def one(R,n)'),g)
arm=g['ARMS'][sys.argv[3]]
def job(seed):
    R=random.Random(seed*7919); E=[g['one'](R,0) for _ in range(60)]
    p=W+'m%s%d'%(sys.argv[3],seed)
    fs='\n'.join('long e%d(int i, int j, long l, unsigned u, short sh, int* q) { int loc[8] = {2, 7, 1, 8, 2, 8, 1, 8}; int* lp = loc; int r = i * 3 + j; return (long)(%s); }'%(k,e) for k,e in enumerate(E))
    m='extern int printf(const char*, ...); extern int fflush(void*); typedef int VI __attribute__((vector_size(16))); typedef struct { int k; short h; int m[8]; } S; extern int a[8], b[8], m2[8][8], *pp[8]; extern S sa2[12]; extern VI vi[10];\n#include <signal.h>\n#include <setjmp.h>\nstatic jmp_buf jb; static void on(int s) { siglongjmp(jb, 1); }\nint main(void) { signal(SIGSEGV, on); signal(SIGBUS, on); signal(SIGFPE, on); signal(SIGILL, on); for (int x = 0; x < 64; x++) { m2[x / 8][x % 8] = x * 7 % 23; sa2[x / 8].m[x % 8] = x * 5 % 17; sa2[x / 8].k = x % 11; sa2[x / 8].h = -x; pp[x / 8] = x & 8 ? a : b; ((int*)vi)[x % 32] = x % 13; }\n'+'\n'.join('{ extern long e%d(int, int, long, unsigned, short, int*); if (sigsetjmp(jb, 1)) printf("%d CRASH\\n"); else { long v = e%d(1, 2, 3, 4, 5, a), w = e%d(6, -3, -2, 9, -1, b); printf("%d %%ld %%ld\\n", v, w); } }'%(k,k,k,k,k) for k in range(len(E)))+' return 0; }\n'
    open(p+'.c','w').write(g['PRE']+fs); open(p+'m.c','w').write(m)
    def go(cc,o):
        x=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
        if x.returncode: return None,x.stderr
        x=subprocess.run(['clang','-w','-no-pie',p+'m.c',o+'.o','-o',o+'.x'],capture_output=True,text=True)
        return subprocess.run([o+'.x'],capture_output=True,text=True,timeout=20).stdout.split('\n'),x.stderr
    r,e0=go(['clang','-O0','-fwrapv'],p+'c'); t,e=go(arm,p+'t')
    if t is None or r is None: return [(0,'REFUSED '+(e or e0)[-200:],'','')]
    d=dict(l.split(' ',1) for l in t if ' ' in l)
    return [(len(E[int(l.split(' ',1)[0])]),E[int(l.split(' ',1)[0])],l.split(' ',1)[1],d.get(l.split(' ',1)[0])) for l in r if ' ' in l and d.get(l.split(' ',1)[0])!=l.split(' ',1)[1]]
bad=[]; n=0
with cf.ThreadPoolExecutor(4) as x:
    for r in x.map(job,range(int(sys.argv[1]),int(sys.argv[2]))): bad+=r; n+=60
print(sys.argv[3],n,'expressions',len(bad),'wrong')
for b in sorted(set(bad))[:int(sys.argv[4])]: print(b)
