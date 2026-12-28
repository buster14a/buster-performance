#!/usr/bin/env python3
# corp.py census WFBASE WFHEAD | objects CCBASE CCHEAD : over the eight corpora
import subprocess, sys, os, glob, re, hashlib, collections, concurrent.futures as cf, tempfile
I="/tmp/wf-inputs"; C=I+"/corpus"; R=I+"/raddebugger"
os.makedirs(R+"/build", exist_ok=True)
rad=["-c","-w","-O0","-mcx16","-DBUILD_DEBUG=1","-D_GNU_SOURCE","-D_USE_MATH_DEFINES","-Dstrdup=_strdup","-Dgnu_printf=printf","-DLNX_WM_ICON=1",'-DBUILD_GIT_HASH="5b0d5f6"',"-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103","-nostdinc","-I../src","-I../local"]+subprocess.check_output(["pkg-config","--cflags","freetype2"],text=True).split()+["-isystem",subprocess.check_output(["clang","-print-resource-dir"],text=True).strip()+"/include","-isystem","/usr/include/x86_64-linux-gnu","-isystem","/usr/include"]
musl=["-w","-std=c99","-nostdinc","-ffreestanding","-D_XOPEN_SOURCE=700"]+["-I"+C+x for x in ("/libc/musl/arch/x86_64","/libc/musl/arch/generic","/musl-generated/obj/src/internal","/libc/musl/src/include","/libc/musl/src/internal","/musl-generated/obj/include","/libc/musl/include")]+["-c"]
K={"sqlite3":(None,["-w","-c","-DSQLITE_THREADSAFE=0","-DSQLITE_OMIT_LOAD_EXTENSION","-I"+C+"/sqlite"],[C+"/sqlite/sqlite3.c"]),
"shell":(None,["-w","-c","-I"+C+"/sqlite"],[C+"/sqlite/shell.c"]),
"lua33":(None,["-w","-std=gnu99","-DLUA_COMPAT_5_3","-DLUA_USE_LINUX","-c"],[f for f in sorted(glob.glob(I+"/lua/src/*.c")) if not f.endswith("/luac.c")]),
"musl":(None,musl,sorted(glob.glob(C+"/libc/musl/src/**/*.c",recursive=True))),
"ctest":(None,["-w","-c"],sorted(glob.glob(I+"/c-testsuite/tests/single-exec/*.c"))),
"raddbg":(R+"/build",rad,["../src/raddbg/raddbg_main.c"]),"radbin":(R+"/build",rad,["../src/radbin/radbin_main.c"]),"lnk":(R+"/build",rad,["../src/linker/lnk.c"])}
mode,A,B=sys.argv[1:4]; A=os.path.abspath(A); B=os.path.abspath(B)
d=tempfile.mkdtemp(dir="/dev/shm")
def one(a):
    k,i,cc,tag=a; cwd,fl,fs=K[k]; o=f"{d}/{k}{i}{tag}.o"
    r=subprocess.run([cc]+fl+(["--census"] if mode=="census" else [])+[fs[i],"-o",o],cwd=cwd,capture_output=True,text=True)
    h=hashlib.sha256(open(o,"rb").read()).hexdigest() if os.path.exists(o) else None
    if h: os.unlink(o)
    return k,i,tag,r.returncode,h,r.stdout,r.stderr
jobs=[(k,i,cc,t) for k in K for i in range(len(K[k][2])) for cc,t in ((A,"a"),(B,"b"))]
res=collections.defaultdict(dict); cen=collections.defaultdict(collections.Counter)
with cf.ThreadPoolExecutor(4) as ex:
    for k,i,t,rc,h,out,err in ex.map(one,jobs):
        res[k,i][t]=(rc,h,err.strip()[:200])
        m=re.search(r"by_plan:(.*)",out)
        if m:
            for w in m[1].split(): n,v=w.split("="); cen[k,t][n]+=int(v)
        m=re.search(r"total_stops=(\d+)",out)
        if m: cen[k,t]["TOTAL"]+=int(m[1])
os.rmdir(d)
n=diff=fail=0
for (k,i),r in res.items():
    n+=1
    if r["a"][0] or r["b"][0]: fail+=1
    if r["a"][:2]!=r["b"][:2]:
        diff+=1; print("DIFF",k,K[k][2][i],r["a"],r["b"])
print(f"{n} units, {diff} differ, {fail} refused by one of them ({sum(1 for r in res.values() if r['a'][1])} objects each)")
if mode=="census":
    for k in K:
        ks=[x for x in cen[k,"b"] if cen[k,"a"][x]!=cen[k,"b"][x]]
        print(k, "total",cen[k,"b"]["TOTAL"],"slow",cen[k,"a"]["slow_prosser"],"->",cen[k,"b"]["slow_prosser"],{x:(cen[k,"a"][x],cen[k,"b"][x]) for x in ks}, "" if cen[k,"b"] else "no census")
