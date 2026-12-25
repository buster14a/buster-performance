# gen3.py: random C functions, an order of their reads that C allows or forbids, and the rule that says which, from C17's words:
#  - 6.5p3 and the sequence points (deps), for reads among themselves too
#  - 6.5.2.4p2, 6.5.16.2p3: n++ and n += E are one evaluation against a call (rmw)
#  - 6.5.2.2p10: nothing comes between what a called function does (bodies)
#  - 6.7.9p23: the elements of an initializer list don't mix (lists)
# Calls and writes keep the order of clang's code. Steps are numbered in clang's order.
import itertools, os, random, re, sys
HEAD='''typedef unsigned u32; typedef unsigned long u64;
struct Q { u32 a; u32 b; }; struct S { u32 x; u32 y; }; struct W { u32 x; u32 y; u32 z; }; struct M { u32 v[6]; }; struct B { u32 a : 5; u32 b : 11; u32 c; };
struct P { u32 a; struct Q* q; u32 (*fn)(u32); u32* w; struct M* m; };
enum { K2 = 2, K3 = 3, K5 = 5, K7 = 7 };
extern u32 g0, g1, g2, n0, n1, m1; extern signed char c0; extern unsigned short h0; extern u64 l0; extern u32 t[8]; extern struct S s; extern struct M m; extern struct Q qs[4]; extern struct P* gp; extern struct B bf; extern u32 (*fns[2])(u32);
extern u32 ea(void), eb(void), ec(void), e1(u32), e2(u32, u32), e3(u32, u32, u32), es(struct S, u32), ew(struct W, u32), em(struct M, u32); extern struct S ss(u32);
'''
BODIES='''static u32 inl(u32 x) { u32 w = g1; u32 u = ec(); return x + w * 2u + u + g2; }
static u32 inm(u32 x) { m1 = g1 + x; u32 u = ea(); u32 v = eb(); return u + v * g2; }
static u32 get(void) { return g1; }
static u32 getq(struct P* r) { return r->q->b; }
static u32 pick(u32 x) { return g0 ? g2 + x : g1; }
static u32 step(void) { return m1++; }
'''
# a read as C text, its precedence, and the steps to it (name of the pointer's type, then text with {} for the pointer before)
READS=[("g0",16,["u32|g0"]),("g1",16,["u32|g1"]),("g2",16,["u32|g2"]),("p->a",15,["u32|p->a"]),("*z",14,["u32|*z"]),("t[2]",15,["u32|t[2]"]),("s.y",15,["u32|s.y"]),
 ("(u32)c0",14,["u32|(u32)c0"]),("(u32)h0",14,["u32|(u32)h0"]),("(u32)l0",14,["u32|(u32)l0"]),("qs[1].b",15,["u32|qs[1].b"]),("bf.b",15,["int|bf.b"]),("c0",16,["int|c0"]),
 ("p->q->b",15,["struct Q*|p->q","u32|{}->b"]),("*p->w",14,["u32*|p->w","u32|*{}"]),("gp->a",15,["struct P*|gp","u32|{}->a"]),("gp->q->b",15,["struct P*|gp","struct Q*|{}->q","u32|{}->b"]),("p->m->v[3]",15,["struct M*|p->m","u32|{}->v[3]"]),("(*gp).a",15,["struct P*|gp","u32|{}->a"])]
class N:
    def __init__(s,k,kids=(),**a): s.k=k; s.kids=list(kids); s.__dict__.update(a)
OPS={"*":13,"+":12,"-":12,"<<":11,"<":10,">=":10,"==":9,"!=":9,"&":8,"^":7,"|":6}
def ty(n):
    k=n.k
    if k=="read": return "i" if n.of[0] in("c0","bf.b") else "u"
    if k=="const": return "u" if n.v[-1]=="u" else "i"
    if k=="bin": return "i" if n.op in("<",">=","==","!=") else ty(n.kids[0]) if n.op=="<<" else "u" if "u" in(ty(n.kids[0]),ty(n.kids[1])) else "i"
    if k=="un": return "i" if n.op in("!","!!","(unsigned char)") else "u" if n.op[0]=="(" else ty(n.kids[0])
    if k=="andor": return "i"
    if k=="cond": return "u" if "u" in(ty(n.kids[1]),ty(n.kids[2])) else "i"
    if k=="comma": return ty(n.kids[1])
    return "u"
def wide(n): return N("un",[n],op="(u32)") if ty(n)=="i" else n
class G:
    """random expressions and statements"""
    def __init__(g,r,reads): g.r=r; g.reads=reads; g.used=set()
    def leaf(g):
        k=g.r.random()
        if k<.52: return N("read",of=g.r.choice(g.reads))
        if k<.84: return N("call",fn=g.r.choice(["ea","eb","ec"]))
        return N("const",v=g.r.choice(["1u","2u","5u","9u","K2","K3","K7","0x10u","'c'"]))
    def one(g,names):
        free=[n for n in names if n not in g.used]
        if not free: return None
        n=g.r.choice(free); g.used.add(n); return n
    def expr(g,d):
        r=g.r; e=lambda: g.expr(d-1)
        if d<=0 or r.random()<.1: return g.leaf()
        k=r.random()
        if k<.33:
            o=r.choice(list(OPS)); a,b=e(),e(); return N("bin",[wide(a) if o not in("<",">=","==","!=") else a,b],op=o)
        if k<.43: f=r.choice(["e1","e2","e3"]); return N("call",[e() for _ in range(int(f[1]))],fn=f)
        if k<.50: return N("andor",[g.test(d-1),e()],op=r.choice(["&&","||"]))
        if k<.57: return N("cond",[g.test(d-1),e(),e()])
        if k<.62: return N("comma",[e(),e()])
        if k<.67: return N("index",[e()],turned=r.random()<.15)
        if k<.71:
            n=g.one(["n0","n1"]); return N("rmw",name=n,op=r.choice(["++","--"]),pre=r.random()<.4) if n else g.leaf()
        if k<.75:
            n=g.one(["n0","n1"]); return N("rmwe",[e()],name=n,op=r.choice(["+=","^=","-="])) if n else g.leaf()
        if k<.79:
            n=g.one(["n0","n1"]); return N("set",[e()],name=n) if n else g.leaf()
        if k<.85: f=r.choice(["inl","inm","get","getq","pick","step"]); return N("body",[e()] if f in("inl","inm","pick") else [],fn=f)
        if k<.89: return N("ptr",[e()],how=r.randint(0,4))
        if k<.93: return N("struct",[e(),e()],how=r.choice(["s","s","m","*p->m","comma","cond","call","lit"]))
        if k<.95: return N("through",[g.test(d-1)],how=r.randint(0,3))
        o=r.choice(["-","~","!","(u32)","(unsigned char)","!!","+","(u32)__builtin_expect","(u32)(long)(int)","(u32)(unsigned short)"]); a=e(); return N("un",[wide(a) if o in "-~+" else a],op=o)
    def test(g,d):
        n=g.expr(d); any_=os.environ.get("ANYTEST","1")=="1" and g.r.random()<.6
        while not any_ and n.k not in("read","call","index","body","ptr","comma","rmw","through"): n=g.expr(d)
        return n
def sp(r): return r.choice([""," "," "," ","\n"])
def text(r,n,need=0):
    k=n.k; T=lambda c,p=0: text(r,c,p); c=", " if r.random()<.7 else ","+sp(r)
    if k=="read": x,p=n.of[0],n.of[1]
    elif k=="const": x,p=n.v,16
    elif k in("call","body"): x,p=f"{n.fn}({c.join((['p'] if n.fn=='getq' else [])+[T(q,2) for q in n.kids])})",15
    elif k=="ptr": x,p=[f"p->fn({T(n.kids[0],2)})",f"(*p->fn)({T(n.kids[0],2)})",f"(p->fn)({T(n.kids[0],2)})",f"gp->fn({T(n.kids[0],2)})",f"fns[g0 & 1]({T(n.kids[0],2)})"][n.how],15
    elif k=="struct":
        a,b=n.kids; h=n.how
        if h in("s","call","lit","comma","cond"): x=f"es({ {'s':lambda:'s','call':lambda:'ss('+T(a,2)+')','lit':lambda:'(struct S){ '+T(a,2)+c+T(b,2)+' }','comma':lambda:'('+T(a,1)+', s)','cond':lambda:T(a,4)+' ? s : s'}[h]()},{sp(r)}{'1' if h=='lit' else T(b,2)})"
        else: x=f"em({'m' if h=='m' else '*p->m'},{sp(r)}{T(b,2)})"
        p=15
    elif k=="through": q=T(n.kids[0],4 if n.how==1 else 1); x,p=[f"({q}, p)->a",f"({q} ? p : p)->a",f"({q}, gp)->q->b",f"*({q}, z)"][n.how],(15 if n.how<3 else 14)
    elif k=="bin":
        q=OPS[n.op]; l=T(n.kids[0],11 if q in(9,10) else q); b=T(n.kids[1],9) if n.op=="<<" else T(n.kids[1],11 if q in(9,10) else q+1)
        x,p=f"{l}{sp(r)}{n.op} "+(f"({b} & 31)" if n.op=="<<" else b),q
    elif k=="andor": q=5 if n.op=="&&" else 4; x,p=f"{T(n.kids[0],q)}{sp(r)}{n.op}{sp(r)}{T(n.kids[1],q+1)}",q
    elif k=="cond": x,p=f"{T(n.kids[0],4)}{sp(r)}? {T(n.kids[1])}{sp(r)}: {T(n.kids[2],3)}",3
    elif k=="comma": x,p=f"{T(n.kids[0],1)}, {T(n.kids[1],2)}",1
    elif k=="index": q=T(n.kids[0],9); x,p=(f"({q} & 7)[t]" if n.turned else f"t[{q} & 7]"),15
    elif k=="rmw": x,p=(f"{n.op}{n.name}",14) if n.pre else (f"{n.name}{n.op}",15)
    elif k=="rmwe": x,p=f"{n.name}{sp(r)}{n.op}{sp(r)}{T(n.kids[0],2)}",2
    elif k=="set": x,p=f"{n.name}{sp(r)}={sp(r)}{T(n.kids[0],2)}",2
    elif k=="un":
        if n.op=="(u32)__builtin_expect": x,p=f"(u32)__builtin_expect({T(n.kids[0],2)}, 1)",14
        else: q=T(n.kids[0],14); x,p=f"{n.op}{sp(r) if n.op[0]=='(' else ' ' if n.op in '-+' else ''}{q}",14
    return f"({x})" if p<need or r.random()<.07 else x
class Level:
    """steps: [text, deps, kind 'r' 'c' 'w' 'b', arms of a 'b' as (condition, level, end)]"""
    def __init__(s): s.steps=[]; s.rmw=[]; s.bodies=[]; s.lists=[]
    def add(s,t,deps,kind,arms=None): s.steps.append([t,frozenset(deps),kind,arms]); return len(s.steps)-1
class L:
    def __init__(s): s.n=0
    def new(s): s.n+=1; return f"v{s.n}"
E=frozenset()
def plain(n):
    """only reads of objects that exist anyway, so that they may be read where C doesn't"""
    return n.k=="const" or (n.k=="read" and n.of[0] in("g0","g1","g2","s.y","t[2]","c0","(u32)c0","(u32)h0","qs[1].b")) or (n.k in("bin","un") and all(plain(c) for c in n.kids))
def lower(l,n,v,after):
    """appends the steps of N to level V; returns its value's text, the steps that the value needs, and all steps"""
    k=n.k; low=lambda c,a=after: lower(l,c,v,a); add=lambda t,d,kind,arms=None: v.add(t,frozenset(d)|after,kind,arms)
    if k=="const": return n.v,E,E
    if k=="read": return chain(l,v,n.of[2],after)
    if k=="bin":
        a,b=low(n.kids[0]),low(n.kids[1]); return (f"({a[0]} << ({b[0]} & 31))" if n.op=="<<" else f"({a[0]} {n.op} {b[0]})"),a[1]|b[1],a[2]|b[2]
    if k=="un":
        a=low(n.kids[0]); return (f"((u32){a[0]})" if n.op[-1]=="t" else f"({n.op} {a[0]})"),a[1],a[2]
    if k=="call":
        xs=[low(c) for c in n.kids]; al=E.union(*[x[2] for x in xs]); w=l.new(); i=add(f"u32 {w} = {n.fn}({', '.join(x[0] for x in xs)});",al,"c"); return w,E|{i},al|{i}
    if k=="ptr":
        if n.how==4: g=l.new(); f=l.new(); q=add(f"u32 {g} = g0;",E,"r"); j=add(f"u32 (*{f})(u32) = fns[{g} & 1];",{q},"r"); d=E|{q,j}
        elif n.how==3: g=l.new(); f=l.new(); q=add(f"struct P* {g} = gp;",E,"r"); j=add(f"u32 (*{f})(u32) = {g}->fn;",{q},"r"); d=E|{q,j}
        else: f=l.new(); j=add(f"u32 (*{f})(u32) = p->fn;",E,"r"); d=E|{j}
        a=low(n.kids[0]); w=l.new(); i=add(f"u32 {w} = {f}({a[0]});",a[2]|d,"c"); return w,E|{i},a[2]|d|{i}
    if k=="struct":
        h=n.how; f=l.new(); w=l.new()
        if h=="lit":
            a,b=low(n.kids[0]),low(n.kids[1]); v.lists.append([a[2],b[2]]); i=add(f"struct S {f} = {{ {a[0]}, {b[0]} }}; u32 {w} = es({f}, 1);",a[2]|b[2],"c"); return w,E|{i},a[2]|b[2]|{i}
        ptr=None
        if h=="*p->m": ptr=l.new(); q=add(f"struct M* {ptr} = p->m;",E,"r")
        a=low(n.kids[0]) if h in("call","comma","cond") else ("",E,E)
        if h=="call": g=l.new(); c=add(f"struct S {g} = ss({a[0]});",a[2],"c"); a=("",E,a[2]|{c})
        # clang's code copies the result of a comma or ?: at once, and reads a plain structure after all arguments
        now=add(f"struct S {f} = s;",a[2],"r") if h in("comma","cond") else None
        b=low(n.kids[1])
        al=a[2]|b[2]
        if h=="call": src=None
        elif now is not None: src=now
        elif h in("m","*p->m"): src=add(f"struct M {f} = {'m' if h=='m' else '*'+ptr};",E if ptr is None else {q},"r"); al|=E if ptr is None else {q}
        else: src=add(f"struct S {f} = s;",a[2],"r")
        al|=E if src is None else {src}
        i=add(f"u32 {w} = {'em' if h in('m','*p->m') else 'es'}({g if h=='call' else f}, {b[0]});",al,"c"); return w,E|{i},al|{i}
    if k=="through":
        a=low(n.kids[0]); q=chain(l,v,[["u32|p->a"],["u32|p->a"],["struct P*|gp","struct Q*|{}->q","u32|{}->b"],["u32|*z"]][n.how],after|a[2]); return q[0],q[1]|a[2],q[2]|a[2]
    if k=="body":
        a=low(n.kids[0]) if n.kids else ("",E,E); f=n.fn; b0=len(v.steps); pre=a[2]
        rd=lambda src,d: (lambda w: (w,add(f"u32 {w} = {src};",pre|frozenset(d),"r")))(l.new())
        cl=lambda src,d: (lambda w: (w,add(f"u32 {w} = {src};",pre|frozenset(d),"c")))(l.new())
        if f=="inl": x=rd("g1",E); u=cl("ec()",{x[1]}); y=rd("g2",{u[1]}); val=f"((u32){a[0]} + {x[0]} * 2u + {u[0]} + {y[0]})"
        elif f=="inm": x=rd("g1",E); w=add(f"m1 = {x[0]} + (u32){a[0]};",pre|{x[1]},"w"); u=cl("ea()",{w}); c=cl("eb()",{u[1]}); y=rd("g2",{c[1]}); val=f"({u[0]} + {c[0]} * {y[0]})"
        elif f=="get": x=rd("g1",E); val=x[0]
        elif f=="getq": q=chain(l,v,["struct Q*|p->q","u32|{}->b"],after|pre); val=q[0]
        elif f=="pick": x=rd("g0",E); y=rd("g2",{x[1]}); q=rd("g1",{x[1]}); val=f"({x[0]} ? {y[0]} + (u32){a[0]} : {q[0]})"
        else: x=rd("m1",E); w=add(f"m1 = {x[0]} + 1;",pre|{x[1]},"w"); v.rmw.append((x[1],w)); val=x[0]
        own=frozenset(range(b0,len(v.steps))); v.bodies.append(own); return val,own|pre,own|pre
    if k=="index":
        a=low(n.kids[0]); w=l.new(); i=add(f"u32 {w} = t[(u32){a[0]} & 7];",a[1],"r"); return w,a[1]|{i},a[2]|{i}
    if k=="rmw":
        w=l.new(); i=add(f"u32 {w} = {n.name};",E,"r"); o=n.op[0]; j=add(f"{n.name} = {w} {o} 1;",{i},"w"); v.rmw.append((i,j)); return (f"({w} {o} 1u)" if n.pre else w),E|{i},E|{i,j}
    if k=="rmwe":
        a=low(n.kids[0]); w=l.new(); u=l.new(); i=add(f"u32 {w} = {n.name};",E,"r"); j=add(f"u32 {u} = {w} {n.op[0]} (u32){a[0]}; {n.name} = {u};",a[1]|{i},"w"); v.rmw.append((i,j)); return f"({w} {n.op[0]} (u32){a[0]})",a[1]|{i},a[2]|{i,j}
    if k=="set": a=low(n.kids[0]); i=add(f"{n.name} = {a[0]};",a[1],"w"); return f"((u32){a[0]})",a[1],a[2]|{i}
    if k=="comma": a=low(n.kids[0]); b=low(n.kids[1],after|a[2]); return b[0],b[1]|a[2],a[2]|b[2]
    a=low(n.kids[0]); arms=n.kids[1:]
    if all(plain(c) for c in arms) and l.r.random()<.8:
        # read what C reads only on one side anyway: the order among the reads shows
        xs=[low(c,after|a[2]) for c in arms]; al=a[2].union(*[x[2] for x in xs])
        val=f"((({a[0]}) != 0) {'&' if n.op=='&&' else '|'} (({xs[0][0]}) != 0))" if k=="andor" else f"(({a[0]}) ? {xs[0][0]} : {xs[1][0]})"
        return val,al,al
    w=l.new()
    def arm(c):
        q=Level(); x=lower(l,c,q,E); return q,f"{w} = "+(f"({x[0]}) != 0;" if k=="andor" else f"{x[0]};")
    if k=="andor": bs=[(f"({a[0]})" if n.op=="&&" else f"(!({a[0]}))",)+arm(arms[0])]; pre=f"int {w} = {0 if n.op=='&&' else 1};"
    else: bs=[(f"({a[0]})",)+arm(arms[0]),("else",)+arm(arms[1])]; pre=f"{'u32' if ty(n)=='u' else 'int'} {w};"
    i=add(pre,a[2],"b",bs); return w,E|{i},a[2]|{i}
def chain(l,v,steps,after):
    last=None; ids=E
    for q in steps:
        ty,tx=q.split("|"); w=l.new(); i=v.add(f"{ty} {w} = {tx.format(last)};",after|ids,"r"); ids|={i}; last=w
    return last,ids,ids
# ---- C's rule, on the order O of the steps of a level
def legal(v,o):
    st=v.steps; idx={}; gap={}; e=0
    for i in o:
        if st[i][2]=="r": gap[i]=e
        else: idx[i]=e; e+=1
    if [i for i in o if st[i][2]!="r"]!=sorted(idx): return False
    before=lambda x,y: gap[x]<=gap[y] if x in gap and y in gap else gap[x]<=idx[y] if x in gap else idx[x]<gap[y] if y in gap else idx[x]<idx[y] # x may count as before y
    for y in o:
        if any(not before(x,y) for x in st[y][1]): return False
    calls=[idx[i] for i in idx if st[i][2] in "cb"]
    for i,j in v.rmw:
        if any(gap[i]<=c<idx[j] for c in calls): return False
    for b in v.bodies:
        ef=[idx[i] for i in b if i in idx]; rd=[gap[i] for i in b if i in gap]
        if ef and any(min(ef)<gap[x]<=max(ef) for x in gap if x not in b): return False
        for x in idx:
            if x not in b and len({g<=idx[x] for g in rd}|{c<idx[x] for c in ef})>1: return False
    for els in v.lists:
        if not any(all(before(x,y) for a,b in itertools.combinations(q,2) for x in a for y in b if x in idx or y in idx) for q in itertools.permutations(els)): return False
    return True
VAR=re.compile(r"\bv\d+\b"); DEF=re.compile(r"(?:u32|int|struct [A-Z])\*? (v\d+) = |\(\*(v\d+)\)\(u32\) = ")
def every(v):
    """all levels, this one first"""
    yield v
    for q in v.steps:
        for a in q[3] or (): yield from every(a[1])
def words(q):
    """the variables that a step uses, with those in its arms"""
    w=set(VAR.findall(q[0]))
    for a in q[3] or ():
        w|=set(VAR.findall(a[0]+a[2]))
        for s in a[1].steps: w|=words(s)
    return w
def defs(q): return {a or b for a,b in DEF.findall(q[0])}|set(re.findall(r"^(?:u32|int) (v\d+);",q[0]))
def span(v,o,a):
    """where the read at place A of O may stand so that the text still compiles"""
    q=v.steps[o[a]]; need=words(q)-defs(q); have=defs(q); lo=0; hi=len(o)-1
    rest=o[:a]+o[a+1:]
    for k,i in enumerate(rest):
        if defs(v.steps[i])&need: lo=max(lo,k+1)
    for k in range(len(rest)-1,-1,-1):
        if words(v.steps[rest[k]])&have: hi=min(hi,k)
    return rest,lo,hi
def emit(v,orders):
    out=[]
    for i in orders[id(v)]:
        t,_,k,arms=v.steps[i]; out.append(t)
        if arms: out.append(" ".join((f"if {c} {{ " if c!="else" else "else { ")+emit(q,orders)+f" {end} }}" for c,q,end in arms))
    return " ".join(out)
def statement(g,l,v,after,d):
    r=g.r; g.used=set(); e=g.expr(d); k=r.random(); n0=len(v.steps); low=lambda n,a=after: lower(l,n,v,a); add=lambda t,dep,kind: v.add(t,frozenset(dep)|after,kind)
    T=lambda n,p=2: text(r,n,p); done=lambda t: (t,frozenset(range(n0,len(v.steps))))
    if k<.22: x=low(e); o=r.choice(["^","+",""]); add(f"x = x {o} {x[0]};" if o else f"x = {x[0]};",x[2],"w"); return done(f"x {o}= {T(e)};")
    if k<.25: x=low(e); return done(r.choice(["{};","(void)({});","(void)({});"]).format(T(e,0)))
    if k<.29:
        f=g.expr(d-1); x=low(e); a=l.new(); i=add(f"u32 {a} = {x[0]};",x[2],"w"); y=low(f,after|{i}|x[2]); b=l.new(); add(f"u32 {b} = {y[0]}; x += {a} ^ {b} * 3;",y[2]|{i},"w"); q=[l.new()+"_",l.new()+"_"]
        return done(f"{{ u32 {q[0]} = {T(e)},{sp(r)}{q[1]} = {T(f)}; x += {q[0]} ^ {q[1]} * 3; }}")
    if k<.35: f=g.expr(d-1); x=low(e); i=add(f"x += {x[0]};",x[2],"w"); y=low(f,after|{i}|x[2]); add(f"x ^= {y[0]};",y[2]|{i},"w"); return done(f"x += {T(e)}, x ^= {T(f)};")
    if k<.52:   # clang's code evaluates the right side first
        f=g.expr(d-2) if r.random()<.6 else N("read",of=READS[0]); x=low(e); y=low(f); how=r.random()
        if how<.7: add(f"t[(u32){y[0]} & 7] = {x[0]};",x[1]|y[1],"w"); return done(f"t[{T(f,9)} & 7] = {T(e)};")
        w=l.new(); u=l.new(); i=add(f"u32 {w} = t[(u32){y[0]} & 7];",y[1],"r"); j=add(f"t[(u32){y[0]} & 7] = {w} + {x[0]};",x[1]|y[1]|{i},"w"); v.rmw.append((i,j)); return done(f"t[{T(f,9)} & 7] += {T(e)};")
    if k<.64:   # through a pointer that is read
        x=low(e); c,ty,src,to,rm=r.choice([("*p->w +=","u32*","p->w","*{}",1),("p->q->b =","struct Q*","p->q","{}->b",0),("gp->a =","struct P*","gp","{}->a",0),("gp->a +=","struct P*","gp","{}->a",1),("p->a =","","","p->a",0),("*z ^=","","","*z",2),("bf.a =","","","bf.a",0)])
        a=l.new(); i=add(f"{ty} {a} = {src};",E,"r") if ty else None; to=to.format(a); dep=E if i is None else E|{i}
        if rm: w=l.new(); q=add(f"u32 {w} = {to};",dep,"r"); j=add(f"{to} = {w} {'+' if rm==1 else '^'} {x[0]};",x[1]|dep|{q},"w"); v.rmw.append((q,j))
        else: add(f"{to} = {x[0]};",x[1]|dep,"w")
        return done(f"{c} {T(e)};")
    if k<.80:   # an initializer
        n=r.choice([2,2,3]); es=[e]+[g.expr(d-1) for _ in range(n-1)]; xs=[low(q) for q in es]; v.lists.append([q[2] for q in xs]); al=E.union(*[q[2] for q in xs]); ty,fn=("S","es") if n==2 else ("W","ew"); a,b,q=l.new(),l.new(),l.new()+"_"
        add(f"struct {ty} {a} = {{ {', '.join(q[0] for q in xs)} }}; u32 {b} = {fn}({a}, 1); x += {b};",al,"c"); ts=[T(q) for q in es]
        if r.random()<.35: ts=[f".{f} = {q}" for f,q in zip("xyz",ts)]; r.shuffle(ts)
        return done(f"{{ struct {ty} {q} = {{ {', '.join(ts)} }}; x += {fn}({q}, 1); }}")
    if k<.90:
        x=low(e); f=g.expr(d-1); h=g.expr(d-2); q1,q2=Level(),Level(); g.used=set(); y=lower(l,f,q1,E); w=lower(l,h,q2,E); q1.add(f"x += {y[0]};",y[2],"w"); q2.add(f"x ^= {w[0]};",w[2],"w")
        v.add("",x[2]|after,"b",[(f"({x[0]})",q1,""),("else",q2,"")]); return done(f"if ({T(e,0)}) x += {T(f)}; else x ^= {T(h)};")
    x=low(e); ls=[]; ts=[]
    for c in range(3):
        g.used=set(); f=g.expr(d-1); q=Level(); y=lower(l,f,q,E); q.add(f"x {'+^-'[c]}= {y[0]};",y[2],"w"); ls.append(q); ts.append(T(f))
    a=l.new(); v.add(f"u32 {a} = {x[0]};",x[2]|after,"b",[(f"(({a} & 3) == 0)",ls[0],""),("else",N2(a,ls[1],ls[2]),"")])
    return done(f"switch ({T(e,9)} & 3) {{ case 0: x += {ts[0]}; break; case 1: x ^= {ts[1]}; break; default: x -= {ts[2]}; }}")
def N2(a,p,q):
    v=Level(); v.add("",E,"b",[(f"(({a} & 3) == 1)",p,""),("else",q,"")]); return v
def moves(r,v,o,count,want):
    """COUNT random moves of reads that keep the order legal; with WANT, then one that doesn't, or None"""
    rd=[k for k,i in enumerate(o) if v.steps[i][2]=="r"]
    for _ in range(count if rd else 0):
        a=r.choice([k for k,i in enumerate(o) if v.steps[i][2]=="r"]); rest,lo,hi=span(v,o,a)
        if lo<=hi:
            b=r.randint(lo,hi); q=rest[:b]+[o[a]]+rest[b:]
            if legal(v,q): o=q
    if not want: return o
    ok=[]
    for a in [k for k,i in enumerate(o) if v.steps[i][2]=="r"]:
        rest,lo,hi=span(v,o,a)
        for b in range(lo,hi+1):
            q=rest[:b]+[o[a]]+rest[b:]
            if not legal(v,q): ok.append(q)
    return r.choice(ok) if ok else None
class F: pass
def make(seed,count):
    r=random.Random(seed*7919+13); few=r.sample(READS,3) if seed%2 else READS; fa=HEAD+BODIES; fb=HEAD; want={}; fs={}; done=0
    while done<count:
        l=L(); l.r=r; g=G(r,few); v=Level(); T=[]; after=E; loop=r.random()<.12
        for _ in range(r.choice([1,1,1,2,2,3])): t,al=statement(g,l,v,after,r.randint(1,3)); T.append(t); after=after|al
        lv=list(every(v)); bad=r.random()<.5; orders={id(q): moves(r,q,list(range(len(q.steps))),r.choice([0,1,2,4]),False) for q in lv}
        if any(not legal(q,orders[id(q)]) for q in lv): raise SystemExit(f"illegal: {seed} {T}")
        if bad:
            q=v if r.random()<.75 else r.choice(lv); o=moves(r,q,orders[id(q)],0,True)
            if o is None: continue
            orders[id(q)]=o
        body=emit(v,orders)
        if len(body)>6000: continue
        name=f"f{done}"; want[name]="bad" if bad else "ok"; A="(struct P* p, u32* z)"
        w=lambda b: f"u32 {name}{A} {{ u32 x = 0; "+("for (u32 i = 0; i < p->a; i++) { "+b+" }" if loop else b)+" return x; }"
        fa+=w("\n".join(T))+"\n"; fb+=w(body)+"\n"; f=F(); f.level=v; f.orders=orders; f.loop=loop; f.c=w(" ".join(T)); f.ours=w(body); fs[name]=f; done+=1
    return fa,fb,want,fs
if __name__=="__main__":
    a,b,w,fs=make(int(sys.argv[1]),int(sys.argv[2]))
    for n in fs: print(w[n],fs[n].c,"\n   ",fs[n].ours)
