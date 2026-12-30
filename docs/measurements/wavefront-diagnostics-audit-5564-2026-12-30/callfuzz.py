# callfuzz.py DRV SEED N: direct calls: parameter types x argument expressions x positions x kinds of functions. Accept or refuse, clang against both drivers; the valid ones together in one file as well.
import sys,os,random,subprocess,glob,re,concurrent.futures as F
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/cl{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
PRE='''typedef __builtin_va_list VA; typedef int FN(int); typedef int V __attribute__((vector_size(16))); typedef float VF __attribute__((vector_size(16))); typedef short V8 __attribute__((vector_size(8)));
struct S { int a; struct S* n; }; struct T { int a; }; struct I; union U { int i; float f; }; enum E { E0, E1 }; typedef union { int* p; long* l; } TU __attribute__((transparent_union)); typedef int AR[3]; typedef const char* CS;
int gi; long gl; unsigned gu; char gc; short gs; double gd; float gf; long double gld; _Bool gb; int* gp; const int* gcp; void* gv; const void* gcv; char* gch; unsigned char* guc; struct S gst, *gsp; struct T gt, *gtp; struct I* gip; union U gun, *gup; enum E ge, *gep; int ga[3]; int gaa[2][3]; int** gpp; FN* gfp; int gfn(int); V gvec; VF gvf; V8 gv8; _Complex double gz; __int128 gq; long* glp; volatile int* gvp; const char gca[4]; void vfn(void); struct S fst(void); int* fip(void); long flo(void); AR* gap;
'''
PT=['int','long','unsigned','char','short','double','float','long double','_Bool','int*','const int*','void*','const void*','char*','const char*','unsigned char*','struct S','struct S*','struct T','struct T*','struct I*','union U','union U*','enum E','int[3]','int[][3]','int**','FN*','FN','V','VF','V8','_Complex double','__int128','long*','volatile int*','TU','CS','AR','AR*','const struct S*','int (*)[4]','void (*)(void)','int (*)()','int* const*','unsigned*','const int* const*']
AT=['gi','gl','gu','gc','gs','gd','gf','gld','gb','gp','gcp','gv','gcv','gch','guc','gst','gsp','gt','gtp','gip','gun','gup','ge','ga','gaa','gpp','gfp','gfn','gvec','gvf','gv8','gz','gq','glp','gvp','gca','vfn','gap','0','1','0L','(void*)0','(char)0','"str"','L"w"','&gi','&gst','&ga','*gsp','gsp->a','gsp->n','fst()','fst().a','fip()','flo()','vfn()','gi + 1','gp + 1','&gfn','*gfp','gaa[1]','(int*)0','(gi, 0)','E0','1.5','-gi','!gp','gi ? gp : 0','(long)gp','(struct S){ 1 }','&gsp->a','&gca[1]','gp ? gv : gp','({ gp; })','x','y','z','__func__','(const int*)gp','ge + 1','*gpp','&gp','(gp)','(ga)','&*gp']
K=['ext','static','inline','ai','var','paren','self','proto_in_block','late_static']
def fn(r,j):
    n=r.choice([1,1,1,2,2,3,6,7,8]); at=r.randrange(n); t=r.choice(PT); a=r.choice(AT); k=r.choice(K)
    ps=['int']*n; args=[r.choice(['1','gi','gi + 1','flo()']) for _ in range(n)]
    if n>2 and r.random()<.3: ps[(at+1)%n]='double'
    ps[at]=t; args[at]=a
    pl=', '.join(ps); dl=', '.join(dec(p,f'p{i}') for i,p in enumerate(ps)); al=', '.join(args); f=f'c{j}'; q=f; h=''; b=''
    if k=='ext': h=f'long {f}({pl});'
    elif k=='static': h=f'static long {f}({dl}) {{ return 1; }}'
    elif k=='inline': h=f'static inline long {f}({dl}) {{ return 1; }}'
    elif k=='ai': h=f'static inline __attribute__((always_inline)) long {f}({dl}) {{ return 1; }}'
    elif k=='var': h=f'long {f}({pl}, ...);'; al+=', 1, gd'
    elif k=='paren': h=f'long {f}({pl});'; q=r.choice([f'({f})',f'(*{f})',f'(&{f})'])
    elif k=='self': return f'long {f}({dl}) {{ long x = 0; int* y = 0; struct S z = {{ 0 }}; (void)x; (void)y; (void)z; return gi ? {f}({al}) : 0; }}'
    elif k=='proto_in_block': b=f'long {f}({pl}); '
    elif k=='late_static': h=f'static long {f}({pl});'; return f'{h} long u{j}(void) {{ long x = 0; int* y = 0; struct S z = {{ 0 }}; (void)x; (void)y; (void)z; return {f}({al}); }} static long {f}({dl}) {{ return 1; }}'
    use=r.choice(['return %s;','return %s + 1;','if (%s) return 1; return 2;','(void)%s; return 0;','return gfn(%s);','long w = %s; return w;','return (int)sizeof(%s);'])%f'{q}({al})'
    return f'{h} long u{j}(void) {{ {b}long x = 0; int* y = 0; struct S z = {{ 0 }}; (void)x; (void)y; (void)z; {use} }}'
def dec(t,n):
    m=re.match(r'(.*)\(\*\)(.*)',t)
    if m: return f'{m[1]}(*{n}){m[2]}'
    m=re.match(r'(\w+)((\[\d*\])+)$',t)
    return f'{m[1]} {n}{m[2]}' if m else f'{t} {n}'
def one(j):
    r=random.Random(seed*1000003+j); l=fn(r,j); u=f'{W}/u{j}.c'; open(u,'w').write(PRE+l+'\n'); o=[]
    c=subprocess.run([CL,'-std=gnu17','-w','-Werror=incompatible-pointer-types','-Werror=int-conversion','-fsyntax-only',u],capture_output=True,text=True)
    o=[min(1,c.returncode)]; m=[]
    for d,a in (('buster-cc',[]),('buster-opt',['-O2'])):
        x=subprocess.run([f'{D}/{d}',*a,'-w','-c',u,'-o',u+'.o'],capture_output=True,text=True); o.append(min(1,x.returncode)); m.append((x.stderr.split('error: ')+[''])[1][:80])
    if len(set(o))==1: os.unlink(u); os.path.exists(u+'.o') and os.unlink(u+'.o')
    return (l,o,m,(c.stderr.split('error: ')+[''])[1].split('\n')[0][:90])
with F.ThreadPoolExecutor(5) as X: R=list(X.map(one,range(N)))
B=[x for x in R if len(set(x[1]))>1]; V=[x[0] for x in R if x[1][0]==0]
print(N,'units,',sum(x[1][0] for x in R),'invalid,',len(B),'differ')
for l,o,m,c in B[:14]: print(o,l[:260],m,'clang:',c)
u=f'{W}/all.c'; open(u,'w').write(PRE+'\n'.join(V)+'\n')
for d,a in (('buster-cc',[]),('buster-opt',['-O2'])):
    x=subprocess.run([f'{D}/{d}',*a,'-w','-c',u,'-o',u+'.o'],capture_output=True,text=True); print(d,len(V),'valid ones in one file:',x.returncode,x.stderr[:200])
