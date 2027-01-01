import subprocess,time,os,statistics as st,sys,tempfile
Z="/home/user/zev-lang/zev"; B="/home/user/buster/build"; os.sched_setaffinity(0,{3}); T=tempfile.mkdtemp(dir="/dev/shm")
progs="collatz floyd lists loop lru-cache mandelbrot n-queens quicksort sha256 sieve trees vecsum".split()
crt=subprocess.run(["gcc","-print-file-name=crt1.o"],capture_output=True,text=True).stdout.strip(); d=os.path.dirname(crt)
def t(c,env=None):
    a=time.perf_counter_ns(); r=subprocess.run(c,capture_output=True,env=env); b=time.perf_counter_ns()
    if r.returncode: sys.exit(str(c)+r.stderr.decode()[:400])
    return (b-a)/1e6
e0=dict(os.environ,ZEV_NO_CACHE="1"); e1=dict(os.environ,XDG_CACHE_HOME=T+"/c")
K={}
def add(k,p,v): K.setdefault(k,{}).setdefault(p,[]).append(v)
for r in range(21):
    for p in progs:
        c=f"{Z}/benchmarks/c/{p}.c"; z=f"{Z}/benchmarks/zev/{p}.zev"
        add("spawn /bin/true",p,t(["/bin/true"]))
        add("zev build --release, no cache",p,t([f"{Z}/target/release/zev","build","--release",z,"-o",f"{T}/z"],e0))
        add("zev build --release, cached",p,t([f"{Z}/target/release/zev","build","--release",z,"-o",f"{T}/z"],e1))
        add("zev check, cached",p,t([f"{Z}/target/release/zev","check",z],e1))
        add("buster-cc -c",p,t([f"{B}/buster-cc","-c",c,"-o",f"{T}/a.o"]))
        add("buster-opt -O2 -c",p,t([f"{B}/buster-opt","--wf-opt","-O2","-c",c,"-o",f"{T}/b.o"]))
        add("buster-ld static glibc",p,t([f"{B}/buster-ld","-static","-o",f"{T}/b",f"{d}/crt1.o",f"{d}/crti.o",f"{T}/b.o","-L"+d,"-L/usr/lib/gcc/x86_64-linux-gnu/13","--start-group","-lc","-lgcc","-lgcc_eh","--end-group",f"{d}/crtn.o"]))
        if r<5: add("gcc -O3 (compile+link)",p,t(["gcc","-O3",c,"-o",f"{T}/g"]))
for k,v in K.items(): print(f"{k:32} median of per-program medians {st.median(st.median(x[1:] or x) for x in v.values()):8.2f} ms")
print(T)
