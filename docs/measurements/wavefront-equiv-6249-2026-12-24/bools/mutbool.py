# mutbool.py TREE: plants mistakes in the way that a loaded _Bool is told; the self-test must notice each
import os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"; T=S+"/"+sys.argv[1]+"/tools/wavefront"; D="/dev/shm/mbool"; C="wf_equiv_clang.c"; R="wf_equiv_run.c"; M="wf_equiv.c"
L=[
("any-name",C,'''        const char* const byte = named && ''','''        is = strstr(line, " = ") != NULL ? strstr(line, " = ") : line;
        const char* const byte = strncmp(line, "  %", 3u) == 0 && '''),
("no-number",C,'''        is += named ? strspn(is, digits) : 0u;\n''',''),
("no-inlined",C,'''            is += 2u + strspn(is + 2, digits);''','''            is += 2u; break;'''),
("any-constant",C,'''if (rest != NULL && (rest + 3 == end || rest[3] == ','))''','''if (rest != NULL || (byte != NULL && (rest = memmem(byte, (size_t)(end - byte), ", ", 2u)) != NULL))'''),
("any-width",C,'''" = icmp ne i8 "''','''" = icmp ne i"'''),
("never-marked",M,'''from_ir = ok && !last && atomics && eq_mark_file(ir, marked);''','''from_ir = false;'''),
("not-learned",R,'''    eq_learn(q, &s->path, is);
    s->at += 1u;''','''    s->at += 1u;'''),
("three-values",R,'''eq_const(q, 2u, 8u));
    s->end = eq_known''','''eq_const(q, 3u, 8u));
    s->end = eq_known'''),
("one-value",R,'''eq_const(q, 2u, 8u));
    s->end = eq_known''','''eq_const(q, 1u, 8u));
    s->end = eq_known'''),
("wrong-register",R,'''eq_ext(q, s->r[EQ_RDI], 0u, 8u), eq_const(q, 2u, 8u)''','''eq_ext(q, s->r[EQ_RSI], 0u, 8u), eq_const(q, 2u, 8u)'''),
("whole-register",R,'''eq_test(q, EQ_IS_BELOW, eq_ext(q, s->r[EQ_RDI], 0u, 8u), eq_const(q, 2u, 8u))''','''eq_test(q, EQ_IS_BELOW, s->r[EQ_RDI], eq_const(q, 2u, 64u))'''),
("any-call",R,'''else if (s->side == 0u && strcmp(name, BUSTER_EQ_IS_BOOL) == 0)''','''else if (s->side == 0u)'''),
]
def one(m):
    name,f,a,b=m; d=f"{D}/{name}"; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
    for x in os.listdir(T):
        if x.startswith("wf_equiv"): shutil.copy(f"{T}/{x}",d)
    s=open(f"{d}/{f}").read()
    if s.count(a)!=1: return name,f"the text is there {s.count(a)} times",""
    s=s.replace(a,b)
    if name=="any-constant": s=s.replace("const char* const rest = byte","const char* rest = byte")
    open(f"{d}/{f}","w").write(s)
    r=subprocess.run(["clang","-std=c17","-O1","-march=x86-64-v3","-fno-strict-aliasing","-w","-I",T,f"{d}/wf_equiv.c","-lm","-o",f"{d}/eq"],capture_output=True,text=True)
    if r.returncode: return name,"doesn't compile",r.stderr[:300]
    r=subprocess.run([f"{d}/eq","--self-test","--jobs","1"],capture_output=True,text=True,timeout=500,cwd=S); shutil.rmtree(d,ignore_errors=True)
    bad=[l for l in r.stdout.splitlines() if l.startswith("wf_equiv: ")]; last=(r.stdout.splitlines() or ["crash"])[-1]
    return name,"noticed" if "PASS" not in last else "NOT NOTICED"," | ".join(x[10:120] for x in bad[:2])
with ThreadPoolExecutor(4) as p:
    for r in p.map(one,[l for l in L if len(sys.argv)<3 or l[0] in sys.argv[2:]]): print("%-18s %s  %s"%r,flush=True)
