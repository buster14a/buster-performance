import random, os, sys, subprocess, shutil, time, re
drv,seed0,secs=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]); extra=sys.argv[4:]
W=f"{os.path.dirname(os.path.abspath(__file__))}/fz_{os.path.basename(os.path.dirname(drv))}_{os.path.basename(drv)}_{seed0}"
NUMS=["10000000000","0xffffffffffLL","4294967295","4294967295U","037777777777","1ul","00L","0x10L","7lu","0x1p3","1.50F","1.0","0.10e+01","1.2500L","0x1.80p1L","1.5q","'a'","'\\101'","L'a'","u'a'","U'\\x41'","'\\377'","'\\n'","0x41","010","0b101","42","3","'ab'","1000\\\n0000000","0xffff\\\nffffffLL","1.\\\n50F","u'\\\nb'","'\\\\'","'\"'","0xffffffffffffffffu","18446744073709551615u"]
STRS=['"abc"','"q\\"uote"','"a\\\nb"','"tab\\t"']
JUNK=["@","`","$x","<:",":>","->","...","1..2","0x1g","1_a"]
def gen(r):
    P=r.choice(["A","B"]); hs=[]
    def header(tag):
        L=[]; names=[]; k=r.randint(4,14)
        if r.random()<.8: L+=[f"#ifndef H{tag}",f"#define H{tag}"]; g=1
        else: g=0
        if r.random()<.4: L+=["#include <stdint.h>"]; names+=["UINT64_MAX","INT64_MIN","UINT32_MAX","INT64_C(5)"]
        if r.random()<.2: L+=["#include <float.h>","#include <limits.h>"]; names+=["LDBL_MAX","DBL_EPSILON","LONG_MAX","FLT_MIN"]
        if tag=="1" or not g or True: L+=["#define S1(x) #x","#define S(x) S1(x)","#define V1(...) #__VA_ARGS__","#define V(...) V1(__VA_ARGS__)","#define J1(a,b) a##b","#define J(a,b) J1(a,b)"]
        for i in range(k):
            t=r.random(); n=f"M{tag}_{i}"
            at=lambda: r.choice(NUMS) if r.random()<.6 or not names else r.choice(names)
            if t<.35: L.append(f"#define {n} {r.choice(NUMS)}"); names.append(n)
            elif t<.45: L.append(f"#define {n} ( {at()} + {at()} )"); names.append(n)
            elif t<.52: L.append(f"#define {n} S({at()})"); names.append(n)
            elif t<.58: L.append(f"#define {n} J({r.randint(1,9)}{r.randint(0,10**10)},{r.choice(['L','UL','ull','','000'])})"); names.append(n)
            elif t<.68: L.append(f"#define {n}(x) ( x * {at()} - {at()} )"); names.append(f"{n}({at()})")
            elif t<.76: L.append(f"#define {n}(...) sum(__VA_ARGS__, {at()} , {at()})"); names+= [f"{n}({at()})",f"{n}({at()},{at()})"]
            elif t<.82: L.append(f"#define {n}(x) S(x) S({at()}) #x"); names.append(f"{n}({at()})")
            elif t<.86: L.append(f"#define {n} {r.choice(STRS)}"); names.append(n)
            elif t<.90: L.append(f"#define {n} {r.choice(JUNK)} {at()}"); names.append(("j",n))
            elif t<.93: L.append(f"#define {n} UM"); names.append(n)
            elif t<.95: L.append(f"#define {n} __COUNTER__ {at()}"); names.append(("j",n))
            elif t<.965 and r.random()<.3: L.append(f"#define {n} __LINE__ {at()}"); names.append(("j",n))
            elif t<.98: L.append(f"#define {n} __FILE__ S({at()})"); names.append(n)
            else: L.append(f"#define {n} {n}x {at()}"); names.append(("j",n))
            names[:]=[x for x in names]
            pn=[x for x in names if isinstance(x,str)]; js[tag]+= [x[1] for x in names if not isinstance(x,str)]; names[:]=pn
        if r.random()<.4:
            for x in r.sample(names,min(len(names),3)): L.append(f"extern char hx{tag}_{abs(hash(x))%1}{r.randint(0,10**6)}[sizeof S({x})];")
        if r.random()<.3: L.append("static inline const char *hf%s(void) { return S(%s); }"%(tag,r.choice(NUMS)))
        if g: L.append("#endif")
        return "\n".join(L)+"\n",names
    js={"1":[],"2":[]}
    h1,n1=header("1"); h2,n2=header("2")
    open(W+"/h1.h","w").write(h1); open(W+"/h2.h","w").write(h2)
    incs=[('#include "h1.h"\n',n1+js["1"]),('#include "h1.h"\n#include "h2.h"\n',n1+n2+js["1"]+js["2"]),('#include "h2.h"\n',n2+js["2"])]
    units=[]; nu=r.randint(4,10)
    w=[r.random() for _ in incs]
    for u in range(nu):
        inc,nm=r.choices(incs,w)[0]; b=[inc]
        nm=[(n,n in js["1"]+js["2"]) for n in nm]
        ml={}
        b.append(f'const char pad{u}[] = "{"p"*r.randint(0,40)}";\n#define UM {r.choice(NUMS)}\n' if r.random()<.9 else f"#define UM 5\n")
        if r.random()<.2:
            x=r.choice(nm)[0].split("(")[0]
            if x.startswith("M"): b.append(f"#undef {x}\n#define {x} {r.choice(NUMS)}\n"); nm=[(n if n.split('(')[0]!=x else x,j) for n,j in nm]
        for q in range(r.randint(2,9)):
            x,j=r.choice(nm); y,_=r.choice(nm); t=r.random()
            if t<.5: b.append(f'const char s{q}[] = "s{q}=" S({x}) "|" S({y} {r.choice(NUMS)});\n')
            elif t<.65: b.append(f'const char s{q}[] = "s{q}=" V({x},{y});\n')
            elif t<.75: b.append(f'const char s{q}[] = "s{q}=" S(J(x,{y}));\n')
            elif t<.8: b.append(f'int l{q} = __LINE__; const char s{q}[] = "s{q}=" S(__LINE__ __COUNTER__);\n')
            elif not j: b.append(f'__typeof__({x}) t{q}; void f{q}(void) {{ (void)({x}); (void)sizeof({y if y not in js["1"]+js["2"] else 1}); }}\n')
        units.append("".join(b))
    return units
def comp(files,dst,fl):
    return subprocess.run([drv,"-c"]+fl+files,cwd=dst,capture_output=True,text=True)
t0=time.time(); it=0; nun=0; bad=0; sk=0; st=0
while time.time()-t0<secs:
    s=seed0*1000000+it; it+=1; r=random.Random(s)
    shutil.rmtree(W,ignore_errors=True); os.makedirs(W+"/ref"); os.makedirs(W+"/b")
    us=gen(r); fl=list(extra); ok=[]
    if r.random()<.2: fl.append("-MD")
    if r.random()<.2: fl.append("--no-preamble-pool")
    if r.random()<.3: fl+=["-DCLI=10000000000"]
    for i,u in enumerate(us):
        open(f"{W}/u{i}.c","w").write(u)
        x=comp([f"{W}/u{i}.c"],W+"/ref",fl)
        if x.returncode==0: ok.append(i)
        else: sk+=1; last=x.stderr[-160:]
    if len(ok)<3: continue
    order=ok+ok; order=ok[:]
    x=comp([f"{W}/u{i}.c" for i in order],W+"/b",fl+["--preamble-stats"])
    m=re.search(r"sticky=(\d+)",x.stderr+x.stdout); st+=int(m[1]) if m else 0
    nun+=len(order); d=[]
    if x.returncode: d=["FAIL "+x.stderr[:200]]
    else: d=[f"u{i}" for i in order if open(f"{W}/ref/u{i}.o","rb").read()!=open(f"{W}/b/u{i}.o","rb").read()]
    if d:
        bad+=1
        if bad<=3:
            k=f"{W}_bad{s}"; shutil.rmtree(k,ignore_errors=True); shutil.copytree(W,k); print("BAD",s,fl,d,"of",ok,k)
print(f"seed {seed0}: {it} batches, {nun} units, {sk} refused alone ({last.strip()[-110:] if sk else ''}), sticky {st}, {bad} bad batches")
