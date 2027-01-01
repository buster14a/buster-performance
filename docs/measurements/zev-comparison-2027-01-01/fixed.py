import subprocess,time,os,statistics as st
os.sched_setaffinity(0,{3}); B="/home/user/buster/build/"; Z="/home/user/zev-lang/zev/target/release/zev"; C="/home/user/zev-lang/zev/benchmarks/c/"
S="#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\nint main(void){return 42;}\n"; open("hdr.c","w").write(S)
runs={"true":["/bin/true"],"zev empty":[Z,"build","--release","empty.zev","-o","/dev/shm/x"]}
for d,f in (("buster-cc",["-c"]),("buster-opt",["--wf-opt","-O2","-c"])):
    for n,c in (("empty","empty.c"),("3 headers","hdr.c"),("sha256",C+"sha256.c"),("collatz",C+"collatz.c")): runs[f"{d} {n}"]=[B+d]+f+[c,"-o","/dev/shm/x.o"]
T={k:[] for k in runs}; env=dict(os.environ,ZEV_NO_CACHE="1")
for r in range(200):
    for k,c in runs.items():
        a=time.perf_counter_ns(); subprocess.run(c,env=env,check=True); T[k].append((time.perf_counter_ns()-a)/1e6)
base=st.median(T["true"])
for k,v in T.items(): print(f"{k:24} {st.median(v):6.2f} ms   above /bin/true {st.median(v)-base:6.2f}")
