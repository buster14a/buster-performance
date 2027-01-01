# lua12.py BUILD...: Lua from each build, linked in 12 random orders with random paddings, the same ones for each build; Lua's five scripts on the 9700X
import subprocess,sys,os,glob,random
S="/tmp/claude-0/s/040322028272/scratchpad/"; I=S+"inputs/"; O="/dev/shm/l12/"; subprocess.run(["rm","-rf",O]); os.makedirs(O)
from concurrent.futures import ThreadPoolExecutor
V=sys.argv[1:]; C=[c for c in sorted(glob.glob(I+"lua/src/*.c")) if os.path.basename(c)!="luac.c"]
run=lambda *a: subprocess.run(a,check=True,stderr=subprocess.DEVNULL)
def one(v):
    os.makedirs(O+v)
    for c in C: run(S+"bin/"+v,"--wf-opt","-O2","-w","-DLUA_USE_POSIX","-I"+I+"lua/src","-c",c,"-o",O+v+"/"+os.path.basename(c)+".o")
with ThreadPoolExecutor(4) as x: list(x.map(one,V))
r=random.Random(5)
for k in range(12):
    L=[os.path.basename(c) for c in C]; r.shuffle(L)
    P=[]
    for i in range(3): open(O+f"p{k}{i}.s","w").write(".text\n.p2align 4\n.skip %d,0xcc\n"%(16*r.randrange(0,300))); run("clang","-c",O+f"p{k}{i}.s","-o",O+f"p{k}{i}.o"); P.append(O+f"p{k}{i}.o")
    for v in V:
        o=[O+v+"/"+n+".o" for n in L]; run("clang",P[0],*o[:10],P[1],*o[10:20],P[2],*o[20:],"-o",O+f"lua.{v}.{k}","-static","-lm")
for s in glob.glob("/home/user/buster/src/samples/compiler/lua/*.lua"): run("cp",s,O)
open(O+"run.py","w").write('''
import subprocess,sys,random,statistics as st,glob,os,math
os.sched_setaffinity(0,{2}); V=sys.argv[1:]; T={}
for r in range(2):
    for k in range(12):
        for s in sorted(glob.glob("*.lua")):
            o=V[:]; random.shuffle(o)
            for v in o:
                x=subprocess.run(["perf","stat","-x,","-e","cycles:u,instructions:u,branch-misses:u","-o","ps.out",f"./lua.{v}.{k}",s],stdout=subprocess.DEVNULL); assert x.returncode==0
                q=[float(l.split(",")[0]) for l in open("ps.out") if l[0].isdigit()]; T.setdefault((s,v,k),[]).append(q)
for s in sorted(glob.glob("*.lua")):
    for v in V[1:]:
        d=[min(q[0] for q in T[s,v,k])/min(q[0] for q in T[s,V[0],k]) for k in range(12)]; m=sum(min(q[2] for q in T[s,v,k]) for k in range(12))/sum(min(q[2] for q in T[s,V[0],k]) for k in range(12)); g=[math.log(x) for x in d]
        print(f"{s:16} {v:8} {math.exp(st.mean(g)):.4f} +- {st.stdev(g)/12**.5:.4f}  ({min(d):.3f} to {max(d):.3f})  m {m:.3f}")
''')
