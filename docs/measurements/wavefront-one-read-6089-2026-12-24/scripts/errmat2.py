#!/usr/bin/env python3
# errmat2.py: errmat.py's contexts without parentheses around the operand, more operands, and more types to convert to.
# errmat.py CC OPT [MAIN] [-O LEVEL] [-only TEXT]: each operand kind with each operator and in each place. Compares the verdicts of buster-wf-cc and buster-wf-opt.
import sys,subprocess,re,os,multiprocessing as mp,collections
S='/tmp/claude-0/s/895168080754/scratchpad'; a=sys.argv[1:]; level='-O2'; only=None
if '-O' in a: i=a.index('-O'); level=a[i+1]; del a[i:i+2]
if '-only' in a: i=a.index('-only'); only=a[i+1]; del a[i:i+2]
cc,opt=a[0],a[1]; main=a[2] if len(a)>2 else None
D=S+'/em2'; os.makedirs(D,exist_ok=True)
PRE='''typedef int V4 __attribute__((vector_size(16))); typedef float F4 __attribute__((vector_size(16))); typedef long L8 __attribute__((vector_size(64))); typedef int V2i __attribute__((vector_size(8))); typedef float V2f __attribute__((vector_size(8))); typedef char V4c __attribute__((vector_size(4))); typedef double D2 __attribute__((vector_size(16))); typedef double D1 __attribute__((vector_size(8))); typedef double D4 __attribute__((vector_size(32))); typedef long L2 __attribute__((vector_size(16))); typedef unsigned char B16 __attribute__((vector_size(16))); typedef long V1 __attribute__((vector_size(8)));
struct S { int a; int b : 5; }; union U { int a; float b; }; struct N; enum E { E0, E1 }; struct Big { long x[5]; };
int i; char c; short h; _Bool t; unsigned long ul; long long ll; __int128 q; float f; double d; long double ld; _Complex double z; enum E e; const int ci = 3; _Atomic int ai; volatile int vi;
int *p; void *vp; char *cp; const char *ccp; struct S *sp; struct N *np; int (*fp)(int); int **pp; double *dp; int (*ap)[4]; int arr[4]; struct S s; union U u; struct Big big; V4 v; F4 fv; L8 lv; V2i v2; V2f f2; V4c c4; D2 d2; D1 d1; struct S16 { long x, y; } s16; struct S8 { long long x; } s8;
int fn(int); void vfn(void); struct S sfn(void); int nop(); int two(int, double); int var(const char*, ...); double dfn(int); char cfn(int); int* pfn(int); long lfn(int); int dvar(double, ...); int svar(struct S, int, ...); int pvar(int*, int, ...);
'''
K={'v8':'v2','v8f':'f2','v4':'c4','s16':'s16','s8':'s8','int':'i','char':'c','bool':'t','ulong':'ul','i128':'q','bits':'s.b','float':'f','double':'d','ldouble':'ld','complex':'z','enum':'e','constint':'ci','atomic':'ai','zero':'0','one':'1','fone':'1.5',
   'ptr':'p','voidptr':'vp','charptr':'ccp','structptr':'sp','incptr':'np','fnptr':'fp','ptrptr':'pp','arrptr':'ap','arr':'arr','str':'"ab"','fn':'fn','struct':'s','union':'u','big':'big','sret':'sfn()','void':'vfn()','null':'(void*)0','vec':'v','fvec':'fv','lvec':'lv','addr':'&i','deref':'*p','rval':'(i + 1)','cast':'(char)i','stmt':'({ i; })','cond':'(i ? p : 0)','cmp':'(i < 3)','dfn':'dfn','vfn':'vfn','sfn':'sfn','cfn':'cfn','pfn':'pfn','lfn':'lfn','nopfn':'nop','d2':'d2','d1':'d1','short':'h','vint':'vi','callp':'pfn(1)','calld':'dfn(1)','lit':'(struct S){ 1 }','litarr':'(int[]){ 1, 2 }','wstr':'L"ab"','chr':"'a'",'big1':'0x100000000','post':'i++','asg':'(i = 1)','comma':'(i, p)','undecl':'nowhere','label':'&&lab','swi':'sizeof(int)','np0':'(char*)0'}
B=['+','-','*','/','%','&','|','^','<<','>>','<','==','&&','||',',']
AS=['=','+=','-=','*=','%=','&=','<<=']
U={'neg':'-(%s)','plus':'+(%s)','not':'~(%s)','lnot':'!(%s)','star':'*(%s)','addr':'&(%s)','preinc':'++(%s)','postdec':'(%s)--','sizeof':'sizeof(%s)','call0':'(%s)()','call1':'(%s)(7)','dot':'(%s).a','arrow':'(%s)->a','idx':'(%s)[1]','idxr':'1[%s]','idxd':'arr[%s]','real':'__real__(%s)','paren':'(%s)','starstar':'**(%s)','amp2':'&&(%s)'}
P={'if':'if (%s) i = 1;','while':'while (%s) i = 1;','do':'do i = 1; while (%s);','for':'for (; %s;) i = 1;','switch':'switch (%s) { case 1: i = 2; }','return':'return %s;','condl':'i = (%s) ? 1 : 2;','case':'switch (i) { case %s: i = 2; }',
   'argi':'fn(%s);','arg2':'two(1, %s);','argv':'var("", %s);','argk':'nop(%s);','stmt':'%s;','goto':'goto *(%s);','asmi':'__asm__("" : : "r"(%s));','asmo':'__asm__("" : "=r"(%s));','bfw':'struct { int x : %s; } y;','vla':'int y[%s]; y[0] = 1;','align':'_Alignas(%s) int y;','sassert':'_Static_assert(%s, "x");','typeof':'__typeof__(%s) y; (void)&y;','autot':'__auto_type y = %s; (void)&y;'}
T={'double':'double','charT':'char','shortT':'short','longT':'long','ulongT':'unsigned long','cfloat':'_Complex float','F128':'__float128','d2T':'D2','d1T':'D1','d4T':'D4','l2T':'L2','b16T':'B16','v1T':'V1','v2T':'V2i','f2T':'V2f','v4cT':'V4c','darr':'double[2]','parr':'int*[2]','sarr':'struct S[2]','carr':'char[4]','dstruct':'struct { double d; }','pstruct':'struct { int* p; }','sstruct':'struct { struct S s; }','int':'int','bool':'_Bool','i128':'__int128','float':'float','ldouble':'long double','complex':'_Complex double','ptr':'int*','voidptr':'void*','structptr':'struct S*','fnptr':'int (*)(int)','struct':'struct S','big':'struct Big','union':'union U','void':'void','vec':'V4','fvec':'F4','arr':'int[4]','enum':'enum E','fnty':'int (int)'}
def decl(t,n):
    m=re.match(r'(.*\(\*)(\).*)',t)
    if m: return m.group(1)+n+m.group(2)
    m=re.match(r'([\w ]+?\*?)(\[.*|\s*\(int\))$',t)
    return m.group(1)+' '+n+m.group(2) if m else t+' '+n
U2={'neg':'-%s','plus':'+%s','not':'~%s','lnot':'!%s','star':'*%s','addr':'&%s','preinc':'++%s','predec':'--%s','postinc':'%s++','postdec':'%s--','sizeof':'sizeof %s','call0':'%s()','call1':'%s(7)','call2':'%s(7, 8)','dot':'%s.a','arrow':'%s->a','idx':'%s[1]','idxr':'1[%s]','idxd':'arr[%s]','idxp':'p[%s]','idxv':'v[%s]','idxd2':'d2[%s]','idxap':'ap[1][%s]','real':'__real__ %s','imag':'__imag__ %s','amp2':'&&%s','negneg':'- -%s','mul':'2 * %s','rmul':'%s * 2','fmul':'1.5 * %s','rfmul':'%s * 1.5','addi':'i + %s','radd':'%s + i','ptradd':'p + %s','ptrsub':'p - %s','cmpp':'p == %s','cmpi':'i < %s','cmpd':'d < %s','land':'i && %s','rland':'%s || i','comma':'i, %s','shl':'i << %s','rshl':'%s << 1','andl':'i & %s','cond1':'i ? %s : 0','cond2':'i ? 1.5 : %s','cond3':'i ? p : %s','elvis':'%s ?: 1','gen':'_Generic(%s, int: 1, default: 2)','gen2':'_Generic(1, int: %s, default: 0)','cexp':'__builtin_choose_expr(1, %s, 0)','cp':'__builtin_constant_p(%s)','expect':'__builtin_expect(%s, 1)','bswap':'__builtin_bswap32(%s)','abs':'__builtin_abs(%s)','fabs':'__builtin_fabs(%s)','sqrt':'__builtin_sqrt(%s)','popc':'__builtin_popcountl(%s)','mset':'__builtin_memset(cp, %s, 4)','mset2':'__builtin_memset(%s, 0, 4)','mcpy':'__builtin_memcpy(cp, %s, 4)','slen':'__builtin_strlen(%s)','aload':'__atomic_load_n(%s, 0)','aadd':'__atomic_fetch_add(p, %s, 5)','sadd':'__sync_fetch_and_add(%s, 1)','ovf':'__builtin_add_overflow(i, %s, &i)','ovf2':'__builtin_add_overflow(1, 2, %s)','alloca':'__builtin_alloca(%s)','shuf':'__builtin_shuffle(v, %s)','cvt':'__builtin_convertvector(%s, V4)','off':'__builtin_offsetof(struct S, a[%s])','vadd':'v + %s','vcmp':'v == %s','fvadd':'fv + %s','fvmul':'%s * fv','d2mul':'d2 * %s','vshl':'v << %s','vnot':'v ^ %s','vcond':'v ? %s : v'}
A2={'ai':'ai = %s;','ai+':'ai += %s;','h':'h = %s;','t':'t = %s;','bf':'s.b = %s;','bf+':'s.b += %s;','d+':'d += %s;','p+':'p += %s;','p-':'p -= %s;','cp':'cp = %s;','v+':'v += %s;','v':'v = %s;','fv*':'fv *= %s;','vi':'v[1] = %s;','d2i':'d2[1] = %s;','v2':'v2 = %s;','s':'s = %s;','sm':'s.a = %s;','spm':'sp->a = %s;','ld':'ld = %s;','z':'z = %s;','z+':'z += %s;','q':'q = %s;','q/':'q /= %s;','e':'e = %s;','ap':'arr[1] = %s;','api':'*p = %s;','fp':'fp = %s;','vi*':'vi *= %s;','ul>>':'ul >>= %s;','c|':'c |= %s;'}
C2={'dvar':'dvar(%s);','dvar2':'dvar(1, %s);','svar':'svar(%s);','svar1':'svar(s, %s);','svar2':'svar(s, 1, %s);','pvar1':'pvar(%s, 1);','pfn':'pfn(%s);','fpc':'fp(%s);','fpc2':'(*fp)(1, %s);','sfn':'sfn(%s);','two0':'two(%s);','two1':'two(%s, 1);','vfn':'vfn(%s);','printf':'extern int printf(const char*, ...); printf("%%d", %s);','ret0':'if (i) return %s; '}
def units():
    ks=list(K)
    for x in ks:
        for n,g in U2.items(): yield f'{n} {x}',f'(void)({g%K[x]});','int'; yield f'{n} {x} int',f'i = {g%K[x]};','int'; yield f'{n} {x} dbl',f'd = {g%K[x]};','int'; yield f'{n} {x} stmt',f'{g%K[x]};','int'
        for n,g in A2.items(): yield f'{n} {x}',g%K[x],'int'; yield f'{n} {x} val',f'i = ({(g%K[x])[:-1]});','int'
        for n,g in C2.items(): yield f'{n} {x}',g%K[x],'int'
        for n,g in P.items(): yield f'{n} {x}',g%K[x],'int'
        for n,ty in T.items():
            yield f'cast {n} {x}',f'(void)({ty}){K[x]};','int'; yield f'castr {n} {x}',f'return ({ty}){K[x]};',ty if n not in('arr','fnty','darr','parr','sarr','carr') and 'struct {' not in ty else 'int'; yield f'casti {n} {x}',f'i = ({ty}){K[x]};','int'
            yield f'init {n} {x}',decl(ty,'y')+f' = {K[x]}; (void)&y;','int'; yield f'brace {n} {x}',decl(ty,'y')+f' = {{ {K[x]} }}; (void)&y;','int'; yield f'brace2 {n} {x}',decl(ty,'y')+f' = {{ 1, {K[x]} }}; (void)&y;','int'
            yield f'static {n} {x}','static '+decl(ty,'y')+f' = {K[x]}; (void)&y;','int'; yield f'sbrace {n} {x}','static '+decl(ty,'y')+f' = {{ {K[x]} }}; (void)&y;','int'; yield f'lit {n} {x}',f'(void)({ty}){{ {K[x]} }};','int'
            if n not in('arr','fnty','darr','parr','sarr','carr') and 'struct {' not in ty:
                yield f'ret {n} {x}',f'return {K[x]};',ty
                yield f'arg {n} {x}',f'extern void g({decl(ty,"")}); g({K[x]});' if n!='void' else ';','int'; yield f'argv {n} {x}',f'extern void g({decl(ty,"")}, ...); g({K[x]}, {K[x]});' if n!='void' else ';','int'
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
