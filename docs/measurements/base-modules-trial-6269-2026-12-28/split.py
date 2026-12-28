# Part of the trial that README.md describes. run.sh calls it. A trial script, not a tool.
# Takes lane.c apart in the current directory, a copy of the tree: arena, lane, exit_helper, the shared state in files of its own, and
# base_unity.c. Writes where each definition goes (spec.txt) and the tables for both trees (old.txt, new.txt) into the directory of the argument.
import re,sys,os,fnmatch,collections
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),"../module-design-6269-2026-12-24/trial")); W=sys.argv[1]
import chunks
F="src/buster/lane.c"
U={"BUSTER_UNIT":0,"BUSTER_UNIT_DRIVER":0,"BUSTER_UNIT_LINK":3,"BUSTER_UNIT_EXECUTABLE":4,"BUSTER_UNIT_DYNAMIC":5}
def ev(e):
    v=re.sub(r"//.*","",e); v=re.sub(r"defined\s*\(\s*BUSTER_UNIT\w*\s*\)","1",v); v=re.sub(r"\bBUSTER_UNIT\w*",lambda m:str(U[m.group(0)]),v)
    v=re.sub(r"defined\s*\(\s*(\w+)\s*\)",lambda m:"D_"+m.group(1),v); x=re.sub(r"!(?!=)"," not ",v).replace("&&"," and ").replace("||"," or ")
    ns=sorted(set(re.findall(r"\b[A-Za-z_]\w*",x))-{"not","and","or"}); vals=set()
    for b in range(1<<len(ns)): vals.add(bool(eval(x,{"__builtins__":{}},{n:(b>>i)&1 for i,n in enumerate(ns)})))
    return vals.pop() if len(vals)==1 else None
def unguard(text):
    out=[]; st=[]
    for l in text.split("\n"):
        d=re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)",l); dead=any(x[0]=="dead" for x in st)
        if d:
            k,e=d.groups()
            if k in("if","ifdef","ifndef"):
                val=ev(e) if "BUSTER_UNIT" in e else None
                if val is not None: st.append(["live" if val else "dead","guard",val]); continue
                st.append(["live","other"])
            elif st and st[-1][1]=="guard":
                if k=="else": st[-1][0]="dead" if st[-1][2] else "live"; st[-1][2]=True
                elif k=="endif": st.pop()
                else: val=not st[-1][2] and bool(ev(e)); st[-1][0]="live" if val else "dead"; st[-1][2]=st[-1][2] or val
                continue
            elif k=="endif":
                st.pop()
                if dead: continue
        if not any(x[0]=="dead" for x in st): out.append(l)
    return "\n".join(out)
P=chunks.cut(F,unguard(open(F).read())); tok=re.compile(r"[A-Za-z_]\w*")
ATTR=r"__attribute__\s*\(\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\)|BUSTER_MAYBE_UNUSED|BUSTER_START_DATA|BUSTER_NO_SANITIZER_INSTRUMENTATION|_Alignas\s*\(\w+\)"
def look(c):
    code=c.lines[c.lead:]
    if c.kind in("define","undef"): return re.search(r"(?:define|undef)\s+(\w+)",code[0]).group(1),"macro"
    if c.kind!="code": return None,c.kind
    s=" ".join(chunks.strip(code)); s=re.sub(ATTR,"",s).strip()
    if s.startswith("_Static_assert"): return None,"assert"
    m=re.match(r"typedef (?:struct|union|enum) (\w+) (\w+);$",s)
    if m: return m.group(2),"forward"
    m=re.match(r"(?:typedef )?(?:struct|union|enum)\s+(\w+)\s*\{",s)
    if m: return m.group(1),"type"
    h=s.split("{")[0]
    if "=" in h or "(" not in h: return re.search(r"(\w+)\s*(?:\[[^]]*\]\s*)*(?:=|;)",s).group(1),("declaration" if s.startswith("extern") else "variable")
    return re.search(r"(\w+)\s*\(",h).group(1),("inline" if "inline" in h and "{" in s else "function" if "{" in s else "prototype")
RULES=[("arena_*","arena"),("Arena*","arena"),("BUSTER_ARENA_*","arena"),("ProcmapQuery","arena"),("BUSTER_PROCMAP_*","arena"),("BUSTER_SANITIZER_*","arena"),("BUSTER_NO_SANITIZER_*","arena"),("lane_exit_*","exit_helper"),("LaneExit*","exit_helper"),("BUSTER_LANE_EXIT_*","exit_helper"),("buster_start_*","exit_helper"),("BUSTER_START_DATA","gone"),("lane_threads_report","gone")]
def module(n):
    m="lane"
    for p,x in RULES:
        if fnmatch.fnmatchcase(n,p): m=x
    return m
I=[(c,)+look(c) for c in P]; kind=collections.defaultdict(set)
for c,n,k in I:
    if n: kind[n].add(k)
others=[os.path.join(r,x) for r,_,fs in os.walk("src") for x in fs if re.search(r"\.[ch]$",x) and "samples" not in r and "/compiler" not in r and os.path.join(r,x)!=F]
used=collections.defaultdict(set)
for x in others:
    for n in set(tok.findall("\n".join(chunks.strip(open(x,errors="replace").read().split("\n")))))&set(kind): used[n].add("test" if x.startswith("src/tests") else "code")
inside=collections.defaultdict(set); T={}
for c,n,k in I:
    if c.kind!="include" and n: T.setdefault(n,set()).update(set(tok.findall("\n".join(chunks.strip(c.lines[c.lead:]))))&set(kind))
for n,ts in T.items():
    for t in ts:
        if module(t)!=module(n): inside[t].add(module(n))
level={}
def need(n,l):
    if level.get(n,0)>=l: return
    level[n]=l; ks=kind[n]
    if ks&{"type","forward","macro","inline"}: ts=T[n]
    else:
        ts=set()
        for c,m,k in I:
            if m==n and k in("function","prototype","variable"): ts|=set(tok.findall(re.split(r"\{|(?<![=!<>])=(?!=)"," ".join(chunks.strip(c.lines[c.lead:])))[0]))&set(kind)
    for t in ts-{n}:
        if module(t)==module(n): need(t,l)
for n in kind:
    if module(n)!="gone" and ("prototype" in kind[n] and not n.endswith("_thread_main") and n!="arena_test_reservation_allowed" or "code" in used[n] or inside[n]-{"gone"}): need(n,2)
for n in kind:
    if module(n)!="gone" and n in used: need(n,1)
for n in set(re.findall(r"^extern (?:_Thread_local )?[\w* ]*?(\w+);$",open(F).read(),flags=re.M)): need(n,1)
def un(s): return re.sub(r"\bstatic\s+","",re.sub(r"\bBUSTER_MAYBE_UNUSED\s+","",s),count=1)
class Out:
    def __init__(s): s.l=[]; s.o=()
    def put(s,c,ls):
        k=0
        while k<len(s.o) and k<len(c) and s.o[k]==c[k]: k+=1
        s.l+=["#endif"]*(len(s.o)-k)
        for x in c[k:]:
            for b in x: s.l+=list(b)
        s.o=c; s.l+=ls
    def text(s): s.put((),[]); return "\n".join(s.l)+"\n"
H,N,C,Z=[collections.defaultdict(Out) for _ in range(4)]; SYS=Out(); prev=None; spec=set()
for c,n,k in I:
    if c.kind not in("code","define","undef"): SYS.put(c.cond,c.lines[c.lead:]); continue
    m=module(n) if n else prev[0]; l=level.get(n,0) if n else prev[1]
    if n: prev=(m,l if kind[n]&{"type","forward","macro"} else 0)
    if m=="gone": continue
    head=H[m] if l==2 else N[m]; place="src/buster/"+m+(".h" if l==2 else "_internal.h" if l else ".c")
    if n and k in("type","forward","macro","inline"): spec.add((n,place))
    if k in("type","forward","macro","inline","assert") : (head if l else C[m]).put(c.cond,c.lines)
    elif k=="prototype": (head if l else C[m]).put(c.cond,c.lines[:c.lead]+([un(x) if i==0 else x for i,x in enumerate(c.lines[c.lead:])] if l else c.lines[c.lead:]))
    elif k=="function":
        spec.add((n,"src/buster/"+m+".c")); code=c.lines[c.lead:]; i=code.index("{"); sig=un("\n".join(code[:i])).split("\n")
        if l:
            if "prototype" not in kind[n]: head.put(c.cond,sig[:-1]+[sig[-1]+";"])
            C[m].put(c.cond,c.lines[:c.lead]+sig+code[i:])
        else: C[m].put(c.cond,c.lines)
    elif k=="variable":
        code=c.lines[c.lead:]; s="\n".join(code); d=un(re.split(r"(?<![=!<>])\s*=(?!=)|;",s)[0]).replace("BUSTER_START_DATA ","")
        state=l and m!="exit_helper"; spec.add((n,"src/buster/"+m+("_state.c" if state else ".c")))
        if l: head.put(c.cond,c.lines[:c.lead]+["extern "+d+";"]); (Z if state else C)[m].put(c.cond,un(s).split("\n"))
        else: C[m].put(c.cond,[(x if "static" in x else "static "+x) if i==c.lead else x for i,x in enumerate(c.lines)])
    elif k=="declaration": C[m].put(c.cond,c.lines)
MODS=("arena","lane","exit_helper")
def w(p,t): open("src/buster/"+p,"w").write(t)
w("base_system.h","#pragma once\n"+SYS.text().replace("#pragma once\n","")+"#include <stdlib.h>\n")
for i,m in enumerate(MODS):
    inc="#pragma once\n#include \"base_system.h\"\n#ifndef BUSTER_START_DATA\n#define BUSTER_START_DATA\n#endif\n"+"".join("#include \"%s.h\"\n"%x for x in MODS[:i])
    w(m+".h",inc+H[m].text()); w(m+"_internal.h","#pragma once\n#include \"%s.h\"\n"%m+N[m].text()); w(m+".c","#include \"%s_internal.h\"\n"%m+C[m].text())
    if m!="exit_helper": w(m+"_state.c","#include \"%s_internal.h\"\n"%m+Z[m].text())
A="#pragma clang attribute push(__attribute__((internal_linkage)), apply_to = %s)\n"; E="#pragma clang attribute pop\n"; BOTH="any(function, variable(is_global))"
inc=lambda *x: "".join("#include \"%s\"\n"%y for y in x)
w("base_unity.c","#pragma once\n#include \"base_system.h\"\n#include \"base.h\"\n#pragma clang diagnostic push\n#pragma clang diagnostic ignored \"-Wunused-function\"\n#pragma clang diagnostic ignored \"-Wunused-variable\"\n"
 "#if defined(BUSTER_UNIT)\n"+A%"function"+inc("arena_internal.h","lane_internal.h")+E+"#else\n"+A%BOTH+inc("arena_internal.h","lane_internal.h")+E+"#endif\n"+A%BOTH+inc("exit_helper_internal.h")+E
 +"#if !defined(BUSTER_UNIT) || BUSTER_UNIT == BUSTER_UNIT_DRIVER\n"+inc("arena_state.c","lane_state.c")+"#endif\n"+A%"function"+inc("arena.c","lane.c","exit_helper.c")+E+"#pragma clang diagnostic pop\n")
open(W+"/spec.txt","w").write("".join("%s %s\n"%x for x in sorted(spec)))
for x in others:
    t=open(x,errors="replace").read()
    if "#include <buster/lane.c>\n" in t and "restructure" not in x:
        r="#include <buster/base_unity.c>\n"
        if x.endswith("app/main.c"):
            r="#if BUSTER_UNIT == BUSTER_UNIT_DRIVER && defined(BUSTER_HOST_STATIC) && BUSTER_HOST_STATIC\n#define BUSTER_START_DATA __attribute__((section(\".bss.buster_start\"), aligned(64)))\n#endif\n"+r+"#if BUSTER_UNIT == BUSTER_UNIT_DRIVER\nstatic __attribute__((destructor)) void lane_threads_report(void)\n{\n    const char* path = getenv(\"BUSTER_TEST_THREADS\");\n    FILE* file = path != 0 ? fopen(path, \"w\") : 0;\n    if (file != 0)\n    {\n        fprintf(file, \"%llu\\n\", (unsigned long long)__atomic_load_n(&lane_process.threads_created, __ATOMIC_RELAXED));\n        fclose(file);\n    }\n}\n#endif\n"
        open(x,"w").write(t.replace("#include <buster/lane.c>\n",r))
t=open("src/buster/tools/ci/modules.txt").read(); L="@zen5 -fwrapv -funsigned-char"; M="src/buster/app/main"
more="".join("program %s %s %s\n"%x for x in [("ld-"+s,"src/buster/app/ld.c",L+" -fsanitize="+s) for s in("address","thread","memory")]+[("cc-"+s,"src/buster/app/cc.c","@zen5 -fsanitize="+s) for s in("address","thread","memory")]+[("cc-analyzer","src/buster/app/cc.c","@zen5 -D__clang_analyzer__=1")]
 +[("unit-"+u,M+("_unit_"+u if u!="driver" else "")+".c",L+" -DBUSTER_HOST_STATIC=1") for u in("driver","link","executable","dynamic")]+[("asan-"+u,M+("_unit_"+u if u!="driver" else "")+".c",L+" -fsanitize=address") for u in("driver","link","executable","dynamic")]+[("benchmark","src/buster/tools/dev/lane_benchmark.c",L)])
t=t.replace("\nswitch ","\n"+more+"\nswitch ",1); open(W+"/old.txt","w").write(t)
n=re.sub(r"(?m)^moves (arena|base|exit_helper) +src/buster/lane\.c.*\n","",t)
for m in MODS: n=re.sub(r"(?m)^module %s\b.*$"%m,"module %s %s"%(m," ".join("src/buster/%s%s"%(m,x) for x in(".h","_internal.h",".c","_state.c") if m!="exit_helper" or x!="_state.c")),n)
open(W+"/new.txt","w").write(n.replace("\noutside ","\noutside src/buster/base_unity.c src/buster/base_system.h\noutside ",1))
