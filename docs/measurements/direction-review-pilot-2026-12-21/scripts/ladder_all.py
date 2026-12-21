import os,time,json
def run(argv,n):
    ts=[]
    for _ in range(n):
        t=time.perf_counter(); pid=os.posix_spawn(argv[0],argv,os.environ,file_actions=[(os.POSIX_SPAWN_OPEN,1,'/dev/null',os.O_WRONLY,0)]); _,st,_=os.wait4(pid,0); assert st==0
        ts.append((time.perf_counter()-t)*1e3)
    return ts
V=["wfO2h","O0O2h","L0b","L2e","L1","L2c","L2d","L2a","L2b","L2","L3","O1h","O2h"]
out={v:[] for v in V}
for r in range(3):
    for v in V: out[v]+=run([os.path.abspath("st_"+v),"--size","100"],1)
b=min(out["O2h"])
for v in V: print(f"{v:6s} min {min(out[v]):7.1f} ms  x{min(out[v])/b:.2f}  (all {[round(x) for x in out[v]]})")
json.dump(out,open("ladder_all.json","w"))
