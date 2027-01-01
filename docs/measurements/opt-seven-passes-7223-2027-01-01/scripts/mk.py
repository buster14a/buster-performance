# mk.py BUILD...: links the programs that each buster-opt in ../bin makes, at four placements, into /dev/shm/rt/.
import subprocess,sys,os,glob
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/040322028272/scratchpad/"; I=S+"inputs/"; Z="/home/user/zev-lang/zev/benchmarks/c/"; O="/dev/shm/rt/"; os.makedirs(O,exist_ok=True)
run=lambda *a: subprocess.run(a,check=True,stderr=subprocess.DEVNULL)
for n in range(4): open(O+f"pad{n}.s","w").write(".text\n.skip %d,0xcc\n"%(16*n) if n else ".text\n"); run("clang","-c",O+f"pad{n}.s","-o",O+f"pad{n}.o")
K=[os.path.basename(f)[:-2] for f in glob.glob(S+"rt/k/*.c")]
def one(v):
    b=S+"bin/"+v; d=O+"o."+v+"/"; os.makedirs(d,exist_ok=True); opt=[b,"--wf-opt","-O2","-w"]
    P={p:[Z+p+".c"] for p in ("collatz","lists","lru-cache","floyd")}; P.update({k:[S+"rt/k/"+k+".c"] for k in K})
    for p,c in P.items(): run(*opt,"-c",c[0],"-o",d+p+".o"); P[p]=[d+p+".o"]
    f=["-DSQLITE_THREADSAFE=0","-DSQLITE_OMIT_LOAD_EXTENSION","-DSQLITE_ENABLE_MEMSYS5","-DSQLITE_ENABLE_RTREE","-I"+I+"corpus/sqlite"]
    for n,c in (("s",I+"corpus/sqlite/sqlite3.c"),("t",S+"st/speedtest1.c")): run(*opt,"-c",*f,c,"-o",d+n+".o")
    P["speedtest1"]=[d+"s.o",d+"t.o"]; L=[]
    for c in sorted(glob.glob(I+"lua/src/*.c")):
        if os.path.basename(c)=="luac.c": continue
        o=d+os.path.basename(c)+".o"; run(*opt,"-DLUA_USE_POSIX","-I"+I+"lua/src","-c",c,"-o",o); L.append(o)
    P["lua"]=L
    for p,o in P.items():
        for n in range(4): run("clang",O+f"pad{n}.o",*o,"-o",O+f"{p}.{v}.{n}","-static","-lm")
with ThreadPoolExecutor(4) as x: list(x.map(one,sys.argv[1:]))
for s in glob.glob("/home/user/buster/src/samples/compiler/lua/*.lua"): run("cp",s,O)
run("cp",S+"rt/run.py",O)
