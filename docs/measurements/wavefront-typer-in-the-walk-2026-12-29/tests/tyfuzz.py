# tyfuzz.py SEED SECONDS MAIN NEW [-O2]: random operands that aren't evaluated. clang says which are valid and what their types are
import random,subprocess,sys,time,re,os,collections,tempfile
S='/tmp/claude-0/s/848741719886/scratchpad/'
seed,secs=int(sys.argv[1]),float(sys.argv[2]); D=[S+x for x in sys.argv[3:5]]; O2='-O2' in sys.argv
R=random.Random(seed); T=tempfile.mkdtemp(prefix='ty-',dir='/dev/shm')
drv=[[d+('/buster-opt' if O2 else '/buster-cc'),'-w']+(['--wf-opt','-O2'] if O2 else []) for d in D]
HEAD='''typedef int T; enum E { A, B = 5 }; typedef const int CT; typedef int AR[4];
struct S { int i; char c; unsigned b : 3; signed q : 5; long w : 40; int m[4]; struct S *next; double d; const int k; int (*fp)(int); struct { int in; } s; volatile int v; _Bool o : 1; unsigned short h; char *str; };
union U { int i; float f; char c[8]; };
typedef int V4 __attribute__((vector_size(16)));
extern char c; extern signed char sc; extern unsigned char uc; extern short sh; extern unsigned short us; extern int i, j; extern unsigned u; extern long l; extern unsigned long ul; extern long long ll; extern unsigned long long ull;
extern _Bool o; extern float f; extern double d; extern long double ld; extern __int128 x; extern unsigned __int128 ux; extern _Complex double z; extern _Complex float zf;
extern int *p; extern const int *cp; extern int *const pc; extern char *s; extern void *vp; extern const void *cvp; extern int **pp; extern int arr[5]; extern int mat[3][4]; extern const char str[6]; extern const int ca[3];
extern struct S st, *sp; extern const struct S *csp, cst; extern union U un; extern V4 v4; int fn(int); extern int (*fp)(int); void vf(void); struct S fs(void); int va(const char *, ...); extern enum E e; extern volatile int vi; extern _Atomic int ai; extern int (*pa)[4]; extern const int ci; extern T t; extern struct S sa[3]; extern double *dp; extern int (*fa[2])(int); struct S *gs(int, char *);
'''
INT=['c','sc','uc','sh','us','i','j','u','l','ul','ll','ull','o','e','vi','t','st.i','st.c','sp->m[1]','sp->i','st.b','sp->q','sp->w','un.i','arr[1]','mat[1][2]','*p','p[i]','pa[0][1]','csp->i','ci','ca[1]','str[0]','s[2]','x','ux','ai','st.s.in','sp->h','sp->o','A','B','(*pa)[2]','**pp','sa[1].i','sp->next->i','rg','lo']
LIT=['0','1','2u','3l','4ul','5ll','6ull','0x7fffffff','0xffffffff','0x7fffffffffffffff',"'a'","L'x'",'1.5','2.5f','3.5L','sizeof(int)','sizeof i','_Alignof(double)','(char)1','(short)2']
FLT=['f','d','ld','1.5','2.0f','sp->d','un.f','z','zf','*dp']
PTR=['p','cp','pc','s','vp','cvp','pp','arr','mat','str','sp','csp','pa','&i','&st','sp->next','st.m','&arr[1]','"abc"','ca','sa','dp','(int*)0','(void*)0','&p','un.c','fp','fn','&fn','*fa','sp->fp','&sp->m','&mat[1]','mat[1]','*mat','st.str']
REC=['st','*sp','un','fs()','sa[1]','cst','*csp','v4','sp->next[0]']
TYPES=['int','unsigned','char','long','double','float','void *','int *','const int *','char *','struct S *','_Bool','short','unsigned long','T','const T','long double','__int128','enum E','int (*)[4]','int (*)(int)','void','signed char','const char *','long long','_Complex double']
def P(p): return R.random()<p
def ch(L): return R.choice(L)
def ie(n):
    k=R.random()
    if n<=0 or k<.28: return ch(INT) if P(.7) else ch(LIT)
    if k<.52: return '(%s %s %s)'%(ie(n-1),ch(['+','-','*','/','%','&','|','^','<<','>>','<','>','<=','>=','==','!=','&&','||']),ie(n-1)) if P(.7) else '%s %s %s'%(ie(n-1),ch(['+','-','*','&','|','^','<<','<','==','&&','||']),ie(n-1))
    if k<.60: return ch(['-','+','~','!'])+' '+pr(ie(n-1))
    if k<.66: return '(%s)%s'%(ch(['int','char','unsigned','long','unsigned char','short','_Bool','T','const T','long long','signed char','enum E','__int128']),pr(ie(n-1)))
    if k<.72: return '(%s ? %s : %s)'%(sc(n-1),ie(n-1),ie(n-1)) if P(.8) else '(%s ?: %s)'%(ie(n-1),ie(n-1))
    if k<.76: return '(%s, %s)'%(any_(n-1),ie(n-1))
    if k<.80: return ch(['fn(%s)','fp(%s)','(*fp)(%s)','va(s, %s)','fa[1](%s)','__builtin_expect(%s, 1)','__builtin_popcount(%s)','__builtin_clz(%s)','gs(%s, s)->i','(fn)(%s)','(&fn)(%s)','__builtin_bswap32(%s)','__builtin_abs(%s)'])%ie(n-1)
    if k<.85: return '(%s %s %s)'%(ch(['i','u','l','c','st.i','st.b','sp->m[1]','*p','arr[2]','sh','un.i','vi','sp->q','o']),ch(['=','+=','-=','|=','<<=','*=']),ie(n-1))
    if k<.89: return ch(['++%s','--%s','%s++','%s--'])%ch(['i','u','l','c','st.i','st.b','*p','arr[2]','sh','uc','sp->w','vi'])
    if k<.91: return 'sizeof(%s)'%any_(n-1)
    if k<.93: return '_Generic(%s, int: %s, default: %s)'%(ie(n-1),ie(n-1),ie(n-1))
    if k<.95: return '__builtin_choose_expr(%s, %s, %s)'%(ch(['0','1','2 - 2','sizeof(int)']),ie(n-1),ie(n-1))
    if k<.97: return '({ %s; })'%ie(n-1) if P(.6) else '({ int i = %s; long j = i; i + j; })'%ie(n-1)
    if k<.985: return '__extension__ %s'%pr(ie(n-1))
    return '(%s - %s)'%((lambda q:(q,q))(ch(['p','s','&arr[2]','arr'])))
def pr(x): return x if re.match(r'^\w+$',x) else '(%s)'%x
def pe(n):
    k=R.random()
    if n<=0 or k<.45: return ch(PTR)
    if k<.60: return '(%s %s %s)'%(ch(['p','cp','s','arr','sp','pa','mat','pp','str','sa','"abc"']),ch(['+','-']),ie(n-1))
    if k<.68: return '(%s)%s'%(ch(['int *','void *','const int *','char *','struct S *','int (*)[4]','const void *','int (*)(int)','long *']),pr(pe(n-1)))
    if k<.80: q=ch([('p','cp'),('p','vp'),('p','0'),('p','(void*)0'),('arr','p'),('s','str'),('"a"','s'),('sp','csp'),('cvp','p'),('fp','fn'),('pa','mat'),('0','s'),('vp','cp'),('p','(void*)(2-2)'),('fn','0'),('(void*)0','sp')]); return '(%s ? %s : %s)'%(sc(n-1),q[0],q[1])
    if k<.86: return '(%s, %s)'%(any_(n-1),pe(n-1))
    if k<.92: return '&%s'%ch(['i','st','st.i','arr','arr[1]','mat[1][1]','sp->m[2]','*p','"xy"','(st).d','sp->next->m','(int){3}','(struct S){1}','p','fn','un','sa[i]','cst.k','sp->s','csp->m'])
    if k<.95: return '(int[]){1, 2, %s}'%ie(n-1)
    return ch(['(p = arr)','p++','++s','(s += %s)'%ie(n-1),'({ p; })','({ arr; })','_Generic(1, int: arr)','__builtin_choose_expr(1, arr, 2)','gs(%s, "x")'%ie(n-1),'&*p','&*arr','*&arr'])
def fe(n):
    if n<=0 or P(.4): return ch(FLT)
    return ch(['(%s + %s)'%(fe(n-1),ie(n-1)),'(%s * %s)'%(fe(n-1),fe(n-1)),'-%s'%pr(fe(n-1)),'(%s)%s'%(ch(['float','double','long double']),pr(ie(n-1))),'(%s ? %s : %s)'%(sc(n-1),fe(n-1),ie(n-1)),'__real__ z','__imag__ zf','__builtin_fabs(%s)'%ch(['d','f','i']),'(d = %s)'%ie(n-1),'(f += %s)'%ch(['d','i','1.0'])])
def re_(n):
    if n<=0 or P(.6): return ch(REC)
    return ch(['(%s ? st : *sp)'%sc(n-1),'(st = *sp)','(%s, st)'%any_(n-1),'({ st; })','((struct S){ 1, 2 })','(v4 + v4)','(v4 * 2)','(v4 == v4)','sp[%s]'%ie(n-1),'(*gs(%s, s))'%ie(n-1),'((union U){ %s })'%ie(n-1),'-v4'])
def sc(n): return ie(n) if P(.7) else pe(n) if P(.6) else ch(['d','f','i < j','p == 0','sp != 0'])
def any_(n):
    k=R.random()
    return ie(n) if k<.5 else pe(n) if k<.8 else fe(n) if k<.9 else re_(n) if k<.96 else ch(['vf()','(void)%s'%pr(ie(max(n-1,0))),'(i ? vf() : (void)0)','fn','*fp','__func__'])
def odd(n):
    # often invalid
    return ch(['%s %s %s'%(pr(any_(n)),ch(['+','-','*','%','&','<<','<','==','&&','=','+=','?1:','|=']),pr(any_(n))),'*%s'%pr(any_(n)),'&%s'%pr(any_(n)),'%s++'%pr(any_(n)),'%s.i'%pr(any_(n)),'%s->i'%pr(any_(n)),'%s[%s]'%(pr(any_(n)),any_(n)),'(%s)%s'%(ch(TYPES),pr(any_(n))),'%s(%s)'%(pr(any_(n)),any_(n)),'~%s'%pr(any_(n)),'fn(%s, %s)'%(any_(n),any_(n)),'fn()','-%s'%pr(any_(n)),'nowhere + %s'%ie(n),'%s ? %s : %s'%(pr(any_(n)),any_(n),any_(n)),'%s %s'%(ie(n),ie(n)),'%s +'%ie(n),'(%s'%ie(n),'fn(nowhere)','(%s, nowhere)'%any_(n)])
base=['char','signed char','unsigned char','short','unsigned short','int','unsigned','long','unsigned long','long long','unsigned long long','_Bool','float','double','long double','__int128','unsigned __int128','_Complex double','_Complex float','struct S','union U','V4','void','char *','int *','const int *','const char *','void *','const void *','struct S *','const struct S *','int **','double *','int (*)[4]','int (*)(int)','int *const *','_Atomic int','long *']
def ptr(t,q=''):
    if '(*)' in t: return t.replace('(*)','(*%s*)'%(q+' ' if q else ''))
    return (t+' '+q+' *') if q else t+' *'
AS=[]
for t in base: AS+=[ptr(t),ptr(t,'const'),ptr(t,'volatile')]
AS+=['int (*)[5]','int (*)[3][4]','int (*)[3]','const char (*)[6]','char (*)[4]','char (*)[2]','char (*)[3]','int (*)[4]','const int (*)[4]','const int (*)[3]','struct S (*)[3]','char (*)[8]','int (*)(int)','void (*)(void)','struct S (*)(void)','int (*(*)[2])(int)','struct S *(*)(int, char *)','int (*)(const char *, ...)']
seen=set(); AS=[a for a in AS if not (a in seen or seen.add(a))]
GEN=', '.join('%s: %d'%(a,n+1) for n,a in enumerate(AS))+', default: 0'
def line(n,E): return 'int f%d(int w) { register int rg = 1; int lo = 2; return w == 0 ? _Generic((__typeof__(%s) *)0, G) : w == 1 ? (int)sizeof(__typeof__(%s)) : (int)sizeof(%s); }\n'%(n,E,E,E)
def run(c,src,obj): return subprocess.run(c+['-c',src,'-o',obj],capture_output=True,text=True,timeout=60)
C=collections.Counter(); W=collections.Counter(); X={}; shown=0; t0=time.time(); nf=0; bad=[]
while time.time()-t0<secs:
    nf+=1; Es=[(any_(R.randint(0,4)) if P(.72) else odd(R.randint(0,2))) for _ in range(300)]
    H=HEAD+'#define G '+GEN+'\n'; hl=H.count('\n')
    src=T+'/a.c'; open(src,'w').write(H+''.join(line(n,E) for n,E in enumerate(Es)))
    r=subprocess.run(['clang','-std=gnu17','-fsyntax-only','-w','-ferror-limit=0','-fno-caret-diagnostics',src],capture_output=True,text=True)
    inv={}
    for m in re.finditer(r'a\.c:(\d+):\d+: (?:fatal )?error: (.*)',r.stderr): inv.setdefault(int(m.group(1))-hl-1,re.sub(r"'[^']*'","'..'",m.group(2)))
    val=[n for n in range(len(Es)) if n not in inv]
    # valid: values
    def values(c):
        keep=list(val); refused={}
        while True:
            open(src,'w').write(H+''.join(line(n,Es[n]) for n in keep))
            r=run(c,src,T+'/a.o')
            if r.returncode==0: break
            m=re.search(r'a\.c:(\d+)',r.stderr)
            if not m: refused[-1]=r.stderr[:200]+' rc %d'%r.returncode; return {},refused
            k=int(m.group(1))-hl-1
            if k<0 or k>=len(keep): refused[-1]=r.stderr[:200]; return {},refused
            refused[keep[k]]=r.stderr.split('\n')[0].split('error: ')[-1]; del keep[k]
        open(T+'/m.c','w').write('#include <stdio.h>\n'+''.join('int f%d(int);'%n for n in keep)+'\nint main(void) {'+''.join('printf("%d %%d %%d %%d\\n", f%d(0), f%d(1), f%d(2));'%(n,n,n,n) for n in keep)+'}')
        l=subprocess.run(['clang','-w','-Wl,--unresolved-symbols=ignore-all','-no-pie',T+'/m.c',T+'/a.o','-o',T+'/a.out'],capture_output=True,text=True)
        if l.returncode: refused[-1]=l.stderr[:300]; return {},refused
        out=subprocess.run([T+'/a.out'],capture_output=True,text=True).stdout
        return {int(x.split()[0]):x.split()[1:] for x in out.split('\n') if x},refused
    V=[values(['clang','-std=gnu17','-w','-O0'])]+[values(c) for c in drv]
    for w in (0,1,2):
        if -1 in V[w][1]: bad.append((w,V[w][1][-1]))
    for n in val:
        cv=V[0][0].get(n); mv,nv=V[1][0].get(n),V[2][0].get(n); C['valid']+=1
        k=('same' if mv==cv else 'refused' if mv is None else 'wrong','same' if nv==cv else 'refused' if nv is None else 'wrong'); C['valid main %s, new %s'%k]+=1
        if k[1]!='same' and (k[0]=='same' or shown<14 and os.environ.get('ALL')): shown+=1; print('VALID main %s new %s: %s\n    clang %s main %s new %s %s'%(k[0],k[1],Es[n],cv,mv,nv,V[2][1].get(n,'')))
    for n in R.sample(sorted(inv),min(45,len(inv))):
        open(src,'w').write(H+line(n,Es[n])); a=[run(c,src,T+'/a.o') for c in drv]; C['invalid']+=1
        k=tuple('refuses' if x.returncode==1 else 'accepts' if x.returncode==0 else 'CRASH' for x in a); C['invalid main %s, new %s'%k]+=1; W[(k[1],inv[n])]+=1; X.setdefault((k[1],inv[n]),Es[n])
        if 'CRASH' in k or (k==('refuses','accepts')): shown+=1; print('INVALID main %s new %s: %s   [%s]'%(k[0],k[1],Es[n],a[0].stderr.split('\n')[0].split('error: ')[-1]))
print('seed',seed,nf,'files'); [print('  %6d %s'%(v,k)) for k,v in sorted(C.items())]
if bad: print('bad files',len(bad),bad[:3])

if os.environ.get('WHY'):
    for k,v in W.most_common(60):
        if k[0]=='accepts': print('%5d %-95s %s'%(v,k[1][:95],X[k][:90]))
