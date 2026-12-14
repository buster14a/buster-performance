import os, subprocess, sys, shutil
C="/home/user/buster/build/tapehunt/compiler-release"
MAIN='int printf(const char *, ...);\nconst char *a(void), *b(void);\nint main(void) { printf("a=%s b=%s\\n", a(), b()); return 0; }\n'
PAD="/* padding so that this unit is the larger one and is compiled first ........................ */\n"
def run(cmd, cwd):
    try: p=subprocess.run(cmd,cwd=cwd,capture_output=True,text=True)
    except FileNotFoundError: return 127,"NOEXE"
    return p.returncode,(p.stdout+p.stderr).strip()
def case(name,h,adef,bdef="",order="b-first",extra=""):
    d=os.path.abspath("w_"+name.replace(" ","_").replace("/","_"))
    shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    open(d+"/h.h","w").write(h)
    a=adef+'#include "h.h"\nconst char *a(void) { return cfg(); }\n'
    b=bdef+'#include "h.h"\nconst char *b(void) { return cfg(); }\n'
    if order=="b-first": b+=PAD
    else: a+=PAD
    open(d+"/a.c","w").write(a); open(d+"/b.c","w").write(b); open(d+"/main.c","w").write(MAIN)
    res={}
    rc,o=run([C,"-c","-w","--lanes","1"]+extra.split()+["a.c","b.c","main.c"],d)
    run([C,"a.o","b.o","main.o","-o","m.exe"],d); res["multi"]=run(["./m.exe"],d)[1] if rc==0 else "rc=%d %s"%(rc,o[:80])
    for u in "a","b","main": run([C,"-c","-w"]+extra.split()+[u+".c","-o","s_"+u+".o"],d)
    run([C,"s_a.o","s_b.o","s_main.o","-o","s.exe"],d); res["single"]=run(["./s.exe"],d)[1]
    run(["clang","-w"]+[x for x in extra.split() if x.startswith("-D") or x.startswith("-I")]+["a.c","b.c","main.c","-o","c.exe"],d); res["clang"]=run(["./c.exe"],d)[1]
    v="BUG" if res["multi"]!=res["single"] else ("ok" if res["single"]==res["clang"] else "ALLDIFF")
    print("%-4s [%s] multi: %s | singles: %s | clang: %s"%(v,name,res["multi"],res["single"],res["clang"]))
exec(open(sys.argv[1]).read())
