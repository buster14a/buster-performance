# regamp.py DRV SEED N: `&` as both operators around `register` names: operands, wrappers, contexts at random, one function a unit, against clang
import random,subprocess,os,sys,glob,concurrent.futures as F
S=os.environ['S']; D=f'{S}/{sys.argv[1]}'; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/ra{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
PRE='struct T { int b; }; struct S { int a; struct T c; int* p; _Complex float z; }; int* pick(int); int g(int); struct S* sp(int); void sink(void*);\n'
def ie(r,d): # an int value with binary &
    o=r.random()
    if d<=0 or o<.25: return r.choice(['r','i','1','s.a','t.a','(r)','(i)','s.c.b','sizeof(int)','_Alignof(int)','sizeof r','sizeof(r)','(int)sizeof(struct S)'])
    if o<.6: return f'{ie(r,d-1)} & {ie(r,d-1)}'
    if o<.75: return f'({ie(r,d-1)})'
    if o<.83: return f'g({ie(r,d-1)})'
    if o<.9: return f'({ie(r,d-1)} ? {ie(r,d-1)} : 2)'
    if o<.95: return f'(int)({ie(r,d-1)})'
    return r.choice(['(int)sizeof(&%s + sizeof(x))','((int)sizeof(&%s + sizeof(x)) + 1)','(&%s == q)','(int)sizeof(*&%s)'])%lv(r,d-1,.15)
def lv(r,d,bad): # an int place; with BAD it may be a register's
    o=r.random()
    if d<=0 or o<.3: return r.choice(['r','s.a','s.c.b','(s.c).b','(s).a','__real__ r'] if r.random()<bad else ['i','t.a','t.c.b','(t.c).b','q[0]','*q','s.p[0]','*s.p'])
    if o<.42: return f'({lv(r,d-1,bad)})'
    if o<.48: return f'__extension__ {lv(r,d-1,bad)}'
    if o<.62: return f'_Generic({ie(r,2)}, int: {lv(r,d-1,bad)}, default: {r.choice([ie(r,d-1),"r","q","sizeof(enum { %s = 3 })"%r.choice(["E9","s"])])})' if r.random()<.6 else f'_Generic(1, char: {ie(r,d-1)}, int: {lv(r,d-1,bad)})'
    if o<.7: return f'__builtin_choose_expr(1, {lv(r,d-1,bad)}, {ie(r,d-1)})'
    if o<.8: return f'*(q + ({ie(r,d-1)}))'
    if o<.87: return f'*pick({ie(r,d-1)})'
    if o<.93: return f'q[{ie(r,d-1)}]'
    return r.choice([f'sp({ie(r,d-1)})->a',f'(sp({ie(r,d-1)}))->c.b',f'(*sp({ie(r,d-1)})).c.b',f'(x ? q : pick({ie(r,d-1)}))[{ie(r,d-1)}]'])
def cx(r):
    b=r.choice(['s.z','(s).z','(s.z)','t.z','(t.z)','sp(1 & r)->z','(*sp(r & 1)).z','_Generic(1, int: t.z, default: s.z)','__builtin_choose_expr(1, t.z, s.z)'])
    e=f'{r.choice(["__real__","__imag__"])} {b}'; return r.choice([e,f'({e})',f'__extension__ {e}'])
def one(k):
    r=random.Random(seed*1000003+k); A=lambda: f'&{lv(r,3,.12)}'
    st=r.choice([lambda:f'q = {A()};',lambda:f'x = sizeof({A()});',lambda:f'x = sizeof(({A()}));',lambda:f'sink({A()});',lambda:f'sink(({A()}));',lambda:f'if ({A()}) x = 1;',lambda:f'x = q == {A()};',lambda:f'x = {ie(r,2)};',
      lambda:f'if (x) {A()};',lambda:f'{A()};',lambda:f'sink(&{cx(r)});',lambda:f'x = sizeof(&{cx(r)});',lambda:f'if (&{cx(r)}) x = 1;',lambda:f'{{ }} {A()};',lambda:f'x = (long){A()} & {ie(r,1)};',lambda:f'x = *{A()};',lambda:f'x = *({A()}) & {ie(r,1)};',lambda:f'int* z = {A()}; (void)z;',lambda:f'return {A()};',lambda:f'x = i++ & {ie(r,1)};',lambda:f'q = x ? {A()} : {A()};',lambda:f'q = (x, {A()});',lambda:f'(*{A()})++;',lambda:f'x = (int)sizeof(int[({ie(r,1)}) + 1 > 0 ? 1 : 2]) & {ie(r,1)};'])
    t=PRE+f'int* f(register int r, int i, register struct S s, struct S t, int* q, long x) {{ {st()} {st()} return q; }}\n'; u=f'{W}/{k}.c'; open(u,'w').write(t)
    q=lambda c: subprocess.run(['timeout','-s','KILL','20',*c],capture_output=True,text=True)
    c=q([CL,'-std=gnu17','-w','-fsyntax-only',u]).returncode!=0
    v=[q([f'{D}/{d}',*(['-O2'] if d=='buster-opt' else []),'-w','-c',u,'-o',f'{u}.{d}.o']).returncode for d in ('buster-cc','buster-opt')]
    for x in glob.glob(u+'*'): os.remove(x)
    return (c,v,t)
with F.ThreadPoolExecutor(4) as X: R=list(X.map(one,range(N)))
bad=[x for x in R if any((y!=0)!=x[0] or y not in (0,1) for y in x[1])]
print(N,'functions, refused by clang',sum(x[0] for x in R),'differ',len(bad))
for x in bad[:10]: print(x[0],x[1],x[2].split('\n')[1][90:])
