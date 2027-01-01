import subprocess,os,glob,hashlib,sys
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/040322028272/scratchpad"; I=S+"/inputs"
jobs=[]
for f in sorted(glob.glob(I+"/c-testsuite/**/*.c",recursive=True)): jobs.append((f,[]))
for f in sorted(glob.glob(I+"/lua/**/*.c",recursive=True)): jobs.append((f,["-I"+os.path.dirname(f),"-DLUA_USE_POSIX"]))
for d in ("zlib","pcre2","libpng"):
    inc=sorted({os.path.dirname(h) for h in glob.glob(f"{I}/**/*.h",recursive=True) if any(x in h for x in("/zlib/","/pcre2/","/libpng/"))})
    for f in sorted(glob.glob(f"{I}/{d}/**/*.c",recursive=True)): jobs.append((f,["-I"+x for x in inc]+["-DHAVE_CONFIG_H","-DPCRE2_CODE_UNIT_WIDTH=8"]))
for f in sorted(glob.glob(I+"/corpus/**/*.c",recursive=True)):
    if os.path.basename(f) in("sqlite3.c","shell.c"): jobs.append((f,["-I"+os.path.dirname(f)]))
for f in sorted(glob.glob("/home/user/buster/src/samples/compiler/**/*.c",recursive=True)): jobs.append((f,["-I/home/user/buster/src"]))
for f in sorted(glob.glob(S+"/ab/big*.c")): jobs.append((f,[]))
def one(x):
    i,(f,a)=x; r={}
    for v in ("base","new","check"):
        o=f"/dev/shm/ob/{i}.{v}.o"; p=subprocess.run([f"{S}/bin/buster-opt-{v}","--wf-opt","-O2","-w",*a,"-c",f,"-o",o],capture_output=True,timeout=100)
        r[v]=(p.returncode,hashlib.sha256(open(o,"rb").read()).hexdigest() if p.returncode==0 else None)
        if os.path.exists(o): os.remove(o)
    return f,r
os.makedirs("/dev/shm/ob",exist_ok=True); ok=bad=ref=0
with ThreadPoolExecutor(4) as ex:
    for f,r in ex.map(one,enumerate(jobs)):
        if r["check"][0]<0 or r["new"]!=r["base"]: bad+=1; print("DIFF",f,r)
        elif r["new"][0]: ref+=1
        else: ok+=1
print("units",len(jobs),"same objects",ok,"refused by both",ref,"different",bad)
