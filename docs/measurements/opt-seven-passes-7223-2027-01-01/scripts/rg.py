# rg.py BUILD FROM TO ["FLAGS"]: functions with guarded null pointers, guarded divisions, loops without a turn and many live values, buster-opt's against clang's
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/040322028272/scratchpad"; B=f"{S}/bin/{sys.argv[1]}"; A,Z=int(sys.argv[2]),int(sys.argv[3]); FL=(sys.argv[4] if len(sys.argv)>4 else "-O2").split()
H="/home/user/buster/src/samples/compiler/opt/exec"; T="/dev/shm/rg"; os.makedirs(T,exist_ok=True)
class G:
    def __init__(g,r): g.r=r; g.loop=0; g.q=False; g.names=[]; g.ints=[]; g.ix=[]
    def var(g): return g.r.choice(g.names)
    def idx(g):
        r=g.r
        return r.choice([str(r.randrange(0,20)),f"({g.r.choice(g.ints)} & 15)",f"({g.var()} & 31)"]+([f"{r.choice(g.ix)}"]*3 if g.ix else []))
    def leaf(g):
        r=g.r; k=r.randrange(12)
        if k<5: return g.var()
        if k<7: return f"(ul){r.choice(g.ints)}"
        if k<9: return f"(ul)p[{g.idx()}]"
        if k<10 and g.q: return r.choice(["(ul)*q","(ul)q[1]","(ul)(*q + 1u)"])
        if k<11: return str(r.choice([0,1,2,3,4,5,7,8,9,10,16,40,100,255,1000,65535,4294967295,1<<33]))+"ul"
        return f"(ul)*((unsigned char*)p + {r.randrange(0,40)})"
    def e(g,d):
        r=g.r
        if d<=0: return g.leaf()
        k=r.randrange(20); a=g.e(d-1)
        if k<7: return f"({a} + {g.e(d-1)})"
        if k<9: return f"({a} - {g.e(d-1)})"
        if k<10: return f"({a} ^ {g.e(d-1)})"
        if k<11: return f"({a} & {g.e(d-1)})"
        if k<12: return f"({a} | {g.e(d-1)})"
        if k<14: return f"({a} * {r.choice([3,5,9,7,24,40,g.leaf()])})"
        if k<15: return f"({a} {r.choice(['<<','>>'])} {r.randrange(1,32)})"
        if k<16: return f"({g.c()} ? {a} : {g.e(d-1)})"
        if k<17: return f"({a} {r.choice(['/','%'])} {r.choice([2,3,7,10,16,100,1000])}ul)"
        if k<18: return f"(ul)((int)({a}) {r.choice(['/','%'])} {r.choice([2,3,-5,7,8,10])})"
        if k<19: return f"(ul)(int)({a})"
        return f"(ul)({g.c()})"
    def c(g):
        r=g.r; k=r.randrange(8)
        if k<3: return f"{g.leaf()} {r.choice(['<','>','==','!=','<=','>='])} {g.leaf()}"
        if k<5: return f"(long){g.var()} {r.choice(['<','>','<=','>='])} {r.choice(['0','1','n','k','100'])}"
        if k<6: return f"({g.var()} & {r.choice([1,2,3,8])}) == 0"
        if k<7: return f"p[{g.idx()}] {r.choice(['<','>','==','!='])} {r.choice(g.ints)}"
        return f"({g.leaf()} {r.choice(['<','=='])} {g.leaf()} {r.choice(['&&','||'])} {g.leaf()} > {g.leaf()})"
    def block(g,d,n):
        ix=list(g.ix); out="{ "+" ".join(g.s(d) for _ in range(n))+" }"; g.ix=ix; return out
    def s(g,d):
        r=g.r; k=r.randrange(26)
        if d<=0 or k<9: return f"{g.var()} {r.choice(['=','=','+=','-=','^='])} {g.e(r.randrange(1,4))};"
        if k<11: return f"p[{g.idx()}] = (int)({g.e(2)});"
        if k<12: return f"{g.var()} += (ul)outside((long){g.var()});"
        if k<15: return f"if ({g.c()}) "+g.block(d-1,r.randrange(1,3))+(f" else "+g.block(d-1,r.randrange(1,3)) if r.random()<.5 else "")
        if k<18:
            q=g.q; g.q=True
            s=r.choice([f"if (q) ",f"if (q != 0 && {g.c()}) " if q else "if (q != 0 && n > 0) "])+g.block(d-1,r.randrange(1,3)); g.q=q; return s
        if k<19: return f"if ({g.names[0]} != 0) {{ {g.names[1]} += {r.choice(['(ul)k','1000ul',g.names[2]])} {r.choice(['/','%'])} {g.names[0]}; }}"
        if g.loop<2 and k<25:
            g.loop+=1; i=f"i{g.r.randrange(10**6)}"; q=g.q; kind=r.randrange(6); ix=list(g.ix)
            if kind==0: g.ix.append(i); h=f"for (int {i} = 0; {i} < n; {i} += 1) "; w=""
            elif kind==1: g.q=True; h=f"for (long {i} = 0; {i} < n && q; {i} += 1) "; w=""; g.ix.append(i)
            elif kind==2: g.q=True; h=f"for (long {i} = q ? n : 0; {i} > 0; {i} -= 1) "; w=""; g.ix.append(i)
            elif kind==3: h=f"{{ int {i} = {r.randrange(1,9)}; do "; w=f" while (--{i} > 0); }}"; g.ix.append(i)
            elif kind==4: g.q=True; h=f"{{ long {i} = q != 0 ? n : 0; while ({i}-- > 0) "; w=" }"
            else: h=f"for (unsigned {i} = 0; {i} < {r.randrange(2,12)}; {i}++) "; w=""; g.ix.append(i)
            b=g.block(d-1,r.randrange(1,4))
            if r.random()<.3: b=b[:-1]+f"if ({g.c()}) {{ {r.choice(['break','continue'])}; }} "+(g.s(0) if r.random()<.5 else "")+" }"
            g.q=q; g.loop-=1; g.ix=ix; return h+b+w
        if k<25 and g.loop: return f"if ({g.c()}) {{ {g.s(0)} {r.choice(['break','continue'])}; }}"
        return f"if ({g.c()}) {{ return (long)({g.e(2)}); }}"
    def f(g,name):
        r=g.r; nv=r.choice([3,4,6,9,14]); g.names=[f"v{i}" for i in range(nv)]; g.ints=["(int)n","(int)k"]
        o=f"long F({name})(int* p, int* q, long n, long k)\n{{\n"
        have=[]
        for i,v in enumerate(g.names):
            o+=f"    ul {v} = {r.choice(['(ul)k','(ul)n',str(i*7+1),f'(ul)p[{i}]',f'(ul)k * {i+2}'])};\n"
        for _ in range(r.randrange(2,7)): o+="    "+g.s(3)+"\n"
        t=" + ".join(g.names) if r.random()<.6 else g.e(3)
        o+=f"    return (long)({t});\n}}\n"; return o
def one(seed):
    r=random.Random(seed); n=8; fs=[G(r).f(f"f{i}") for i in range(n)]
    src='#include "pairs.h"\ntypedef unsigned long ul;\n'+"\n".join(fs)+"\n"+"\n".join(f"EACH(f{i})" for i in range(n))+"\n#ifdef CALLER\nint main(void)\n{\n    static const Pair pairs[] = { "+", ".join(f'{{ "f{i}", f{i}, clang_f{i}, 2 }}' for i in range(n))+" };\n    return pairs_run(pairs, %d);\n}\n#endif\n"%n
    b=f"{T}/{seed}"; open(b+".c","w").write(src)
    run=lambda c,t=60: subprocess.run(["timeout","-s","KILL",str(t)]+c,capture_output=True,text=True)
    x=run([B,"--wf-opt"]+FL+["--opt-strict","--opt-verify","-I",H,"-w","-c",b+".c","-o",b+".o"])
    if x.returncode: return seed,"COMPILE "+x.stderr[:200]
    x=run(["clang","-O1","-w","-DCALLER","-I",H,b+".c",b+".o","-o",b+".x"])
    if x.returncode: return seed,"CLANG "+x.stderr[:300]
    x=run([b+".x"],20); res="ok" if x.returncode==0 else "slow" if x.returncode in(137,-9) else "WRONG "+"; ".join(x.stdout.split("\n")[:2])+f" rc {x.returncode}"
    os.remove(b+".x"); os.remove(b+".o")
    if res in("ok","slow"): os.remove(b+".c")
    return seed,res
c={}
with ThreadPoolExecutor(3) as ex:
    for s,x in ex.map(one,range(A,Z)):
        k=x.split(" ")[0]; c[k]=c.get(k,0)+1
        if k not in("ok","slow") and c[k]<=6: print(s,x[:260],flush=True)
print(c)
