# vgen.py SEED OUTDIR: a.c and b.c, a program on vectors whose functions are split between the two files
import random, sys
seed, out = int(sys.argv[1]), sys.argv[2]
R = random.Random(seed)
import os
MAXOUT = 64-2
SHUFFLES = float(os.environ.get('SHUFFLES','.2'))
INT = [('signed char',1,1),('unsigned char',1,0),('short',2,1),('unsigned short',2,0),('int',4,1),('unsigned',4,0),('long long',8,1),('unsigned long long',8,0)]
FP = [('float',4,2),('double',8,2)]
types = []
for size in (4,8,16,32,64):
    for n,l,s in INT+FP:
        if l <= size: types.append((f"V{size}{'f' if s==2 else 's' if s else 'u'}{l*8}", n, l, s, size))
hdr = 'int printf(const char*, ...);\ntypedef unsigned long long u64;\nextern u64 H;\nvoid mix(const void* p, int n);\n'
for t in types: hdr += f"typedef {t[1]} {t[0]} __attribute__((vector_size({t[4]})));\n"
hdr += 'typedef struct { V16s32 v; int k; } S1;\ntypedef struct { char c; V32u8 v; } S2;\ntypedef union { V16u8 v; unsigned w[4]; } U1;\n'
def cnt(t): return t[4]//t[2]
def const(t):
    if t[3]==2: return R.choice(['1.5','-2.25','3.0','0.125','1000.0','-7.0'])+('f' if t[2]==4 else '')
    b = t[2]*8
    v = R.choice([0,1,2,3,5,7,(1<<(b-1))-1,(1<<b)-1,1<<(b-1),R.getrandbits(b)])
    return f"({t[1]}){v}ull" if b==64 else f"({t[1]}){v}u"
def lit(t):
    k = R.choice([cnt(t),cnt(t),R.randint(1,cnt(t))])
    c = [const(t) for _ in range(k)]
    if R.random()<.2: c = [const(t)]*cnt(t)
    if R.random()<.5 and scal: 
        for i in range(k):
            if i<len(c) and R.random()<.5: c[i] = f"({t[1]})({sexpr()})" if t[3]!=2 else f"({t[1]})(({sexpr()}) & 255)"
    return f"({t[0]}){{ {', '.join(c)} }}"
scal, vecs = [], []
def sexpr(d=0):
    r = R.random()
    if scal and r<.5: return R.choice(scal)
    if vecs and r<.75:
        t,n = R.choice(vecs)
        i = R.choice([str(R.randrange(cnt(t))), f"({R.choice(scal)} & {cnt(t)-1})" if scal else '0'])
        return f"(int)({n}[{i}] > 1)" if t[3]==2 else f"(int){n}[{i}]"
    return str(R.randint(-9,99))
def same(t): return [n for x,n in vecs if x is t]
def expr(t, d):
    r = R.random()
    s = same(t)
    if d<=0 or r<.12:
        return R.choice(s) if s and R.random()<.75 else lit(t)
    if cnt(t)<=MAXOUT and R.random()<SHUFFLES:
        u=R.choice([x for x in types if x[1]==t[1]]); n,m=cnt(u),cnt(t); k=R.randrange(7); per=max(1,min(16,t[4],u[4])//t[2])
        if k==0: at=[R.randrange(2*n) for _ in range(m)]
        elif k==1:
            f=R.randrange(2*n); at=[(f+i)%(2*n) for i in range(m)]
        elif k==2: # two in turn, from a place in each
            f,g=R.randrange(2*n),R.randrange(2*n); at=[((g if i&1 else f)+i//2)%(2*n) for i in range(m)]
        elif k==3: # the halves' lanes of each 16 bytes, as unpacks have them
            h=R.choice([0,per//2]); x,y=R.choice([(0,n),(n,0),(0,0),(n,n)]); at=[((y if i&1 else x)+(i//per*per)%n+h+(i%per)//2)%(2*n) for i in range(m)]
        elif k==4: at=[R.randrange(2*n)]*m
        elif k==5: # whole blocks
            b=max(1,min(per,R.choice([1,2,4,per]))); o=[R.randrange(2*n//b) for _ in range(m//b+1)]; at=[(o[i//b]*b+i%b)%(2*n) for i in range(m)]
        else: # 32-bit lanes of two blocks of 16 bytes
            q=max(1,4//t[2]); o=[R.randrange(max(1,2*n//per))*per for _ in range(2)]; at=[(o[(i%per)//max(1,per//2)&1]+R.randrange(max(1,per//q))*q+i%q)%(2*n) if q==1 else (o[(i%per)//max(1,per//2)&1]+((i//q*3+1)%max(1,per//q))*q+i%q)%(2*n) for i in range(m)]
        return f"__builtin_shufflevector({expr(u,d-1)}, {expr(u,d-1)}, {', '.join(map(str,at))})"
    if t[4]==16 and R.random()<SHUFFLES/2:
        I='__builtin_ia32_'; k=R.randrange(4); V=lambda n: next(x for x in types if x[0]==n)
        if t[3]==2: pass
        elif k==0: return f"({t[0]}){I}pshufd({expr(V('V16s32'),d-1)}, {R.randrange(256)})"
        elif k==1: return f"({t[0]}){I}pmuludq128({expr(V('V16s32'),d-1)}, {expr(V('V16s32'),d-1)})"
        else: return f"({t[0]}){I}{R.choice(['psllqi128','psrlqi128'])}({expr(V('V16s64'),d-1)}, {R.choice([str(R.randrange(70)),sexpr()])})"
    if r<.2:
        c=[x for x in types if x[4]==t[4]]; u=R.choice(c)
        if u[3]!=2 and t[3]==2: # bits as floats may be NaN: mask
            return f"({t[0]})((({u[0]}){expr(u,d-1)}) & ({u[0]})(({t[0]}){{}} + 1))"
        return f"({t[0]}){expr(u,d-1)}"
    if r<.27: return f"({sexpr()} > 3 ? {expr(t,d-1)} : {expr(t,d-1)})"
    if r<.35 and [f for f in fns if f[1] is t]: return call(R.choice([f for f in fns if f[1] is t]), d-1)
    if r<.41:
        lane = R.random()<.5
        return f"({{ {t[0]} q = {expr(t,d-1)}; q{'[%d]'%R.randrange(cnt(t)) if lane else ''} {R.choice((['='] if lane else [])+['+=','-=']+(['*='] if t[3]!=2 else []))} 3; q; }})"
    if t[3]==2:
        if r<.5: return f"(-{expr(t,d-1)})"
        op = R.choice('+-*+-*/')
        if op=='/': return f"({expr(t,d-1)} / {const(t).replace('-','')})"
        if R.random()<.2: return f"({expr(t,d-1)} {op} {const(t)})"
        return f"({expr(t,d-1)} {op} {expr(t,d-1)})"
    if r<.48: return f"({R.choice('-~+')}{expr(t,d-1)})"
    if r<.6:
        c=[x for x in types if x[4]==t[4] and x[2]==t[2]]; u=R.choice(c); op=R.choice(['==','!=','<','<=','>','>='])
        rhs = expr(u,d-1) if R.random()<.8 else const(u)
        return f"({t[0]})({expr(u,d-1)} {op} {rhs})"
    if r<.72:
        b=t[2]*8; op=R.choice(['<<','>>'])
        k=R.random()
        if k<.4: return f"({expr(t,d-1)} {op} {R.randrange(b)})"
        if k<.7: return f"({expr(t,d-1)} {op} ({sexpr()} & {b-1}))"
        return f"({expr(t,d-1)} {op} ({expr(t,d-1)} & {b-1}))"
    if r<.8:
        op=R.choice('/%')
        if t[3]==1: # no overflow: a dividend without the least value, a divisor from 1 up
            m=(1<<(t[2]*8-1))-1
            return f"(({expr(t,d-1)} & {m}{'ll' if t[2]==8 else ''}) {op} (({expr(t,d-1)} & 15) + 1))"
        return f"({expr(t,d-1)} {op} ({expr(t,d-1)} | 1))"
    op=R.choice(['+','-','*','&','|','^'])
    if R.random()<.2: 
        a,b=expr(t,d-1),const(t)
        return f"({a} {op} {b})" if R.random()<.5 else f"({b} {op} {a})"
    return f"({expr(t,d-1)} {op} {expr(t,d-1)})"
def call(f,d):
    a=[]
    for p in f[2]: a.append(sexpr() if p=='int' else '1.5' if p=='double' else expr(p,min(d,1)))
    return f"{f[0]}({', '.join(a)})"
fns=[]; protos=''; files=['','']
use=[t for t in types]
for i in range(9):
    favs=R.sample(use,5)+[t for t in types if t[4]==16 and R.random()<.3]
    favs=[x for x in favs if x[0] not in ('V8f64','V4f32')] or [types[0]]
    rt=R.choice(favs); np=R.choice([1,2,2,3,11]); ps=[R.choice([x for x in favs if x[4]<=(16 if np>9 else 64)]+['int','double']) for _ in range(np)]
    if sum(p[4] for p in ps if p not in('int','double') and p[4]>16)>64: ps=ps[:1]
    scal=['g']; vecs=[]
    sig=[]
    for j,p in enumerate(ps):
        if p in('int','double'): sig.append(f"{p} p{j}"); 
        else: sig.append(f"{p[0]} p{j}"); vecs.append((p,f"p{j}"))
        if p=='int': scal.append(f"p{j}")
    b=''
    for j in range(R.randint(2,6)):
        t=R.choice(favs); b+=f"    {t[0]} v{j} = {expr(t,2)};\n"; vecs.append((t,f"v{j}"))
        k=R.random()
        if vecs and R.random()<.3:
            u,n=R.choice(vecs); w=R.choice([f"({n})",f"(({n}))",f"_Generic(0, int: {n})",n])
            at=R.choice([str(R.randrange(cnt(u))),'g & %d'%(cnt(u)-1)])
            b+="    "+R.choice([f"{w}[{at}] = {R.choice(scal)} & 7;",f"({w}[{at}]) += {R.choice(scal)} & 7;",f"{w}[{at}]++;",f"--{w}[{at}];"])+"\n"
        if k<.25: b+=f"    v{j}[{R.choice([str(R.randrange(cnt(t))),'g & %d'%(cnt(t)-1)])}] {R.choice(['=','+='])} {R.choice(scal)} & 7;\n"
        elif k<.4: b+=f"    for (int i = 0; i < 3; i += 1) {{ v{j} = {expr(t,2)}; }}\n"
        elif k<.5: b+=f"    v{j} {R.choice(['+=','-=','*='])} {expr(t,1)};\n"
        elif k<.55 and t[0]=='V16s32': b+=f"    {{ S1 s = {{ v{j}, 3 }}; s.v += s.k; S1 z = s; v{j} = z.v; }}\n"
        elif k<.6: b+=f"    {{ {t[0]} *q = &v{j}; *q = *q + *q; }}\n"
        s=R.random()
        if s<.3: b+=f"    if ({sexpr()} > {R.randint(0,40)}) {{ v{j} = {expr(t,1)}; }}\n"
    for t,n in vecs[-3:]: b+=f"    mix(&{n}, sizeof({n}));\n" if R.random()<.5 else f"    {{ {t[0]} z = {n}; mix(&z, sizeof(z)); }}\n"
    b+=f"    return {expr(rt,2)};\n"
    st = R.random()<.3
    text=f"{'static ' if st else ''}{rt[0]} f{seed}_{i}({', '.join(sig)})\n{{\n    int g = {R.randint(0,60)};\n{b}}}\n"
    f=(f"f{seed}_{i}",rt,ps)
    which=R.randrange(2)
    if st: which=1  # and visible there only: main's file
    else: protos+=f"{rt[0]} f{seed}_{i}({', '.join(sig)});\n"
    files[which]+=text+'\n'
    if not st: fns.append(f)
    else: last_static=f
scal=[]; vecs=[]
m='int main(void)\n{\n    int g = 5;\n'
scal=['g']
for f in fns:
    for k in range(3): m+=f"    {{ {f[1][0]} r = {call(f,1)}; mix(&r, sizeof(r)); }}\n    printf(\"{f[0]} %llx\\n\", H);\n"
m+='    return 0;\n}\n'
mix='''u64 H = 1469598103934665603ull;
void mix(const void* p, int n) { const unsigned char* c = p; for (int i = 0; i < n; i += 1) { H = (H ^ c[i]) * 1099511628211ull; } }
'''
open(out+'/a.c','w').write(hdr+protos+files[0]); open(out+'/b.c','w').write(hdr+protos+files[1]+mix+m)
