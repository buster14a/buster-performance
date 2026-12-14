# Lane-cache probes: units compiled in one command (--lanes 1) must give the objects and messages of single compiles.
import os, subprocess, sys, shutil
C="/home/user/buster/build/tapehunt/compiler-release"
W="${TMPDIR:-/tmp}/lc-w"
PAD="/* padding so that this unit is the larger one and is compiled first " + "."*300 + " */\n"
def run(cmd, cwd, env=None):
    e=dict(os.environ); e.update(env or {})
    try: p=subprocess.run(cmd,cwd=cwd,capture_output=True,text=True,env=e,timeout=60)
    except FileNotFoundError: return 127,"NOEXE"
    except subprocess.TimeoutExpired: return 124,"TIMEOUT"
    return p.returncode,(p.stdout+p.stderr)
def case(name, files, units=("a.c","b.c"), flags="", orders=("b","a","none")):
    out=[]
    for order in orders:
        d=os.path.join(W,name.replace(" ","_").replace("/","_")+"_"+order)
        shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
        for f,s in files.items():
            if order!="none" and f==order+".c": s=s+PAD
            os.makedirs(os.path.dirname(os.path.join(d,f)),exist_ok=True)
            open(os.path.join(d,f),"w").write(s)
        fl=flags.split()
        rc,o=run([C,"-c","--lanes","1"]+fl+list(units),d,{"BUSTER_TEST_TAPE_BAILS":d+"/bails"})
        bails=open(d+"/bails").read().strip().replace("\n","; ") if os.path.exists(d+"/bails") else ""
        objs={}
        for u in units:
            ob=os.path.basename(u)[:-2]+".o"
            objs[u]=open(d+"/"+ob,"rb").read() if os.path.exists(d+"/"+ob) else None
            if objs[u] is not None: os.rename(d+"/"+ob,d+"/multi_"+ob)
        diffs=[]; sout=[]; src=0
        for u in units:
            ob="single_"+os.path.basename(u)[:-2]+".o"
            r,so=run([C,"-c"]+fl+[u,"-o",ob],d); src|=r; sout.append(so)
            sb=open(d+"/"+ob,"rb").read() if os.path.exists(d+"/"+ob) else None
            if sb!=objs[u]: diffs.append(u)
        msg_same = sorted(o.splitlines())==sorted("".join(sout).splitlines())
        v="ok"
        if diffs: v="OBJDIFF("+",".join(diffs)+")"
        if not msg_same: v+=" MSGDIFF"
        if (rc!=0)!=(src!=0): v+=" RCDIFF(multi=%d single=%d)"%(rc,src)
        out.append("%s:%s%s"%(order,v," bail=["+bails[:60]+"]" if bails else ""))
    print("%-40s %s"%(name," | ".join(out)),flush=True)
if __name__=="__main__":
    exec(open(sys.argv[1]).read())
