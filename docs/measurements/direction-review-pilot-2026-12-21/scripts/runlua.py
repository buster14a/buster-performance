import os,time,json,sys
T="/home/user/buster/tests/wavefront/lua"
def run(argv,n):
    best=1e9
    for _ in range(n):
        t=time.perf_counter(); pid=os.posix_spawn(argv[0],argv,os.environ,file_actions=[(os.POSIX_SPAWN_OPEN,1,'/dev/null',os.O_WRONLY,0)]); _,st,_=os.wait4(pid,0); assert st==0,argv
        best=min(best,time.perf_counter()-t)
    return best
out={}
for s in ["arithmetic","calls","closures","strings","tables"]:
    out[s]={}
    for v in ["wf","O0","L2","O1","O2"]:
        out[s][v]=run([os.path.abspath("lua_"+v),f"{T}/{s}.lua"],5)*1e3
    b=out[s]["O2"]
    print(s," ".join(f"{v}={out[s][v]:.1f}ms({out[s][v]/b:.2f}x)" for v in out[s]),flush=True)
json.dump(out,open("lua.json","w"))
import math
for v in ["wf","O0","L2","O1","O2"]:
    print(v,"geomean vs O2",round(math.exp(sum(math.log(out[s][v]/out[s]["O2"]) for s in out)/len(out)),3), "sum ms",round(sum(out[s][v] for s in out),1))
