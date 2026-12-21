import os, sys, time, subprocess, json
def run(argv, n=5, out=None):
    best=None
    for _ in range(n):
        t=time.perf_counter()
        pid=os.posix_spawn(argv[0], argv, os.environ, file_actions=[(os.POSIX_SPAWN_OPEN,1,'/dev/null',os.O_WRONLY,0),(os.POSIX_SPAWN_OPEN,2,'/dev/null',os.O_WRONLY,0)])
        _,st,ru=os.wait4(pid,0)
        dt=time.perf_counter()-t
        assert st==0,(argv,st)
        r=(dt,ru.ru_utime,ru.ru_stime)
        if best is None or dt<best[0]: best=r
    return best
D=["-DSQLITE_THREADSAFE=0","-DSQLITE_OMIT_LOAD_EXTENSION"]
CL="/usr/local/bin/clang"
WF=os.path.abspath("../bin/wf-cc-main")
res={}
cfgs={"wf":([WF,"-c"],15),"clang-O0":([CL,"-c","-O0","-w"],3),"clang-O1":([CL,"-c","-O1","-w"],1),"clang-O2":([CL,"-c","-O2","-w"],1)}
for name,(base,n) in cfgs.items():
    a=run(base+D+["sqlite3.c","-o",f"{name}_sqlite3.o"],n)
    b=run(base+D+["-I.","speedtest1.c","-o",f"{name}_speedtest1.o"],n)
    l=run([CL,"-o",f"st_{name}",f"{name}_sqlite3.o",f"{name}_speedtest1.o","-lm"],5)
    res[name]={"compile_sqlite_ms":a[0]*1e3,"compile_st_ms":b[0]*1e3,"link_ms":l[0]*1e3}
    print(name,res[name],flush=True)
for name in cfgs:
    for size in (5,25,100):
        r=run([os.path.abspath(f"st_{name}"),"--size",str(size)],3 if size<100 else 2)
        res[name][f"run_size{size}_ms"]=r[0]*1e3
    print(name,{k:round(v,2) for k,v in res[name].items()},flush=True)
json.dump(res,open("e2e.json","w"),indent=1)
