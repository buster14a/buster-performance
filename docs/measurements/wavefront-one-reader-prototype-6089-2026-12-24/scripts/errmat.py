#!/usr/bin/env python3
# errmat.py CC OPT [MAIN] [-O LEVEL] [-only TEXT]: each operand kind with each operator and in each place. Compares the verdicts of buster-wf-cc and buster-wf-opt.
import sys,subprocess,re,os,multiprocessing as mp,collections
S='/tmp/claude-0/s/895168080754/scratchpad'; a=sys.argv[1:]; level='-O2'; only=None
if '-O' in a: i=a.index('-O'); level=a[i+1]; del a[i:i+2]
if '-only' in a: i=a.index('-only'); only=a[i+1]; del a[i:i+2]
cc,opt=a[0],a[1]; main=a[2] if len(a)>2 else None
D=S+'/em'; os.makedirs(D,exist_ok=True)
PRE='''typedef int V4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16))); typedef long L8 __attribute__((vector_size(64)));
struct S { int a; int b : 5; }; union U { int a; float b; }; struct N; enum E { E0, E1 }; struct Big { long x[5]; };
int i; char c; short h; _Bool t; unsigned long ul; long long ll; __int128 q; float f; double d; long double ld; _Complex double z; enum E e; const int ci = 3; _Atomic int ai; volatile int vi;
int *p; void *vp; char *cp; const char *ccp; struct S *sp; struct N *np; int (*fp)(int); int **pp; double *dp; int (*ap)[4]; int arr[4]; struct S s; union U u; struct Big big; V4 v; F4 fv; L8 lv;
int fn(int); void vfn(void); struct S sfn(void); int nop(); int two(int, double); int var(const char*, ...);
'''
K={'int':'i','char':'c','bool':'t','ulong':'ul','i128':'q','bits':'s.b','float':'f','double':'d','ldouble':'ld','complex':'z','enum':'e','constint':'ci','atomic':'ai','zero':'0','one':'1','fone':'1.5',
   'ptr':'p','voidptr':'vp','charptr':'ccp','structptr':'sp','incptr':'np','fnptr':'fp','ptrptr':'pp','arrptr':'ap','arr':'arr','str':'"ab"','fn':'fn','struct':'s','union':'u','big':'big','sret':'sfn()','void':'vfn()','null':'(void*)0','vec':'v','fvec':'fv','lvec':'lv','addr':'&i','deref':'*p','rval':'(i + 1)','cast':'(char)i','stmt':'({ i; })','cond':'(i ? p : 0)','cmp':'(i < 3)'}
B=['+','-','*','/','%','&','|','^','<<','>>','<','==','&&','||',',']
AS=['=','+=','-=','*=','%=','&=','<<=']
U={'neg':'-(%s)','plus':'+(%s)','not':'~(%s)','lnot':'!(%s)','star':'*(%s)','addr':'&(%s)','preinc':'++(%s)','postdec':'(%s)--','sizeof':'sizeof(%s)','call0':'(%s)()','call1':'(%s)(7)','dot':'(%s).a','arrow':'(%s)->a','idx':'(%s)[1]','idxr':'1[%s]','idxd':'arr[%s]','real':'__real__(%s)','paren':'(%s)','starstar':'**(%s)','amp2':'&&(%s)'}
P={'if':'if (%s) i = 1;','while':'while (%s) i = 1;','do':'do i = 1; while (%s);','for':'for (; %s;) i = 1;','switch':'switch (%s) { case 1: i = 2; }','return':'return %s;','condl':'i = (%s) ? 1 : 2;','case':'switch (i) { case %s: i = 2; }',
   'argi':'fn(%s);','arg2':'two(1, %s);','argv':'var("", %s);','argk':'nop(%s);','stmt':'%s;','goto':'goto *(%s);','asmi':'__asm__("" : : "r"(%s));','asmo':'__asm__("" : "=r"(%s));','bfw':'struct { int x : %s; } y;','vla':'int y[%s]; y[0] = 1;','align':'_Alignas(%s) int y;','sassert':'_Static_assert(%s, "x");','typeof':'__typeof__(%s) y; (void)&y;','autot':'__auto_type y = %s; (void)&y;'}
T={'int':'int','bool':'_Bool','i128':'__int128','float':'float','ldouble':'long double','complex':'_Complex double','ptr':'int*','voidptr':'void*','structptr':'struct S*','fnptr':'int (*)(int)','struct':'struct S','big':'struct Big','union':'union U','void':'void','vec':'V4','fvec':'F4','arr':'int[4]','enum':'enum E','fnty':'int (int)'}
def decl(t,n):
    m=re.match(r'(.*\(\*)(\).*)',t)
    if m: return m.group(1)+n+m.group(2)
    m=re.match(r'(\w+)(\[.*|\s*\(int\))$',t)
    return m.group(1)+' '+n+m.group(2) if m else t+' '+n
def units():
    ks=list(K)
    for o in B:
        for x in ks:
            for y in ks: yield f'{x} {o} {y}',f'(void)({K[x]} {o} {K[y]});','int'
    for o in AS:
        for x in ks:
            for y in ks: yield f'{x} {o} {y}',f'{K[x]} {o} {K[y]};','int'
    for x in ks:
        for y in ks: yield f'?: {x} {y}',f'(void)(i ? {K[x]} : {K[y]});','int'; yield f'?:void {x} {y}',f'i ? (void)({K[x]}) : (void)({K[y]});','int'
        for n,g in U.items(): yield f'{n} {x}',f'(void)({g%K[x]});','int'; yield f'{n} {x} stmt',g%K[x]+';','int'; yield f'sizeof {n} {x}',f'i = sizeof({g%K[x]});','int'
        for n,g in P.items(): yield f'{n} {x}',g%K[x],'int'
        for n,ty in T.items():
            yield f'cast {n} {x}',f'(void)(({ty})({K[x]}));','int'; yield f'init {n} {x}',decl(ty,'y')+f' = {K[x]}; (void)&y;','int'; yield f'brace {n} {x}',decl(ty,'y')+f' = {{ {K[x]} }}; (void)&y;','int'
            yield f'static {n} {x}','static '+decl(ty,'y')+f' = {K[x]}; (void)&y;','int'; yield f'lit {n} {x}',f'(void)({ty}){{ {K[x]} }};','int'
            if n not in('arr','fnty'):
                yield f'ret {n} {x}',f'return {K[x]};',ty
                yield f'arg {n} {x}',f'extern void g({decl(ty,"")}); g({K[x]});' if n!='void' else ';','int'
def one(job):
    k,(name,body,ret)=job; w=mp.current_process()._identity[0] if mp.current_process()._identity else 0; p=f'{D}/w{w}.c'
    m=re.match(r'(.*\(\*)(\).*)',ret); hd=(m.group(1)+'t0(void)'+m.group(2)) if m else ret+' t0(void)'
    src=PRE+hd+' { '+body+(' return 0;' if ret=='int' and not body.startswith('return') else '')+' }\n'
    open(p,'w').write(src); r=[]
    for d in ([cc],[opt,level],[main,level] if main else None):
        if d is None: r.append(None); continue
        try:
            q=subprocess.run(d+['-w','-c',p,'-o',p+'.o'],capture_output=True,text=True,timeout=20); r.append((q.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',q.stderr.split('\n')[0])[:130]))
        except subprocess.TimeoutExpired: r.append((-99,'hangs'))
        if d[0]==opt and r[0]==r[1]: r.append(r[1]); break
    return name,body,r
if __name__=='__main__':
    jobs=[(k,u) for k,u in enumerate(units()) if only is None or only in u[0]]
    with mp.Pool(4) as pool: res=pool.map(one,jobs,chunksize=64)
    g=collections.OrderedDict(); same=refused=0
    for name,body,(A,Bv,M) in res:
        refused+=A[0]!=0
        if A==Bv or (M is not None and M==Bv): same+=1; continue
        k='crash' if Bv[0] not in(0,1) else 'opt accepts' if A[0] and not Bv[0] else 'only opt refuses' if Bv[0] and not A[0] else 'other message'
        g.setdefault((k,A[1] if k=='opt accepts' else Bv[1]),[]).append((name,body,A,Bv))
    print(len(res),'units,',refused,'refused by cc,',len(res)-same,'differ')
    for (k,m),v in sorted(g.items(),key=lambda x:(x[0][0],-len(x[1]))):
        print(f'{len(v):5} {k}: {m[:110]}'); print('        '+'; '.join(x[0] for x in v[:9])[:230]); print('        '+v[0][1][:150]+'  | cc '+str(v[0][2])[:120])
