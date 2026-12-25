# run.py FIRST LAST COUNT: seeds of generated files, COUNT functions each; what wf_equiv says of legal and of illegal orders
import collections, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import gen4 as gen
S="/tmp/claude-0/s/784911910304/scratchpad"; W=S+"/t/ordfz/w4"; os.makedirs(W,exist_ok=True)
T=os.environ.get("T","wf_equiv5")
def one(seed):
    a,b,want,fs=gen.make(seed,int(sys.argv[3])); fa,fb=f"{W}/{seed}.c",f"{W}/{seed}.ours.c"
    open(fa,"w").write(a); open(fb,"w").write(b)
    r=subprocess.run(["timeout","250",f"{S}/bin/{T}","--cc",f"{S}/t/ordfz/ours-cc","--jobs","1","--steps","200000","--all",fa],capture_output=True,text=True,env=dict(os.environ,OTHER=fb))
    out={}
    for l in r.stdout.splitlines():
        f=l.split("\t")
        if len(f)>=5 and f[2] in want: out[f[2]]=(f[3],f[4])
    return seed,want,out,r.stdout[-300:] if len(out)!=len(want) else ""
c=collections.Counter(); ex=[]
with ThreadPoolExecutor(4) as pool:
    for seed,want,out,tail in pool.map(one,range(int(sys.argv[1]),int(sys.argv[2])+1)):
        if tail: print(seed,"incomplete:",tail)
        for k,w in want.items():
            v=out.get(k,("missing",""))
            o=" in another order" if "another order" in v[1] else ""
            c[(w,v[0]+o)]+=1
            if os.environ.get("ALL")==w+" "+v[0]: print("all",seed,k)
            if w!="none" and v[0].startswith("proved"): print("suspect",seed,k,w,v[0]+o)
for k,n in sorted(c.items()): print(n,*k,sep="\t")
for e in ex[:int(os.environ.get("N","12"))]: print(*e)
