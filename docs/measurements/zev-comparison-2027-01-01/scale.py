import subprocess,time,os,resource
Z="/home/user/zev-lang/zev/target/release/zev"; B="/home/user/buster/build/"; env=dict(os.environ,ZEV_NO_CACHE="1")
def t(c,to=40):
    a=time.perf_counter()
    p=subprocess.Popen(c,env=env,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
    try: _,e=p.communicate(timeout=to)
    except subprocess.TimeoutExpired: p.kill(); p.wait(); return None,"timeout"
    return time.perf_counter()-a,(p.returncode,e.decode()[:200])
for n in (250,1000,4000,16000):
    row=[]
    for k,c in (("zev",[Z,"build","--release",f"big{n}.zev","-o","/dev/shm/bz"]),("opt",[B+"buster-opt","--wf-opt","-O2","--opt-strict","-c",f"big{n}.c","-o","/dev/shm/b.o"]),("cc",[B+"buster-cc","-c",f"big{n}.c","-o","/dev/shm/c.o"])):
        r=[t(c) for _ in range(3 if n<16000 else 1)]; ok=[x for x,_ in r if x]; row.append(f"{k} {min(ok)*1e3:9.1f} ms" if ok and r[0][1][0]==0 else f"{k} {r[0]}")
    print(n,"functions",sum(1 for _ in open(f"big{n}.c")),"lines:"," | ".join(row),flush=True)
    if os.path.exists("/dev/shm/b.o"):
        subprocess.run(["clang","/dev/shm/b.o","-o","/dev/shm/bb"],check=True); print("   exit codes: buster",subprocess.run(["/dev/shm/bb"]).returncode,"zev",subprocess.run(["/dev/shm/bz"]).returncode if os.path.exists("/dev/shm/bz") else None)
    for f in ("bz","b.o","bb"):
        if os.path.exists("/dev/shm/"+f): os.remove("/dev/shm/"+f)
