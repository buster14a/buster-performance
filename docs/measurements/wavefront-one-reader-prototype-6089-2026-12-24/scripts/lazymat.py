#!/usr/bin/env python3
# lazymat.py CC OPT [MAIN] [-O LEVEL]: declarations that are parsed late, with an error in them, and each way to use one. Compares the verdicts.
import sys,subprocess,re,os,multiprocessing as mp,collections
S='/tmp/claude-0/s/895168080754/scratchpad'; a=sys.argv[1:]; level='-O2'
if '-O' in a: i=a.index('-O'); level=a[i+1]; del a[i:i+2]
cc,opt=a[0],a[1]; main=a[2] if len(a)>2 else None; D=S+'/lm'; os.makedirs(D,exist_ok=True)
PAR={'ok':'int a, int* b','ok0':'void','okvar':'int a, ...','expr':'arr + 6','unknown':'nope x','twice':'int a, int a','noname':'int a, int b[','struct':'struct Q { int x } s','nocomma':'int a int b','undecl':'int a[sizeof(nope)]','voidtwo':'void, int b','voidname':'void v','storage':'static int x','nested':'int f(int g(nope))','inc':'struct Nowhere s','semi':'int a; int b','num':'3','attr':'int a __attribute__((nope','fnarr':'int f[2](void)','retarr':'int (*f)(void)[2]'}
FU={'none':'','stmt':'p;','void':'(void)p;','call0':'p();','call1':'p(1);','callk':'k = p(1, 0) != 0;','value':'v = p;','cast':'v = (void*)p;','addr':'v = &p;','deref':'v = *p;','dderef':'v = **p;','not':'k = !p;','cmp':'k = p != 0;','cmpf':'k = p == other;','cond':'v = k ? p : 0;','condb':'k = p ? 1 : 2;','if':'if (p) k = 1;','while':'while (p) break;','and':'k = p && k;','size':'k = sizeof(p);','sized':'k = sizeof(*p);','sizec':'k = sizeof(p(1));','align':'k = _Alignof(p);','typeof':'__typeof__(p) *q = 0; (void)q;','typeofc':'__typeof__(p(1)) q = 0; (void)q;','auto':'__auto_type q = p; (void)q;','arg':'take(p);','argv':'var("", p);','ret':'return (long)p;','static':'static void* q = (void*)p; v = q;','init':'void* q[2] = { (void*)p, 0 }; v = q[0];','struct':'struct T { void* x; } q = { .x = (void*)p }; v = q.x;','generic':'k = _Generic(p, int: 1, default: 2);','plus':'v = p + 1;','comma':'v = (k, p);','stmtex':'v = ({ p; });','asm':'__asm__("" : : "r"(p));','int':'k = (long)p;','bool':'_Bool q = p; k = q;','constp':'k = __builtin_constant_p(p);','redecl':'extern int* p(int, int*); p(1, 0);','paren':'(p)(1);','starcall':'(*p)(1);','fnptr':'int* (*q)(int) = p; q(1);'}
BOD={'ok':'int a; int b;','okbits':'int a : 3; int b;','nosemi':'int a; int b','twice':'int a; int a;','nocomma':'int a b;','unknown':'nope a; int b;','array':'int a[; int b;','neg':'int a[-1]; int b;','undecl':'int a[nope]; int b;','bits':'int a : 40; int b;','bitsf':'float a : 3; int b;','inc':'struct Nowhere a; int b;','void':'void a; int b;','fn':'int a(void); int b;','init':'int a = 1; int b;','self':'struct S a; int b;','static':'static int a; int b;','flex':'int a[]; int b;','num':'3; int a, b;','nested':'struct { int x y; } a; int b;','enum':'enum { A = nope } a; int b;'}
SU={'none':'','ptr':'v = sp;','deref':'(void)*sp;','size':'k = sizeof(struct S);','sizeo':'k = sizeof(*sp);','align':'k = _Alignof(struct S);','member':'k = sp->a != 0;','memberb':'k = sp->b;','copy':'*sp = *sq;','local':'struct S x; v = &x;','inits':'struct S x = { 0 }; v = &x;','arith':'v = sp + 1;','index':'v = &sp[1];','diff':'k = sp - sq;','inc':'sp++;','cmp':'k = sp == sq;','not':'k = !sp;','cast':'v = (struct S*)v;','lit':'v = &(struct S){ 0 };','offset':'k = __builtin_offsetof(struct S, b);','array':'struct S x[2]; v = x;','typeof':'__typeof__(*sp) x; v = &x;','static':'static struct S x; v = &x;','addrm':'v = &sp->b;','cond':'*sp = k ? *sp : *sq;','call':'retS();','args':'takeS(*sp);','ret':'return sizeof(*sp);','global':'v = &gs;','vaarg':'__builtin_va_list ap; __builtin_va_start(ap, k); (void)__builtin_va_arg(ap, struct S); __builtin_va_end(ap);','extern':'extern struct S es; v = &es;','ptrptr':'struct S** x = &sp; v = *x;'}
PRE='int arr[8]; void* v; int k; int* other(int, int*); void take(void*); int var(const char*, ...);\n'
def units():
    for pn,p in PAR.items():
        for kind in ('','static ','__attribute__((noreturn)) '):
            for un,u in FU.items(): yield f'{kind}p({pn}) {un}',PRE+f'{kind}int* p({p});\nlong f(int k0) {{ {u} return 0; }}\n'
        for un,u in FU.items(): yield f'static f p({pn}) {un}',PRE+f'int* p({p});\nstatic long f(int k0) {{ {u} return 0; }}\nlong g(void) {{ return f(1); }}\n'
    for bn,b in BOD.items():
        for un,u in SU.items():
            yield f'S({bn}) {un}',PRE+f'struct S {{ {b} }};\nextern struct S *sp, *sq; struct S retS(void); void takeS(struct S);\n'+('extern struct S gs;\n' if un=='global' else '')+f'long f(int k, ...) {{ {u} return 0; }}\n'
            yield f'tS({bn}) {un}',PRE+f'typedef struct S {{ {b} }} T;\nextern T *sp, *sq; T retS(void); void takeS(T);\n'+('extern T gs;\n' if un=='global' else '')+f'long f(int k, ...) {{ {u} return 0; }}\n'
def run(d,p,o):
    r=subprocess.run(d+['-w','-c',p,'-o',o],capture_output=True,text=True); return r.returncode,re.sub(r'^.*compile failed \([^)]*\): ','',r.stderr.split('\n')[0])[:120]
def work(x):
    n,(name,u)=x; p=f'{D}/{os.getpid()}.c'; open(p,'w').write(u); A=run([cc],p,p+'.a'); B=run([opt,level],p,p+'.b'); M=run([main,level],p,p+'.m') if main else (-1,'')
    return name,u,A,B,M
if __name__=='__main__':
    with mp.Pool(4) as pool: res=pool.map(work,enumerate(units()),chunksize=16)
    print(len(res),'units,',sum(r[2][0]==1 for r in res),'refused by cc'); k=collections.defaultdict(list)
    for name,u,A,B,M in res:
        if A[0] not in(0,1) or B[0] not in(0,1): k[('crash',f'cc {A} opt {B}')].append((name,u,A,B,M))
        elif A[0]!=B[0]: k[('opt accepts' if A[0] else 'only opt refuses',(A if A[0] else B)[1])].append((name,u,A,B,M))
        elif A[0] and A[1]!=B[1]: k[('other message',B[1])].append((name,u,A,B,M))
    for (c,m),v in sorted(k.items(),key=lambda x:(x[0][0],-len(x[1]))):
        same=sum(x[4]==x[3] for x in v); print(f'{len(v):5} {c}: {m}   (main the same: {same})'); print('        '+'; '.join(x[0] for x in v if x[4]!=x[3])[:230])
