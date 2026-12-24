import subprocess,sys,os,random
from concurrent.futures import ThreadPoolExecutor
seed=int(sys.argv[1]); cases=int(sys.argv[2]); drvs=sys.argv[3:]
root='/dev/shm/st'; os.makedirs(root,exist_ok=True)
def tok(r,n):
    k=r.randrange(9)
    if k==0: return 'n'+'a'*max(0,n-1)
    if k==1: return '1'+'2'*max(0,n-1)
    if k==2: return '"'+''.join(r.choice(['a','\\"','\\\\','\\n',"'",' ']) for _ in range(n))+'"'
    if k==3: return 'L"'+'q'*n+'"'
    if k==4: return 'u8"'+'\\\\'*n+'"'
    if k==5: return r.choice(["'a'","'\\''","'\"'","L'\\\\'","'\\0'"])
    if k==6: return '+'
    if k==7: return '.'+'5'*max(1,n)+'e+7f'
    return '"ab\\\ncd'+'z'*n+'"'
def gen(r):
    target=r.choice([1000,1015,1022,1023,1024,1030,2040,4070,4080,4085,4088,4090,4092,4096,4100,8000,65500,65536,70000,140000])
    parts=[];w=0
    while w<target:
        rem=target-w
        n=min(rem,r.choice([1,3,20,100,250,1000,1010,1020,1023,1024,1100,4000,4090,30000,66000]))
        if n>60000: t='"'+'s'*n+'"'
        else: t=tok(r,n)
        parts.append(t); parts.append(r.choice([' ','','  ',' /* c */ ','\n']) if parts else ''); w+=len(t)
    # no accidental comments or joined quotes: separate with a blank where nothing is there and it matters
    s=''
    for a in parts: s+= a if a!='' else r.choice([' ',';'])
    return s
def one(i):
    r=random.Random(seed*1000003+i); d=f'{root}/{i%16}'; os.makedirs(d,exist_ok=True)
    a=gen(r); b=gen(r)
    pn=r.choice([100,239,240,241,254,255,256,500,1000,3000]); pm=r.choice([1,14,15,16,239,240,241,256,600])
    x='x'*pn; y='y'*pm; dg='1'*pm
    s=f'''int printf(const char*, ...); unsigned long strlen(const char*);
#define A(...) #__VA_ARGS__
#define B_(x) #x
#define B(...) B_((__VA_ARGS__))
#define C(p, ...) #p #__VA_ARGS__ #p
#define P(a, b) a##b
#define PP(a, b) P(a, b)
#define PB(a, b) B_(a##b)
static const char a[] = A({a}), b[] = B({b}), c[] = C({a if ',' not in a else 'q'}, {b});
static const char d[] = PB({x}, {y}) PB({x}, {dg}) PB({dg}, {dg});
static const char e[] = P(u8, "{x}") PP(, "{x}{y}");
static const __typeof__(L'a') f[] = P(L, "{x}{y}");
int PP({x}, {y}) = 5;
static unsigned long h(const void* p, unsigned long n) {{ unsigned long v = 7; for (unsigned long i = 0; i < n; i++) v = (v ^ ((const unsigned char*)p)[i]) * 1099511628211ul; return v; }}
int main(void) {{ printf("%lu %lx %lu %lx %lu %lx %lu %lx %lu %lx %lu %lx %d\\n", sizeof a, h(a, sizeof a), sizeof b, h(b, sizeof b), sizeof c, h(c, sizeof c), sizeof d, h(d, sizeof d), sizeof e, h(e, sizeof e), sizeof f, h(f, sizeof f), {x}{y}); return 0; }}
'''
    open(d+'/m.c','w').write(s)
    def run(cmd): return subprocess.run(cmd,cwd=d,capture_output=True)
    c=run(['clang','-w','m.c','-o','ref'])
    if c.returncode: return (i,'skip',c.stderr[:200])
    want=run(['./ref']).stdout
    for drv in drvs:
        r_=run([drv,'-w','-c','m.c','-o','o.o'])
        if r_.returncode: got=r_.stderr[:200]
        else: run(['clang','o.o','-o','o']); got=run(['./o']).stdout
        if got!=want: return (i,'DIFF '+os.path.basename(drv),got,want)
    return (i,'ok')
def chunk(k): return [one(i) for i in range(k,cases,16)]
with ThreadPoolExecutor(8) as ex: res=[x for c in ex.map(chunk,range(16)) for x in c]
from collections import Counter
print(Counter(x[1] for x in res))
for x in [x for x in res if x[1]!='ok'][:6]: print(x)
