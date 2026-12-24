import random, subprocess, sys, os, concurrent.futures as cf
seed=int(sys.argv[1]); n=int(sys.argv[2]); buster=sys.argv[3]
names=["a_one","a_two","b_one","b_two","ab","c"]
pats=["a_one","a_two","b_one","c","ab","a_*","b_*","*_one","*_two","*b*","a?","[ab]_one","*"]
env=dict(os.environ); 
os.makedirs("rs",exist_ok=True)
open("rs/n.c","w").write("".join(f"int {x}(void){{return 1;}}\n" for x in names))
subprocess.run(["clang","-O1","-fPIC","-c","rs/n.c","-o","rs/n.o"],env=env,check=True)
def exports(linker,script,tag):
    out=f"rs/{tag}.so"
    r=subprocess.run(linker+["-shared","--version-script",script,"rs/n.o","-o",out],env=env,capture_output=True,text=True)
    if r.returncode: return "ERR "+r.stderr.split("\n")[0][:90]
    t=subprocess.run(["readelf","-W","--dyn-syms",out],capture_output=True,text=True).stdout
    os.unlink(out)
    return " ".join(sorted(l.split()[7] for l in t.split("\n") if len(l.split())>7 and l.split()[7].split("@")[0] in names))
def one(i):
    r=random.Random(seed*100000+i)
    def node(): 
        g=r.sample(pats,r.randint(0,3)); l=r.sample([p for p in pats if p not in g],r.randint(0,2))
        return "{ "+("global: "+"; ".join(g)+"; " if g else "")+("local: "+"; ".join(l)+"; " if l else "")+"};"
    k=r.choice([0,1,1,2]); s=node() if k==0 else "\n".join(f"V{j+1} {node()}" for j in range(k))
    p=f"rs/{i}.map"; open(p,"w").write(s+"\n")
    res=[exports(L,p,f"{i}_{j}") for j,L in enumerate((["ld.bfd"],["ld.lld","--undefined-version"],["mold"],[buster]))]
    os.unlink(p); return s,res
agree=bad=0; shown=0
log=open(sys.argv[5],'w') if len(sys.argv)>5 else None
with cf.ThreadPoolExecutor(8) as ex:
    for s,(b,l,m,u) in ex.map(one,range(n)):
        verdict="same" if b==l==m==u else "BUSTER DIFFERS" if b==l==m else "as "+"+".join(k for k,v in (("ld.bfd",b),("ld.lld",l),("mold",m)) if v==u) if u in (b,l,m) else "as none"
        if log: log.write("\t".join((verdict,s.replace("\n"," | "),b,l,m,u))+"\n")
        if b==l==m: 
            agree+=1
            if u!=b:
                bad+=1
                if shown<int(sys.argv[4]): shown+=1; print("--",s.replace("\n"," | ")); print("   all:   ",b); print("   buster:",u)
print(f"{n} scripts, the three agree on {agree}, buster differs on {bad} of them")
