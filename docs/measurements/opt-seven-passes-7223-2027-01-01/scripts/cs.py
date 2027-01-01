# cs.py BUILD FIRST LAST: csmith programs, compiled by the buster-opt named with its own checks at -O2, against clang -O1. Prints each that differs.
import subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/040322028272/scratchpad/"; B=S+"bin/"+sys.argv[1]; D="/dev/shm/csm/"; os.makedirs(D,exist_ok=True); I="/usr/include/csmith"
def sh(c,t): 
    try: return subprocess.run(["timeout","-s","KILL",str(t)]+c,capture_output=True,cwd=D)
    except Exception as e: return None
def one(s):
    p=f"{D}c{s}"; f=p+".c"; o=["--no-packed-struct"] if s%3 else []
    if s%2: o+=["--max-funcs","4","--max-block-depth","4"]
    r=sh(["csmith","--seed",str(s),"-o",f]+o,20)
    if r.returncode: return (s,"gen")
    a=sh(["clang","-w","-O1","-I"+I,f,"-o",p+".a"],60); b=sh([B,"--wf-opt","-O2","-w","--opt-strict","--opt-verify","-I"+I,"-c",f,"-o",p+".o"],60)
    res="ok"
    if a.returncode: res="clang"
    elif b.returncode: res="REFUSED "+b.stderr.decode()[-160:]
    else:
        sh(["clang",p+".o","-o",p+".b"],60); x=sh([p+".a"],3)
        if x.returncode: res="slow"
        else:
            y=sh([p+".b"],12); res="ok" if y.stdout==x.stdout and y.returncode==x.returncode else "slow" if y.returncode in(137,-9) else "WRONG"
    for e in (".a",".b",".o")+((".c",) if res in("ok","slow","gen","clang") else ()):
        try: os.remove(p+e)
        except OSError: pass
    return (s,res)
c={}
with ThreadPoolExecutor(4) as x:
    for s,r in x.map(one,range(int(sys.argv[2]),int(sys.argv[3]))):
        k=r.split()[0]; c[k]=c.get(k,0)+1
        if k in("WRONG","REFUSED"): print(s,r,flush=True)
print(c)
